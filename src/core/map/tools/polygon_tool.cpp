#include "srf_viz/core/map/tools/polygon_tool.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

#include "srf_viz/core/map/map_scene.hpp"
#include "srf_viz/core/map/tools/tool_support.hpp"

namespace srf_viz::core {

PolygonTool::PolygonTool(std::string title, Color color, Callback on_polygon)
    : title_(std::move(title)), color_(color), on_polygon_(std::move(on_polygon)) {}

bool PolygonTool::close() {
  if (points_.size() < 3) return false;
  if (on_polygon_) on_polygon_(points_);
  finished_ = true;
  return true;
}

bool PolygonTool::on_key(const Key& key, MapScene& scene) {
  if (key == "enter") {
    points_.push_back(scene.cursor());
    return true;
  }
  if (key == "backspace") {
    if (!points_.empty()) points_.pop_back();
    return true;
  }
  if (key == "c") {
    close();
    return true;
  }
  return false;
}

bool PolygonTool::on_pointer(const PointerEvent& event, MapScene& scene) {
  (void)scene;
  if (event.kind != PointerEvent::Kind::Press) return false;
  if (event.button == 3) {
    close();  // 꼭짓점이 모자라면 아무 일 없이
    return true;
  }
  if (event.button != 1) return false;
  points_.push_back(event.world);
  return true;
}

void PolygonTool::draw(MapPainter& painter, const MapScene& scene) const {
  std::vector<Point2> shown = points_;
  if (scene.crosshair()) shown.push_back(scene.cursor());
  if (shown.size() >= 2) painter.polyline(shown, color_, 1.0);
  for (const auto& p : points_) painter.dot(p, color_, 1.5);
}

}  // namespace srf_viz::core
