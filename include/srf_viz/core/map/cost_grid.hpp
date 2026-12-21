#pragma once
// costmap 비용 (0..100, 모름 -1 → 0) 을 같은 피라미드로. cost_color = 겹침 색
#include <cstdint>
#include <optional>

#include "srf_engine/msgs.hpp"
#include "srf_viz/core/map/grid_frame.hpp"
#include "srf_viz/core/map/pyramid.hpp"

namespace srf_viz::core {

class CostGrid {
 public:
  static constexpr std::uint8_t kLethal = 99;  // 이 이상 = 내접 · 치명

  CostGrid() = default;
  explicit CostGrid(const srf_engine::msgs::OccupancyGrid& grid);

  [[nodiscard]] bool empty() const { return pyramid_.empty(); }
  [[nodiscard]] const GridFrame& frame() const { return frame_; }
  // 0 = 비용 없음 (칠하지 않음), 1..98 팽창, 99..100 치명
  [[nodiscard]] std::uint8_t at(int level, Point2 world) const;
  [[nodiscard]] std::uint8_t cell(int level, int ix, int iy) const { return pyramid_.at(level, ix, iy); }

 private:
  GridFrame frame_;
  Pyramid<std::uint8_t> pyramid_;
};

// 비용 → 겹침 색 (0 이면 nullopt = 칠하지 않음)
[[nodiscard]] std::optional<Color> cost_color(std::uint8_t cost);

}  // namespace srf_viz::core
