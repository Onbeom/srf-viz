#include "srf_viz/web/web_rpc.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <utility>

#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/msgs/rcl_interfaces.hpp"
#include "srf_engine/parameter_rpc.hpp"
#include "srf_engine/control/controller_manager.hpp"

namespace srf_viz::web {

namespace {

srf_engine::Json parameter_value_json(const srf_engine::msgs::rcl_interfaces::ParameterValue& value) {
  using Type = srf_engine::msgs::rcl_interfaces::ParameterType;
  switch (static_cast<Type>(value.type)) {
    case Type::Bool:
      return srf_engine::Json(value.bool_value);
    case Type::Integer:
      return srf_engine::Json(value.integer_value);
    case Type::Double:
      return srf_engine::Json(value.double_value);
    case Type::String:
      return srf_engine::Json(value.string_value);
    case Type::BoolArray: {
      srf_engine::Json array = srf_engine::Json::array();
      for (const bool item : value.bool_array_value) {
        array.push(srf_engine::Json(item));
      }
      return array;
    }
    case Type::IntegerArray: {
      srf_engine::Json array = srf_engine::Json::array();
      for (const std::int64_t item : value.integer_array_value) {
        array.push(srf_engine::Json(item));
      }
      return array;
    }
    case Type::DoubleArray: {
      srf_engine::Json array = srf_engine::Json::array();
      for (const double item : value.double_array_value) {
        array.push(srf_engine::Json(item));
      }
      return array;
    }
    case Type::StringArray: {
      srf_engine::Json array = srf_engine::Json::array();
      for (const auto& item : value.string_array_value) {
        array.push(srf_engine::Json(item));
      }
      return array;
    }
    case Type::NotSet:
    default:
      return srf_engine::Json();
  }
}

srf_engine::msgs::rcl_interfaces::ParameterValue json_parameter_value(const srf_engine::Json& value,
                                                          std::uint8_t hint) {
  using Type = srf_engine::msgs::rcl_interfaces::ParameterType;
  srf_engine::msgs::rcl_interfaces::ParameterValue result;
  Type type = static_cast<Type>(hint);
  if (type == Type::NotSet) {
    if (value.is_bool()) {
      type = Type::Bool;
    } else if (value.is_number()) {
      type = std::floor(value.as_double()) == value.as_double() ? Type::Integer : Type::Double;
    } else if (value.is_string()) {
      type = Type::String;
    } else if (value.is_array()) {
      const auto& items = value.as_array();
      if (!items.empty() && items.front().is_bool()) {
        type = Type::BoolArray;
      } else if (!items.empty() && items.front().is_string()) {
        type = Type::StringArray;
      } else if (!items.empty() && items.front().is_number() &&
                 std::floor(items.front().as_double()) == items.front().as_double()) {
        type = Type::IntegerArray;
      } else {
        type = Type::DoubleArray;
      }
    }
  }
  result.type = static_cast<std::uint8_t>(type);
  switch (type) {
    case Type::Bool:
      result.bool_value = value.as_bool();
      break;
    case Type::Integer:
      result.integer_value = value.as_int();
      break;
    case Type::Double:
      result.double_value = value.as_double();
      break;
    case Type::String:
      result.string_value = value.as_string();
      break;
    case Type::BoolArray:
      for (const auto& item : value.as_array()) {
        result.bool_array_value.push_back(item.as_bool());
      }
      break;
    case Type::IntegerArray:
      for (const auto& item : value.as_array()) {
        result.integer_array_value.push_back(item.as_int());
      }
      break;
    case Type::DoubleArray:
      for (const auto& item : value.as_array()) {
        result.double_array_value.push_back(item.as_double());
      }
      break;
    case Type::StringArray:
      for (const auto& item : value.as_array()) {
        result.string_array_value.push_back(item.as_string());
      }
      break;
    case Type::NotSet:
    default:
      break;
  }
  return result;
}

std::map<std::string, srf_engine::Json> json_object_map(const srf_engine::Json& value) {
  std::map<std::string, srf_engine::Json> result;
  for (const auto& [key, item] : value.as_object()) {
    result[key] = item;
  }
  return result;
}

}  // namespace

struct WebRpc::Impl {
  explicit Impl(srf_engine::Context& context_value) : context(context_value) {}
  ~Impl() { shutdown(); }

  srf_engine::Context& context;
  std::mutex methods_mutex;
  std::map<std::string, Handler> methods;
  struct Task {
    srf_engine::Json id;
    std::string method;
    srf_engine::Json params;
    Reply reply;
  };
  std::mutex queue_mutex;
  std::condition_variable queue_cv;
  std::deque<Task> queue;
  std::thread worker;
  std::atomic<bool> stopping{false};
  bool started = false;

  void start() {
    if (started) {
      return;
    }
    started = true;
    stopping.store(false);
    worker = std::thread([this] { loop(); });
  }

  void shutdown() {
    stopping.store(true);
    queue_cv.notify_all();
    if (worker.joinable()) {
      worker.join();
    }
  }

  void loop() {
    while (true) {
      Task task;
      {
        std::unique_lock<std::mutex> lock(queue_mutex);
        queue_cv.wait(lock, [this] { return stopping.load() || !queue.empty(); });
        if (queue.empty()) {
          if (stopping.load()) {
            return;
          }
          continue;
        }
        task = std::move(queue.front());
        queue.pop_front();
      }
      if (stopping.load()) {
        return;
      }
      Handler handler;
      {
        std::lock_guard<std::mutex> lock(methods_mutex);
        const auto found = methods.find(task.method);
        if (found != methods.end()) {
          handler = found->second;
        }
      }
      srf_engine::Json response = srf_engine::Json::object();
      response["id"] = task.id;
      if (!handler) {
        response["ok"] = false;
        response["error"] = "unknown method: " + task.method;
      } else {
        try {
          const Notify notify = [reply = task.reply](const std::string& event,
                                                     const srf_engine::Json& params) {
            srf_engine::Json message = srf_engine::Json::object();
            message["event"] = event;
            message["params"] = params;
            reply(message.dump());
          };
          srf_engine::Json result = handler(task.params, notify);
          response["ok"] = true;
          response["result"] = std::move(result);
        } catch (const std::exception& error) {
          response["ok"] = false;
          response["error"] = error.what();
        }
      }
      if (task.reply) {
        task.reply(response.dump());
      }
    }
  }
};

WebRpc::WebRpc(srf_engine::Context& context) : impl_(std::make_unique<Impl>(context)) {}
WebRpc::~WebRpc() { shutdown(); }

void WebRpc::add(std::string method, Handler handler) {
  std::lock_guard<std::mutex> lock(impl_->methods_mutex);
  impl_->methods[std::move(method)] = std::move(handler);
}

void WebRpc::start() { impl_->start(); }
void WebRpc::shutdown() { impl_->shutdown(); }

void WebRpc::handle(const std::string& text, Reply reply) {
  if (text.size() > 1024u * 1024u) {
    srf_engine::Json response = srf_engine::Json::object();
    response["ok"] = false;
    response["error"] = "RPC request too large";
    if (reply) {
      reply(response.dump());
    }
    return;
  }
  const auto parsed = srf_engine::Json::parse(text);
  if (!parsed || !parsed->is_object()) {
    srf_engine::Json response = srf_engine::Json::object();
    response["ok"] = false;
    response["error"] = "invalid JSON";
    if (reply) {
      reply(response.dump());
    }
    return;
  }
  Impl::Task task;
  task.id = (*parsed)["id"];
  task.method = (*parsed)["method"].as_string();
  task.params = (*parsed)["params"];
  task.reply = std::move(reply);
  if (task.method.empty()) {
    srf_engine::Json response = srf_engine::Json::object();
    response["id"] = task.id;
    response["ok"] = false;
    response["error"] = "method가 없다";
    if (task.reply) {
      task.reply(response.dump());
    }
    return;
  }
  {
    std::lock_guard<std::mutex> lock(impl_->queue_mutex);
    if (impl_->queue.size() >= 256) {
      impl_->queue.pop_front();
    }
    impl_->queue.push_back(std::move(task));
  }
  impl_->queue_cv.notify_one();
}

void register_default_web_rpc(WebRpc& rpc, srf_engine::Context& context) {
  // 스케줄 (scheduler 노드): {"method":"add|update|remove|list|history|run|cancel","params":{...}} → 그 서비스의 JSON
  rpc.add("scheduler/call", [&context](const srf_engine::Json& params, const WebRpc::Notify&) {
    const std::string method = params["method"].as_string();
    try {
      const auto response = context.services().call<srf_engine::msgs::String, srf_engine::msgs::String>(
          "scheduler/" + method, srf_engine::msgs::String{params["params"].is_object() ? params["params"].dump() : "{}"});
      return srf_engine::Json::parse(response.data).value_or(srf_engine::Json(response.data));
    } catch (const std::exception& error) {
      srf_engine::Json result = srf_engine::Json::object();
      result["ok"] = false;
      result["error"] = std::string("scheduler 노드 없음: ") + error.what();
      return result;
    }
  });

  // 장비 명령 (resource_monitor): 한 번 실행 · 웹 터미널 (출력은 토픽 system/terminal/out). 그대로 넘긴다
  for (const char* service : {"system/command", "system/terminal/open", "system/terminal/in", "system/terminal/resize", "system/terminal/close"}) {
    rpc.add(service, [&context, service](const srf_engine::Json& params, const WebRpc::Notify&) {
      try {
        const auto response = context.services().call<srf_engine::msgs::String, srf_engine::msgs::String>(service, srf_engine::msgs::String{params.dump()});
        return srf_engine::Json::parse(response.data).value_or(srf_engine::Json(response.data));
      } catch (const std::exception& error) {
        srf_engine::Json result = srf_engine::Json::object();
        result["ok"] = false;
        result["error"] = std::string(service) + " 없음: " + error.what();
        return result;
      }
    });
  }

  // 지도 마커·구역 (map_marker 노드). JSON 모양은 map_markers 토픽과 같다.
  rpc.add("markers/upsert", [&context](const srf_engine::Json& params, const WebRpc::Notify&) {
    const auto pose_of = [](const srf_engine::Json& j) {
      srf_engine::msgs::Pose pose;
      pose.position = {j["position"]["x"].as_double(), j["position"]["y"].as_double(), j["position"]["z"].as_double()};
      const srf_engine::Json& q = j["orientation"];
      pose.orientation = q.is_object() ? srf_engine::msgs::Quaternion{q["x"].as_double(), q["y"].as_double(), q["z"].as_double(),
                                                          q["w"].as_double(1.0)}
                                       : srf_engine::msgs::Quaternion{0, 0, 0, 1};
      return pose;
    };
    const auto vector_of = [](const srf_engine::Json& j) {
      return srf_engine::msgs::Vector3{j["x"].as_double(), j["y"].as_double(), j["z"].as_double()};
    };
    const auto properties_of = [](const srf_engine::Json& j) {
      std::vector<srf_engine::msgs::KeyValue> out;
      if (j.is_object()) {
        for (const auto& [key, value] : j.as_object()) {
          out.push_back({key, value.is_string() ? value.as_string() : value.dump()});
        }
      }
      return out;
    };
    srf_engine::msgs::MapMarkers request;
    if (params["markers"].is_array()) {
      for (const auto& j : params["markers"].as_array()) {
        srf_engine::msgs::MapMarker m;
        m.name = j["name"].as_string();
        m.kind = j["kind"].as_string();
        m.frame_id = j["frame_id"].as_string("map");
        m.owner = j["owner"].as_string();
        m.pose = pose_of(j["pose"]);
        m.scale = vector_of(j["scale"]);
        m.properties = properties_of(j["properties"]);
        m.lifetime = j["lifetime"].as_double();
        m.persistent = j["persistent"].as_bool(true);
        if (!m.name.empty()) request.markers.push_back(std::move(m));
      }
    }
    if (params["zones"].is_array()) {
      for (const auto& j : params["zones"].as_array()) {
        srf_engine::msgs::MapZone z;
        z.name = j["name"].as_string();
        z.kind = j["kind"].as_string();
        z.frame_id = j["frame_id"].as_string("map");
        z.owner = j["owner"].as_string();
        z.shape = j["shape"].as_string("polygon");
        if (j["polygon"].is_array()) {
          for (const auto& p : j["polygon"].as_array()) z.polygon.push_back({p["x"].as_double(), p["y"].as_double(), 0.0});
        }
        z.min_z = j["min_z"].as_double();
        z.max_z = j["max_z"].as_double();
        if (j["pose"].is_object()) z.pose = pose_of(j["pose"]);
        z.size = vector_of(j["size"]);
        z.properties = properties_of(j["properties"]);
        z.lifetime = j["lifetime"].as_double();
        z.persistent = j["persistent"].as_bool(true);
        if (!z.name.empty()) request.zones.push_back(std::move(z));
      }
    }
    const auto response = context.services().call<srf_engine::msgs::MapMarkers, srf_engine::msgs::Bool>("map_marker/upsert", request);
    srf_engine::Json result = srf_engine::Json::object();
    result["ok"] = response.data;
    return result;
  });

  rpc.add("markers/remove", [&context](const srf_engine::Json& params, const WebRpc::Notify&) {
    std::string names;
    for (const auto& name : params["names"].as_array()) {
      names += name.as_string() + ",";
    }
    const auto response = context.services().call<srf_engine::msgs::String, srf_engine::msgs::Bool>("map_marker/remove", srf_engine::msgs::String{names});
    srf_engine::Json result = srf_engine::Json::object();
    result["ok"] = response.data;
    return result;
  });

  rpc.add("markers/save", [&context](const srf_engine::Json& params, const WebRpc::Notify&) {
    // 빈 경로 = 지금 지도의 markers.yaml (map_catalog가 불러온 지도)
    const auto response = context.services().call<srf_engine::msgs::String, srf_engine::msgs::Bool>(
        "map_marker/save", srf_engine::msgs::String{params["path"].as_string()});
    srf_engine::Json result = srf_engine::Json::object();
    result["ok"] = response.data;
    return result;
  });

  rpc.add("params/get", [&context](const srf_engine::Json& params, const WebRpc::Notify&) {
    srf_engine::msgs::rcl_interfaces::GetParametersRequest request;
    for (const auto& name : params["names"].as_array()) {
      request.names.push_back(name.as_string());
    }
    const std::string node_name = params["node"].as_string();
    const auto response = context.services().call<
        srf_engine::msgs::rcl_interfaces::GetParametersRequest,
        srf_engine::msgs::rcl_interfaces::GetParametersResponse>(node_name + "/get_parameters", request);
    srf_engine::Json values = srf_engine::Json::object();
    for (std::size_t i = 0; i < request.names.size() && i < response.values.size(); ++i) {
      values[request.names[i]] = parameter_value_json(response.values[i]);
    }
    srf_engine::Json result = srf_engine::Json::object();
    result["values"] = std::move(values);
    return result;
  });

  rpc.add("params/set", [&context](const srf_engine::Json& params, const WebRpc::Notify&) {
    const std::string node_name = params["node"].as_string();
    const auto requested = json_object_map(params["parameters"]);
    // 현재 타입을 먼저 읽어 int/double 구분을 보존한다.
    srf_engine::msgs::rcl_interfaces::GetParametersRequest query;
    for (const auto& [name, value] : requested) {
      (void)value;
      query.names.push_back(name);
    }
    std::map<std::string, std::uint8_t> hints;
    try {
      const auto current = context.services().call<
          srf_engine::msgs::rcl_interfaces::GetParametersRequest,
          srf_engine::msgs::rcl_interfaces::GetParametersResponse>(node_name + "/get_parameters", query);
      for (std::size_t i = 0; i < query.names.size() && i < current.values.size(); ++i) {
        hints[query.names[i]] = current.values[i].type;
      }
    } catch (const std::exception&) {
    }
    srf_engine::msgs::rcl_interfaces::SetParametersRequest request;
    for (const auto& [name, value] : requested) {
      srf_engine::msgs::rcl_interfaces::Parameter parameter;
      parameter.name = name;
      parameter.value = json_parameter_value(value, hints.count(name) ? hints[name] : 0);
      request.parameters.push_back(std::move(parameter));
    }
    const auto response = context.services().call<
        srf_engine::msgs::rcl_interfaces::SetParametersRequest,
        srf_engine::msgs::rcl_interfaces::SetParametersResponse>(node_name + "/set_parameters", request);
    srf_engine::Json results = srf_engine::Json::array();
    for (const auto& item : response.results) {
      srf_engine::Json entry = srf_engine::Json::object();
      entry["successful"] = item.successful;
      entry["reason"] = item.reason;
      results.push(std::move(entry));
    }
    srf_engine::Json result = srf_engine::Json::object();
    result["results"] = std::move(results);
    return result;
  });

  rpc.add("controller/switch", [&context](const srf_engine::Json& params, const WebRpc::Notify&) {
    srf_engine::control::SwitchControllerRequest request;
    for (const auto& item : params["start"].as_array()) {
      request.start_controllers.push_back(item.as_string());
    }
    for (const auto& item : params["stop"].as_array()) {
      request.stop_controllers.push_back(item.as_string());
    }
    request.strictness = params["strictness"].as_int(1);
    const auto response = context.services().call<srf_engine::control::SwitchControllerRequest,
                                                  srf_engine::control::SwitchControllerResponse>(
        "controller_manager/switch_controller", request);
    srf_engine::Json result = srf_engine::Json::object();
    result["ok"] = response.ok;
    result["message"] = response.message;
    return result;
  });

  rpc.add("rl/reload", [&context](const srf_engine::Json&, const WebRpc::Notify&) {
    const auto response = context.services().call<srf_engine::msgs::TriggerRequest, srf_engine::msgs::TriggerResponse>(
        "rl_nav_controller/reload", srf_engine::msgs::TriggerRequest{});
    srf_engine::Json result = srf_engine::Json::object();
    result["ok"] = response.success;
    result["message"] = response.message;
    return result;
  });
}

}  // namespace srf_viz::web
