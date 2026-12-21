#include "srf_viz/core/map/layers/polygon_layer.hpp"

#include <cmath>
#include <utility>

namespace srf_viz::core {

PolygonLayer::PolygonLayer(std::string id, std::string title, Source source)
    : Layer(std::move(id), std::move(title)), source_(std::move(source)) {}

void PolygonLayer::draw(MapPainter& painter) const {
  if (!source_) return;
  for (const auto& item : source_()) {
    if (item.points.size() < 2) continue;
    Color fill = item.color;
    fill.a = 60;
    painter.polygon(item.points, item.color, item.points.size() >= 3 ? std::optional<Color>(fill) : std::nullopt);
    if (!item.label.empty()) {
      Point2 c{};
      for (const auto& p : item.points) c = {c.x + p.x, c.y + p.y};
      painter.text({c.x / static_cast<double>(item.points.size()), c.y / static_cast<double>(item.points.size())}, item.label, item.color);
    }
  }
}

}  // namespace srf_viz::core
