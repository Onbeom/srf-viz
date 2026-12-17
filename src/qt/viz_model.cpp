#include "srf_viz/qt/viz_model.hpp"

#include <chrono>
#include <utility>

#include "srf_engine/msgs/rcl_interfaces.hpp"
#include "srf_engine/parameter_rpc.hpp"
#include "srf_engine/control/controller_manager_node.hpp"

namespace srf_viz::qt {

namespace {
constexpr const char* kRosoutTopic = "rosout";
}

VizModel::VizModel(srf_engine::Context& context)
    : node_(context, "Viz"),
      listener_(buffer_, node_) {
  subscribe_latest<srf_engine::msgs::LaserScan>("scan", scan_, srf_engine::QOS_SENSOR_DATA);
  subscribe_latest<srf_engine::msgs::Imu>("imu", imu_, srf_engine::QOS_SENSOR_DATA);
  subscribe_latest<srf_engine::msgs::Odometry>("odom", odom_, srf_engine::QOS_SENSOR_DATA);
  subscribe_latest<srf_engine::msgs::Odometry>("odometry/filtered", filtered_, srf_engine::QOS_SENSOR_DATA);
  subscribe_latest<srf_engine::msgs::OccupancyGrid>("map", map_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::OccupancyGrid>("global_costmap/costmap", global_costmap_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::OccupancyGrid>("local_costmap/costmap", local_costmap_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::PointCloud2>("global_costmap/costmap_voxels", global_costmap_voxels_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::PointCloud2>("local_costmap/costmap_voxels", local_costmap_voxels_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::Path>("plan", plan_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::Path>("local_plan", local_plan_, srf_engine::QOS_SENSOR_DATA);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stats_["diagnostics"] =
        Stat{std::string(srf_engine::msgs::message_type_name<srf_engine::msgs::DiagnosticArray>()), 0, 0.0, 0.0};
  }
  node_.subscribe<srf_engine::msgs::DiagnosticArray>(
      "diagnostics", [this](const srf_engine::msgs::DiagnosticArray& message) { store_diagnostics(message); },
      srf_engine::QOS_DEFAULT);
  subscribe_latest<srf_engine::msgs::String>(srf_engine::ROBOT_DESCRIPTION_TOPIC_NAME, robot_description_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::String>("map_list", map_list_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::String>("map_status", map_status_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::String>("goal_status", goal_status_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::String>("collision_status", collision_status_, srf_engine::QOS_LATCHED);
  subscribe_latest<srf_engine::msgs::String>("arm_status", arm_status_, srf_engine::QOS_DEFAULT);
  subscribe_latest<srf_engine::msgs::String>("rl_nav_status", rl_nav_status_, srf_engine::QOS_DEFAULT);
  subscribe_latest<srf_engine::msgs::String>("moveit_status", moveit_status_, srf_engine::QOS_DEFAULT);
  subscribe_latest<srf_engine::msgs::String>("moveit_state", moveit_state_, srf_engine::QOS_DEFAULT);
  subscribe_latest<srf_engine::msgs::PoseStamped>("moveit_target_pose", moveit_target_pose_, srf_engine::QOS_DEFAULT);
  subscribe_latest<srf_engine::msgs::Path>("moveit_arm", moveit_arm_, srf_engine::QOS_DEFAULT);
  subscribe_latest<srf_engine::msgs::Path>("moveit_path", moveit_path_, srf_engine::QOS_DEFAULT);
  subscribe_latest<srf_engine::msgs::JointState>("joint_states", joint_states_, srf_engine::QOS_DEFAULT);
  subscribe_latest<srf_engine::msgs::String>("slam_status", slam_status_, srf_engine::QOS_LATCHED);
  subscribe_stats_only(srf_tf::TF_TOPIC_NAME, "tf2_msgs/TFMessage", srf_engine::QOS_TF);
  subscribe_stats_only(srf_tf::TF_STATIC_TOPIC_NAME, "tf2_msgs/TFMessage", srf_engine::QOS_TF_STATIC);
  subscribe_stats_only(kRosoutTopic, "rcl_interfaces/Log", srf_engine::QOS_DEFAULT);
  node_.subscribe<srf_engine::msgs::Log>(kRosoutTopic, [this](const srf_engine::msgs::Log& log) { store_log(log); }, srf_engine::QOS_DEFAULT);
}

VizModel::~VizModel() {
  node_.shutdown();
}

void VizModel::subscribe_stats_only(const std::string& topic, const std::string& type, srf_engine::QoS qos) {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stats_[topic] = Stat{type, 0, 0.0, 0.0};
  }
  if (topic == srf_tf::TF_TOPIC_NAME) {
    node_.subscribe<srf_engine::msgs::TFMessage>(
        topic,
        [this, topic](const srf_engine::msgs::TFMessage&) {
          const double now = monotonic_now();
          std::lock_guard<std::mutex> lock(mutex_);
          auto& stat = stats_[topic];
          ++stat.count;
          if (stat.count == 1) {
            stat.first = now;
          }
          stat.last = now;
        },
        qos);
  } else if (topic == srf_tf::TF_STATIC_TOPIC_NAME) {
    node_.subscribe<srf_engine::msgs::TFMessage>(
        topic,
        [this, topic](const srf_engine::msgs::TFMessage&) {
          const double now = monotonic_now();
          std::lock_guard<std::mutex> lock(mutex_);
          auto& stat = stats_[topic];
          ++stat.count;
          if (stat.count == 1) {
            stat.first = now;
          }
          stat.last = now;
        },
        qos);
  } else if (topic == kRosoutTopic) {
    node_.subscribe<srf_engine::msgs::Log>(
        topic,
        [this, topic](const srf_engine::msgs::Log&) {
          const double now = monotonic_now();
          std::lock_guard<std::mutex> lock(mutex_);
          auto& stat = stats_[topic];
          ++stat.count;
          if (stat.count == 1) {
            stat.first = now;
          }
          stat.last = now;
        },
        qos);
  }
}

void VizModel::store_log(const srf_engine::msgs::Log& log) {
  std::lock_guard<std::mutex> lock(mutex_);
  logs_.push_back(log);
  while (logs_.size() > 50) {
    logs_.pop_front();
  }
}

void VizModel::store_diagnostics(const srf_engine::msgs::DiagnosticArray& message) {
  const double now = monotonic_now();
  std::lock_guard<std::mutex> lock(mutex_);
  auto merged = diagnostics_ ? std::make_shared<srf_engine::msgs::DiagnosticArray>(*diagnostics_)
                             : std::make_shared<srf_engine::msgs::DiagnosticArray>();
  merged->header = message.header;
  for (const auto& status : message.status) {
    bool replaced = false;
    for (auto& existing : merged->status) {
      if (existing.name == status.name) {
        existing = status;
        replaced = true;
        break;
      }
    }
    if (!replaced) {
      merged->status.push_back(status);
    }
  }
  diagnostics_ = std::move(merged);
  auto& stat = stats_["diagnostics"];
  ++stat.count;
  if (stat.count == 1) {
    stat.first = now;
  }
  stat.last = now;
}

double VizModel::monotonic_now() {
  return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void VizModel::set_fixed_frame(std::string frame) {
  fixed_frame_ = std::move(frame);
}

std::shared_ptr<const srf_engine::msgs::LaserScan> VizModel::scan() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return scan_;
}
std::shared_ptr<const srf_engine::msgs::Imu> VizModel::imu() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return imu_;
}
std::shared_ptr<const srf_engine::msgs::Odometry> VizModel::odom() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return odom_;
}
std::shared_ptr<const srf_engine::msgs::Odometry> VizModel::filtered() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return filtered_;
}
std::shared_ptr<const srf_engine::msgs::OccupancyGrid> VizModel::map() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return map_;
}
std::shared_ptr<const srf_engine::msgs::PointCloud2> VizModel::global_costmap_voxels() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return global_costmap_voxels_;
}
std::shared_ptr<const srf_engine::msgs::PointCloud2> VizModel::local_costmap_voxels() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return local_costmap_voxels_;
}
std::shared_ptr<const srf_engine::msgs::OccupancyGrid> VizModel::global_costmap() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return global_costmap_;
}
std::shared_ptr<const srf_engine::msgs::OccupancyGrid> VizModel::local_costmap() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return local_costmap_;
}
std::shared_ptr<const srf_engine::msgs::Path> VizModel::plan() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return plan_;
}
std::shared_ptr<const srf_engine::msgs::Path> VizModel::local_plan() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return local_plan_;
}
std::shared_ptr<const srf_engine::msgs::DiagnosticArray> VizModel::diagnostics() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return diagnostics_;
}
std::shared_ptr<const srf_engine::msgs::String> VizModel::robot_description() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return robot_description_;
}

std::shared_ptr<const srf_engine::msgs::String> VizModel::map_list() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return map_list_;
}

std::shared_ptr<const srf_engine::msgs::String> VizModel::map_status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return map_status_;
}

std::shared_ptr<const srf_engine::msgs::String> VizModel::goal_status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return goal_status_;
}

std::shared_ptr<const srf_engine::msgs::String> VizModel::collision_status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return collision_status_;
}

std::shared_ptr<const srf_engine::msgs::String> VizModel::arm_status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return arm_status_;
}

std::shared_ptr<const srf_engine::msgs::String> VizModel::rl_nav_status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return rl_nav_status_;
}

std::shared_ptr<const srf_engine::msgs::String> VizModel::moveit_status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return moveit_status_;
}

std::shared_ptr<const srf_engine::msgs::String> VizModel::moveit_state() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return moveit_state_;
}

std::shared_ptr<const srf_engine::msgs::PoseStamped> VizModel::moveit_target_pose() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return moveit_target_pose_;
}

std::shared_ptr<const srf_engine::msgs::Path> VizModel::moveit_arm() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return moveit_arm_;
}

std::shared_ptr<const srf_engine::msgs::Path> VizModel::moveit_path() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return moveit_path_;
}

std::shared_ptr<const srf_engine::msgs::JointState> VizModel::joint_states() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return joint_states_;
}

std::shared_ptr<const srf_engine::msgs::String> VizModel::slam_status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return slam_status_;
}


std::vector<srf_engine::msgs::Log> VizModel::logs() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return {logs_.begin(), logs_.end()};
}

std::vector<VizModel::TopicRow> VizModel::topic_rows() const {
  const double now = monotonic_now();
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<TopicRow> rows;
  rows.reserve(stats_.size());
  for (const auto& [topic, stat] : stats_) {
    const double span = stat.last - stat.first;
    const double hz = stat.count > 1 && span > 0.0 ? static_cast<double>(stat.count - 1) / span : 0.0;
    rows.push_back(TopicRow{topic, stat.type, stat.count, hz, stat.count > 0 && now - stat.last < 2.0});
  }
  return rows;
}

std::optional<srf_engine::msgs::PoseStamped> VizModel::pose_in_fixed(const std::string& frame, std::optional<double> stamp) const {
  if (frame.empty() || frame == fixed_frame_) {
    srf_engine::msgs::PoseStamped pose;
    pose.header.frame_id = fixed_frame_;
    pose.pose.orientation.w = 1.0;
    return pose;
  }
  const auto lookup = [&](const std::string& target) {
    try {
      return std::optional<srf_engine::msgs::TransformStamped>(
          buffer_.lookup_transform(target, frame, stamp));
    } catch (const srf_tf::TransformException&) {
      return std::optional<srf_engine::msgs::TransformStamped>{};
    }
  };
  auto transform = lookup(fixed_frame_);
  // SLAM idle/지도 없음: map→odom이 없으면 odom 기준으로 표시한다.
  // (웹 viz의 frameTransform과 같은 fallback)
  if (!transform && fixed_frame_ == "map") {
    transform = lookup("odom");
  }
  if (!transform) {
    return std::nullopt;
  }
  srf_engine::msgs::PoseStamped pose;
  pose.header.stamp = transform->header.stamp;
  pose.header.frame_id = fixed_frame_;
  pose.pose.position = {transform->transform.translation.x, transform->transform.translation.y,
                        transform->transform.translation.z};
  pose.pose.orientation = transform->transform.rotation;
  return pose;
}

std::optional<srf_engine::msgs::TransformStamped> VizModel::transform_in_fixed(const std::string& frame) const {
  if (frame.empty()) {
    return std::nullopt;
  }
  try {
    return buffer_.lookup_transform(fixed_frame_, frame, std::nullopt);
  } catch (const srf_tf::TransformException&) {
    if (fixed_frame_ == "map") {
      try {
        return buffer_.lookup_transform("odom", frame, std::nullopt);
      } catch (const srf_tf::TransformException&) {
      }
    }
    return std::nullopt;
  }
}

bool VizModel::parameter_read_only(const std::string& node_name, const std::string& name) {
  using namespace srf_engine::msgs::rcl_interfaces;
  DescribeParametersRequest request;
  request.names = {name};
  try {
    const auto response = node_.call_service<DescribeParametersRequest, DescribeParametersResponse>(node_name + "/describe_parameters", request);
    return !response.descriptors.empty() && response.descriptors[0].read_only;
  } catch (const std::exception&) {
    return false;
  }
}

bool VizModel::set_parameters(const std::string& node_name,
                              const std::map<std::string, srf_engine::ParamValue>& values,
                              std::string& error) {
  using namespace srf_engine::msgs::rcl_interfaces;
  SetParametersRequest request;
  for (const auto& [name, value] : values) {
    srf_engine::msgs::rcl_interfaces::Parameter parameter;
    parameter.name = name;
    parameter.value = srf_engine::parameter_value_message(value);
    request.parameters.push_back(std::move(parameter));
  }
  try {
    const auto response =
        node_.call_service<SetParametersRequest, SetParametersResponse>(
            node_name + "/set_parameters", request);
    for (const auto& result : response.results) {
      if (!result.successful) {
        error = result.reason;
        return false;
      }
    }
    return true;
  } catch (const std::exception& exception) {
    error = exception.what();
    return false;
  }
}

std::optional<srf_engine::ParamValue> VizModel::get_parameter(const std::string& node_name,
                                                  const std::string& name) {
  using namespace srf_engine::msgs::rcl_interfaces;
  GetParametersRequest request;
  request.names = {name};
  try {
    const auto response =
        node_.call_service<GetParametersRequest, GetParametersResponse>(
            node_name + "/get_parameters", request);
    if (response.values.empty() ||
        response.values[0].type == static_cast<std::uint8_t>(ParameterType::NotSet)) {
      return std::nullopt;
    }
    return srf_engine::param_value_from_message(response.values[0]);
  } catch (const std::exception&) {
    return std::nullopt;
  }
}

bool VizModel::switch_controller(const std::vector<std::string>& start,
                                 const std::vector<std::string>& stop, int strictness,
                                 std::string& error) {
  srf_engine::control::SwitchControllerRequest request;
  request.start_controllers = start;
  request.stop_controllers = stop;
  request.strictness = strictness;
  try {
    const auto response =
        node_.call_service<srf_engine::control::SwitchControllerRequest,
                           srf_engine::control::SwitchControllerResponse>(
            "controller_manager/switch_controller", request);
    error = response.message;
    return response.ok;
  } catch (const std::exception& exception) {
    error = exception.what();
    return false;
  }
}

bool VizModel::trigger(const std::string& service, std::string& message) {
  try {
    const auto response = node_.call_service<srf_engine::msgs::TriggerRequest, srf_engine::msgs::TriggerResponse>(
        service, srf_engine::msgs::TriggerRequest{});
    message = response.message;
    return response.success;
  } catch (const std::exception& exception) {
    message = exception.what();
    return false;
  }
}

void VizModel::publish_cmd_vel(double linear, double angular) {
  srf_engine::msgs::Twist twist;
  twist.linear.x = linear;
  twist.angular.z = angular;
  // twist_mux의 teleop priority(100)를 타도록 cmd_vel_teleop로 보낸다.
  // cmd_vel로 직접 보내면 smoother/collision monitor 출력과 경쟁한다.
  node_.publish("cmd_vel_teleop", twist, srf_engine::QOS_COMMAND);
}

}  // namespace srf_viz::qt
