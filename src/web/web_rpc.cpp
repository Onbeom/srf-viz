#include "srf/viz_web/web_rpc.hpp"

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

#include "srf/context.hpp"
#include "srf/msgs.hpp"
#include "srf/msgs/rcl_interfaces.hpp"
#include "srf/parameter_rpc.hpp"
#include "srf/control/controller_manager.hpp"

namespace srf::viz_web {

namespace {

Json parameter_value_json(const msgs::rcl_interfaces::ParameterValue& value) {
  using Type = msgs::rcl_interfaces::ParameterType;
  switch (static_cast<Type>(value.type)) {
    case Type::Bool:
      return Json(value.bool_value);
    case Type::Integer:
      return Json(value.integer_value);
    case Type::Double:
      return Json(value.double_value);
    case Type::String:
      return Json(value.string_value);
    case Type::BoolArray: {
      Json array = Json::array();
      for (const bool item : value.bool_array_value) {
        array.push(Json(item));
      }
      return array;
    }
    case Type::IntegerArray: {
      Json array = Json::array();
      for (const std::int64_t item : value.integer_array_value) {
        array.push(Json(item));
      }
      return array;
    }
    case Type::DoubleArray: {
      Json array = Json::array();
      for (const double item : value.double_array_value) {
        array.push(Json(item));
      }
      return array;
    }
    case Type::StringArray: {
      Json array = Json::array();
      for (const auto& item : value.string_array_value) {
        array.push(Json(item));
      }
      return array;
    }
    case Type::NotSet:
    default:
      return Json();
  }
}

msgs::rcl_interfaces::ParameterValue json_parameter_value(const Json& value,
                                                          std::uint8_t hint) {
  using Type = msgs::rcl_interfaces::ParameterType;
  msgs::rcl_interfaces::ParameterValue result;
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

std::map<std::string, Json> json_object_map(const Json& value) {
  std::map<std::string, Json> result;
  for (const auto& [key, item] : value.as_object()) {
    result[key] = item;
  }
  return result;
}

}  // namespace

struct WebRpc::Impl {
  explicit Impl(Context& context_value) : context(context_value) {}
  ~Impl() { shutdown(); }

  Context& context;
  std::mutex methods_mutex;
  std::map<std::string, Handler> methods;
  struct Task {
    Json id;
    std::string method;
    Json params;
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
      Json response = Json::object();
      response["id"] = task.id;
      if (!handler) {
        response["ok"] = false;
        response["error"] = "unknown method: " + task.method;
      } else {
        try {
          const Notify notify = [reply = task.reply](const std::string& event,
                                                     const Json& params) {
            Json message = Json::object();
            message["event"] = event;
            message["params"] = params;
            reply(message.dump());
          };
          Json result = handler(task.params, notify);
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

WebRpc::WebRpc(Context& context) : impl_(std::make_unique<Impl>(context)) {}
WebRpc::~WebRpc() { shutdown(); }

void WebRpc::add(std::string method, Handler handler) {
  std::lock_guard<std::mutex> lock(impl_->methods_mutex);
  impl_->methods[std::move(method)] = std::move(handler);
}

void WebRpc::start() { impl_->start(); }
void WebRpc::shutdown() { impl_->shutdown(); }

void WebRpc::handle(const std::string& text, Reply reply) {
  if (text.size() > 1024u * 1024u) {
    Json response = Json::object();
    response["ok"] = false;
    response["error"] = "RPC request too large";
    if (reply) {
      reply(response.dump());
    }
    return;
  }
  const auto parsed = Json::parse(text);
  if (!parsed || !parsed->is_object()) {
    Json response = Json::object();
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
    Json response = Json::object();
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

void register_default_web_rpc(WebRpc& rpc, Context& context) {
  // 스케줄 (scheduler 노드): {"method":"add|update|remove|list|history|run|cancel","params":{...}} → 그 서비스의 JSON
  rpc.add("scheduler/call", [&context](const Json& params, const WebRpc::Notify&) {
    const std::string method = params["method"].as_string();
    try {
      const auto response = context.services().call<msgs::String, msgs::String>(
          "scheduler/" + method, msgs::String{params["params"].is_object() ? params["params"].dump() : "{}"});
      return Json::parse(response.data).value_or(Json(response.data));
    } catch (const std::exception& error) {
      Json result = Json::object();
      result["ok"] = false;
      result["error"] = std::string("scheduler 노드 없음: ") + error.what();
      return result;
    }
  });

  // 장비 명령 (resource_monitor): 한 번 실행 · 웹 터미널 (출력은 토픽 system/terminal/out). 그대로 넘긴다
  for (const char* service : {"system/command", "system/terminal/open", "system/terminal/in", "system/terminal/resize", "system/terminal/close"}) {
    rpc.add(service, [&context, service](const Json& params, const WebRpc::Notify&) {
      try {
        const auto response = context.services().call<msgs::String, msgs::String>(service, msgs::String{params.dump()});
        return Json::parse(response.data).value_or(Json(response.data));
      } catch (const std::exception& error) {
        Json result = Json::object();
        result["ok"] = false;
        result["error"] = std::string(service) + " 없음: " + error.what();
        return result;
      }
    });
  }

  // 지도 마커·구역 (map_marker 노드). JSON 모양은 map_markers 토픽과 같다.
  rpc.add("markers/upsert", [&context](const Json& params, const WebRpc::Notify&) {
    const auto pose_of = [](const Json& j) {
      msgs::Pose pose;
      pose.position = {j["position"]["x"].as_double(), j["position"]["y"].as_double(), j["position"]["z"].as_double()};
      const Json& q = j["orientation"];
      pose.orientation = q.is_object() ? msgs::Quaternion{q["x"].as_double(), q["y"].as_double(), q["z"].as_double(),
                                                          q["w"].as_double(1.0)}
                                       : msgs::Quaternion{0, 0, 0, 1};
      return pose;
    };
    const auto vector_of = [](const Json& j) {
      return msgs::Vector3{j["x"].as_double(), j["y"].as_double(), j["z"].as_double()};
    };
    const auto properties_of = [](const Json& j) {
      std::vector<msgs::KeyValue> out;
      if (j.is_object()) {
        for (const auto& [key, value] : j.as_object()) {
          out.push_back({key, value.is_string() ? value.as_string() : value.dump()});
        }
      }
      return out;
    };
    msgs::MapMarkers request;
    if (params["markers"].is_array()) {
      for (const auto& j : params["markers"].as_array()) {
        msgs::MapMarker m;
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
        msgs::MapZone z;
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
    const auto response = context.services().call<msgs::MapMarkers, msgs::Bool>("map_marker/upsert", request);
    Json result = Json::object();
    result["ok"] = response.data;
    return result;
  });

  rpc.add("markers/remove", [&context](const Json& params, const WebRpc::Notify&) {
    std::string names;
    for (const auto& name : params["names"].as_array()) {
      names += name.as_string() + ",";
    }
    const auto response = context.services().call<msgs::String, msgs::Bool>("map_marker/remove", msgs::String{names});
    Json result = Json::object();
    result["ok"] = response.data;
    return result;
  });

  rpc.add("markers/save", [&context](const Json& params, const WebRpc::Notify&) {
    // 빈 경로 = 지금 지도의 markers.yaml (map_catalog가 불러온 지도)
    const auto response = context.services().call<msgs::String, msgs::Bool>(
        "map_marker/save", msgs::String{params["path"].as_string()});
    Json result = Json::object();
    result["ok"] = response.data;
    return result;
  });

  rpc.add("params/get", [&context](const Json& params, const WebRpc::Notify&) {
    msgs::rcl_interfaces::GetParametersRequest request;
    for (const auto& name : params["names"].as_array()) {
      request.names.push_back(name.as_string());
    }
    const std::string node_name = params["node"].as_string();
    const auto response = context.services().call<
        msgs::rcl_interfaces::GetParametersRequest,
        msgs::rcl_interfaces::GetParametersResponse>(node_name + "/get_parameters", request);
    Json values = Json::object();
    for (std::size_t i = 0; i < request.names.size() && i < response.values.size(); ++i) {
      values[request.names[i]] = parameter_value_json(response.values[i]);
    }
    Json result = Json::object();
    result["values"] = std::move(values);
    return result;
  });

  rpc.add("params/set", [&context](const Json& params, const WebRpc::Notify&) {
    const std::string node_name = params["node"].as_string();
    const auto requested = json_object_map(params["parameters"]);
    // 현재 타입을 먼저 읽어 int/double 구분을 보존한다.
    msgs::rcl_interfaces::GetParametersRequest query;
    for (const auto& [name, value] : requested) {
      (void)value;
      query.names.push_back(name);
    }
    std::map<std::string, std::uint8_t> hints;
    try {
      const auto current = context.services().call<
          msgs::rcl_interfaces::GetParametersRequest,
          msgs::rcl_interfaces::GetParametersResponse>(node_name + "/get_parameters", query);
      for (std::size_t i = 0; i < query.names.size() && i < current.values.size(); ++i) {
        hints[query.names[i]] = current.values[i].type;
      }
    } catch (const std::exception&) {
    }
    msgs::rcl_interfaces::SetParametersRequest request;
    for (const auto& [name, value] : requested) {
      msgs::rcl_interfaces::Parameter parameter;
      parameter.name = name;
      parameter.value = json_parameter_value(value, hints.count(name) ? hints[name] : 0);
      request.parameters.push_back(std::move(parameter));
    }
    const auto response = context.services().call<
        msgs::rcl_interfaces::SetParametersRequest,
        msgs::rcl_interfaces::SetParametersResponse>(node_name + "/set_parameters", request);
    Json results = Json::array();
    for (const auto& item : response.results) {
      Json entry = Json::object();
      entry["successful"] = item.successful;
      entry["reason"] = item.reason;
      results.push(std::move(entry));
    }
    Json result = Json::object();
    result["results"] = std::move(results);
    return result;
  });

  rpc.add("controller/switch", [&context](const Json& params, const WebRpc::Notify&) {
    srf::control::SwitchControllerRequest request;
    for (const auto& item : params["start"].as_array()) {
      request.start_controllers.push_back(item.as_string());
    }
    for (const auto& item : params["stop"].as_array()) {
      request.stop_controllers.push_back(item.as_string());
    }
    request.strictness = params["strictness"].as_int(1);
    const auto response = context.services().call<srf::control::SwitchControllerRequest,
                                                  srf::control::SwitchControllerResponse>(
        "controller_manager/switch_controller", request);
    Json result = Json::object();
    result["ok"] = response.ok;
    result["message"] = response.message;
    return result;
  });

  rpc.add("rl/reload", [&context](const Json&, const WebRpc::Notify&) {
    const auto response = context.services().call<msgs::TriggerRequest, msgs::TriggerResponse>(
        "rl_nav_controller/reload", msgs::TriggerRequest{});
    Json result = Json::object();
    result["ok"] = response.success;
    result["message"] = response.message;
    return result;
  });
}

}  // namespace srf::viz_web
