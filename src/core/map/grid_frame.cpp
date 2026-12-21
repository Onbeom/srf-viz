#include "srf_viz/core/map/grid_frame.hpp"

#include <algorithm>
#include <cmath>

#include "srf_viz/core/frames.hpp"

namespace srf_viz::core {

GridFrame::GridFrame(const srf_engine::msgs::MapMetaData& info)
    : width_(static_cast<int>(info.width)),
      height_(static_cast<int>(info.height)),
      resolution_(info.resolution > 0.0 ? info.resolution : 0.05),
      origin_x_(info.origin.position.x),
      origin_y_(info.origin.position.y) {
  const double yaw = yaw_of(info.origin.orientation);
  cos_ = std::cos(yaw);
  sin_ = std::sin(yaw);
}

std::pair<int, int> GridFrame::index(int level, Point2 world) const {
  const double dx = world.x - origin_x_;
  const double dy = world.y - origin_y_;
  const double gx = (cos_ * dx + sin_ * dy) / resolution_;  // 원점 회전을 되돌린다
  const double gy = (-sin_ * dx + cos_ * dy) / resolution_;
  const double cell = std::ldexp(1.0, std::max(0, level));
  return {static_cast<int>(std::floor(gx / cell)), static_cast<int>(std::floor(gy / cell))};
}

Point2 GridFrame::center(int ix, int iy) const {
  const double gx = (ix + 0.5) * resolution_;
  const double gy = (iy + 0.5) * resolution_;
  return {origin_x_ + cos_ * gx - sin_ * gy, origin_y_ + sin_ * gx + cos_ * gy};
}

Bounds GridFrame::bounds() const {
  const double w = width_ * resolution_;
  const double h = height_ * resolution_;
  const Point2 corners[] = {{0, 0}, {w, 0}, {0, h}, {w, h}};
  Bounds b{1e18, 1e18, -1e18, -1e18};
  for (const auto& c : corners) {
    const double x = origin_x_ + cos_ * c.x - sin_ * c.y;
    const double y = origin_y_ + sin_ * c.x + cos_ * c.y;
    b.min_x = std::min(b.min_x, x);
    b.min_y = std::min(b.min_y, y);
    b.max_x = std::max(b.max_x, x);
    b.max_y = std::max(b.max_y, y);
  }
  return b;
}

}  // namespace srf_viz::core
