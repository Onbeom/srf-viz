#pragma once
// costmap 비용 (팽창 · 치명) (Layer)
#include <memory>
#include <string>

#include "srf_engine/msgs.hpp"

#include "srf_viz/core/map/layer.hpp"

#include "srf_viz/core/map/cost_grid.hpp"
#include "srf_viz/core/topic_slot.hpp"

namespace srf_viz::core {

class CostmapLayer final : public Layer {
 public:
  CostmapLayer(std::string id, std::string title, TopicSlot<srf_engine::msgs::OccupancyGrid>& slot, bool visible = false);
  void draw(MapPainter& painter) const override;

 private:
  TopicSlot<srf_engine::msgs::OccupancyGrid>& slot_;
  mutable CostGrid cache_;
  // 판(version) 이 아니라 메시지로 기억한다 — 보는 로봇이 바뀌면 판은 그대로여도 메시지가 바뀐다
  mutable std::shared_ptr<const srf_engine::msgs::OccupancyGrid> cached_message_;
};

}  // namespace srf_viz::core
