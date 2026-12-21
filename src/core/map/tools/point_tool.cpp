#include "srf_viz/core/map/tools/point_tool.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

#include "srf_viz/core/map/map_scene.hpp"
#include "srf_viz/core/map/tools/tool_support.hpp"

namespace srf_viz::core {

PointTool::PointTool(std::string title, Color color, Callback on_point, bool one_shot)
    : title_(std::move(title)), color_(color), on_point_(std::move(on_point)), one_shot_(one_shot) {}

bool PointTool::on_key(const Key& key, MapScene& scene) {
  if (key != "enter") return false;
  if (on_point_) on_point_(scene.cursor());
  if (one_shot_) finished_ = true;
  return true;
}

bool PointTool::on_pointer(const PointerEvent& event, MapScene& scene) {
  (void)scene;
  if (event.button != 1) return false;
  if (event.kind != PointerEvent::Kind::Release) return true;  // 누르는 동안은 삼키고 뗄 때 찍는다
  if (on_point_) on_point_(event.world);
  if (one_shot_) finished_ = true;
  return true;
}

void PointTool::draw(MapPainter& painter, const MapScene& scene) const {
  if (scene.crosshair()) painter.dot(scene.cursor(), color_, 2.0);
}

}  // namespace srf_viz::core
