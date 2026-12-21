#include "srf_viz/core/static_transforms.hpp"

namespace srf_viz::core {

void StaticTransforms::remember(const std::string& robot, const srf_engine::msgs::TransformStamped& transform) {
  std::lock_guard<std::mutex> lock(mutex_);
  by_robot_[robot][transform.child_frame_id] = transform;
}

std::vector<srf_engine::msgs::TransformStamped> StaticTransforms::of(const std::string& robot) const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<srf_engine::msgs::TransformStamped> out;
  for (const auto& [name, children] : by_robot_) {
    if (!robot.empty() && name != robot) continue;
    for (const auto& [child, transform] : children) out.push_back(transform);
  }
  return out;
}

}  // namespace srf_viz::core
