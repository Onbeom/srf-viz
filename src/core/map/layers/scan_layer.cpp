#include "srf_viz/core/map/layers/scan_layer.hpp"

#include <cmath>
#include <utility>

namespace srf_viz::core {

ScanLayer::ScanLayer(std::string id, std::string title, TopicSlot<srf_engine::msgs::LaserScan>& slot, const Frames& frames, Color color)
    : Layer(std::move(id), std::move(title)), slot_(slot), frames_(frames), color_(color) {}

void ScanLayer::draw(MapPainter& painter) const {
  const auto scan = slot_.latest();
  if (!scan) return;
  std::vector<Point2> local;
  local.reserve(scan->ranges.size());
  for (std::size_t i = 0; i < scan->ranges.size(); ++i) {
    const double r = scan->ranges[i];
    if (!std::isfinite(r) || r < scan->range_min || r > scan->range_max) continue;
    const double a = scan->angle_min + static_cast<double>(i) * scan->angle_increment;
    local.push_back({r * std::cos(a), r * std::sin(a)});
  }
  for (const auto& p : frames_.to_fixed(scan->header.frame_id, local)) painter.dot(p, color_, 0.5);
}

}  // namespace srf_viz::core
