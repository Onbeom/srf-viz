#include "srf_viz/core/map/layers/grid_layer.hpp"

#include <cmath>
#include <utility>

namespace srf_viz::core {

GridLayer::GridLayer(std::string id, std::string title, TopicSlot<srf_engine::msgs::OccupancyGrid>& slot)
    : Layer(std::move(id), std::move(title)), slot_(slot) {}

const MapGrid& GridLayer::grid() const {
  if (auto message = slot_.latest(); message != cached_message_) {
    cache_ = message ? MapGrid(*message) : MapGrid();
    cached_message_ = std::move(message);
  }
  return cache_;
}

void GridLayer::draw(MapPainter& painter) const {
  if (const auto& g = grid(); !g.empty()) painter.grid(g);
}

std::optional<Bounds> GridLayer::bounds() const {
  const auto& g = grid();
  if (g.empty()) return std::nullopt;
  return g.frame().bounds();
}

}  // namespace srf_viz::core
