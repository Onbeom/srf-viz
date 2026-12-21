#pragma once
// 격자의 자리: 해상도 · 원점 (원점 회전 포함) · 칸 수. 월드 ↔ 칸 변환 (MapGrid · CostGrid 공용)
#include <utility>

#include "srf_engine/msgs.hpp"
#include "srf_viz/core/map/geometry.hpp"

namespace srf_viz::core {

class GridFrame {
 public:
  GridFrame() = default;
  explicit GridFrame(const srf_engine::msgs::MapMetaData& info);

  [[nodiscard]] int width() const { return width_; }
  [[nodiscard]] int height() const { return height_; }
  [[nodiscard]] double resolution() const { return resolution_; }
  // level k 에서 (wx, wy) 가 들어가는 칸
  [[nodiscard]] std::pair<int, int> index(int level, Point2 world) const;
  // level 0 칸 (ix, iy) 의 가운데
  [[nodiscard]] Point2 center(int ix, int iy) const;
  [[nodiscard]] Bounds bounds() const;

 private:
  int width_ = 0;
  int height_ = 0;
  double resolution_ = 0.05;
  double origin_x_ = 0.0, origin_y_ = 0.0, cos_ = 1.0, sin_ = 0.0;
};

}  // namespace srf_viz::core
