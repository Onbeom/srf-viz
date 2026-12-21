#include "srf_viz/core/map/layers/costmap_layer.hpp"

#include <cmath>
#include <utility>

namespace srf_viz::core {

CostmapLayer::CostmapLayer(std::string id, std::string title, TopicSlot<srf_engine::msgs::OccupancyGrid>& slot, bool visible)
    : Layer(std::move(id), std::move(title), visible), slot_(slot) {}

void CostmapLayer::draw(MapPainter& painter) const {
  if (auto message = slot_.latest(); message != cached_message_) {
    cache_ = message ? CostGrid(*message) : CostGrid();
    cached_message_ = std::move(message);
  }
  if (!cache_.empty()) painter.costmap(cache_);
}

}  // namespace srf_viz::core
