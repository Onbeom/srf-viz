#pragma once
// 점유 지도 (Layer)
#include <optional>
#include <memory>
#include <string>

#include "srf_engine/msgs.hpp"

#include "srf_viz/core/map/layer.hpp"
#include "srf_viz/core/map/map_grid.hpp"

#include "srf_viz/core/topic_slot.hpp"

namespace srf_viz::core {

class GridLayer final : public Layer {
 public:
  GridLayer(std::string id, std::string title, TopicSlot<srf_engine::msgs::OccupancyGrid>& slot);
  void draw(MapPainter& painter) const override;
  [[nodiscard]] std::optional<Bounds> bounds() const override;
  [[nodiscard]] const MapGrid& grid() const;  // 캐시 (판이 바뀌면 다시 만든다)

 private:
  TopicSlot<srf_engine::msgs::OccupancyGrid>& slot_;
  mutable MapGrid cache_;
  // 판(version) 이 아니라 메시지로 기억한다 — 보는 로봇이 바뀌면 판은 그대로여도 메시지가 바뀐다
  mutable std::shared_ptr<const srf_engine::msgs::OccupancyGrid> cached_message_;
};

}  // namespace srf_viz::core
