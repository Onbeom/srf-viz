#include "srf_viz/core/map/tools/tool_support.hpp"

#include <cmath>
#include <numbers>

namespace srf_viz::core {

bool turn_by_key(const Key& key, double& yaw) {
  constexpr double kDeg = std::numbers::pi / 180.0;
  double step = 0.0;
  if (key == "[") step = 15.0;
  else if (key == "]") step = -15.0;
  else if (key == "{") step = 1.0;
  else if (key == "}") step = -1.0;
  else return false;
  yaw = normalize_angle(yaw + step * kDeg);
  return true;
}

double heading(Point2 from, Point2 to, double fallback) {
  const double dx = to.x - from.x;
  const double dy = to.y - from.y;
  return std::hypot(dx, dy) < 1e-6 ? fallback : std::atan2(dy, dx);
}

}  // namespace srf_viz::core
