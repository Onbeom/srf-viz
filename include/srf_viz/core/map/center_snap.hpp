#pragma once
// 웨이포인트를 벽 사이 가운데로 옮기기 (옛 CLI MapPage._center_point). 찍은 점 근처에서 "벽까지 가장 먼, 걸어서 갈 수 있는" 칸으로.
// 지도 가장자리 · 모르는 칸은 벽으로 본다. 벽 너머 · 다른 통로로는 옮기지 않는다 (BFS). 점수 = 벽까지 거리 − lambda × 옮긴 거리.
#include <optional>

#include "srf_viz/core/map/geometry.hpp"
#include "srf_viz/core/map/map_grid.hpp"

namespace srf_viz::core {

class CenterSnap {
 public:
  struct Options {
    double search_m = 1.2;    // 옮길 수 있는 최대 거리
    double margin_m = 1.2;    // 벽까지 거리 계산 여유 (검색 반경 밖 벽도 셈에 넣는다)
    double lambda = 0.7;      // 가운데 선호 vs 찍은 자리 유지 — 클수록 가운데로
    double min_gain_m = 0.05; // 이만큼도 안 넓어지면 찍은 자리 그대로
  };
  struct Result {
    Point2 point;                     // 옮긴 자리 (못 옮기면 찍은 자리)
    std::optional<double> clearance;  // 그 자리에서 벽까지 [m] (지도 밖 · 빈 곳이 아니면 nullopt)
    bool moved = false;
  };

  CenterSnap() : CenterSnap(Options{}) {}
  explicit CenterSnap(Options options) : options_(options) {}
  [[nodiscard]] Result snap(const MapGrid& grid, Point2 clicked) const;

 private:
  Options options_;
};

}  // namespace srf_viz::core
