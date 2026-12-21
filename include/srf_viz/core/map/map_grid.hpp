#pragma once
// OccupancyGrid 를 그리기용으로 줄인 것 (벽 우선 피라미드). 칸 종류 Unknown < Free < Occupied (큰 값이 이긴다), Outside = 지도 밖.
#include <cstdint>

#include "srf_engine/msgs.hpp"
#include "srf_viz/core/map/grid_frame.hpp"
#include "srf_viz/core/map/pyramid.hpp"

namespace srf_viz::core {

enum class Cell : std::uint8_t { Unknown = 0, Free = 1, Occupied = 2, Outside = 3 };

class MapGrid {
 public:
  static constexpr int kOccupiedAt = 65;  // 이 확률 이상이면 벽 (map_server occupied_thresh 0.65)

  MapGrid() = default;
  explicit MapGrid(const srf_engine::msgs::OccupancyGrid& grid);

  [[nodiscard]] bool empty() const { return pyramid_.empty(); }
  [[nodiscard]] const GridFrame& frame() const { return frame_; }
  [[nodiscard]] Cell at(int level, Point2 world) const;
  [[nodiscard]] Cell cell(int level, int ix, int iy) const { return pyramid_.at(level, ix, iy); }
  // 아는 칸 (빈 곳 · 벽) 인가 — 지도 밖 · 모르는 칸이면 false (목표를 찍을 수 있는 곳)
  [[nodiscard]] bool known(Point2 world) const {
    const Cell c = at(0, world);
    return c == Cell::Free || c == Cell::Occupied;
  }

 private:
  GridFrame frame_;
  Pyramid<Cell> pyramid_;
};

}  // namespace srf_viz::core
