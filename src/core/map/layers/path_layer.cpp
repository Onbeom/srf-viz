#include "srf_viz/core/map/layers/path_layer.hpp"

#include <cmath>
#include <utility>

namespace srf_viz::core {

PathLayer::PathLayer(std::string id, std::string title, TopicSlot<srf_engine::msgs::Path>& slot, const Frames& frames, Color color)
    : Layer(std::move(id), std::move(title)), slot_(slot), frames_(frames), color_(color) {}

void PathLayer::draw(MapPainter& painter) const {
  const auto path = slot_.latest();
  if (!path || path->poses.size() < 2) return;
  std::vector<Point2> local;
  local.reserve(path->poses.size());
  for (const auto& p : path->poses) local.push_back({p.pose.position.x, p.pose.position.y});
  const auto points = frames_.to_fixed(path->header.frame_id, local);
  painter.polyline(points, color_, 2.0);
}

}  // namespace srf_viz::core
