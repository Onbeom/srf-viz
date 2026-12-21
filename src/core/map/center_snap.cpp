#include "srf_viz/core/map/center_snap.hpp"

#include <algorithm>
#include <cmath>
#include <deque>
#include <vector>

namespace srf_viz::core {

CenterSnap::Result CenterSnap::snap(const MapGrid& grid, Point2 clicked) const {
  Result unchanged{clicked, std::nullopt, false};
  if (grid.empty()) return unchanged;
  const GridFrame& frame = grid.frame();
  const double res = frame.resolution();
  const auto [c0, r0] = frame.index(0, clicked);
  if (c0 < 0 || r0 < 0 || c0 >= frame.width() || r0 >= frame.height() || grid.cell(0, c0, r0) != Cell::Free) return unchanged;

  const int sr = std::max(1, static_cast<int>(std::lround(options_.search_m / res)));          // 옮길 수 있는 반경 [칸]
  const int mr = std::max(sr + 1, static_cast<int>(std::lround(options_.margin_m / res)));     // 거리 계산 여유 [칸]
  const int win = sr + mr;
  const int size = 2 * win + 1;
  const int ca = c0 - win, ra = r0 - win;
  const auto free_at = [&](int cc, int rr) {
    const int gc = ca + cc, gr = ra + rr;
    return gc >= 0 && gr >= 0 && gc < frame.width() && gr < frame.height() && grid.cell(0, gc, gr) == Cell::Free;
  };

  // 벽까지 거리 (2 패스 chamfer — 근사 유클리드, 칸 단위)
  constexpr double kInf = 1e9;
  const double diag = std::sqrt(2.0);
  std::vector<double> dist(static_cast<std::size_t>(size * size), kInf);
  const auto at = [&](int cc, int rr) -> double& { return dist[static_cast<std::size_t>(rr * size + cc)]; };
  for (int rr = 0; rr < size; ++rr) {
    for (int cc = 0; cc < size; ++cc) {
      if (!free_at(cc, rr)) at(cc, rr) = 0.0;
    }
  }
  for (int rr = 0; rr < size; ++rr) {
    for (int cc = 0; cc < size; ++cc) {
      double& d = at(cc, rr);
      if (d == 0.0) continue;
      if (rr > 0) {
        d = std::min(d, at(cc, rr - 1) + 1.0);
        if (cc > 0) d = std::min(d, at(cc - 1, rr - 1) + diag);
        if (cc + 1 < size) d = std::min(d, at(cc + 1, rr - 1) + diag);
      }
      if (cc > 0) d = std::min(d, at(cc - 1, rr) + 1.0);
    }
  }
  for (int rr = size - 1; rr >= 0; --rr) {
    for (int cc = size - 1; cc >= 0; --cc) {
      double& d = at(cc, rr);
      if (d == 0.0) continue;
      if (rr + 1 < size) {
        d = std::min(d, at(cc, rr + 1) + 1.0);
        if (cc > 0) d = std::min(d, at(cc - 1, rr + 1) + diag);
        if (cc + 1 < size) d = std::min(d, at(cc + 1, rr + 1) + diag);
      }
      if (cc + 1 < size) d = std::min(d, at(cc + 1, rr) + 1.0);
    }
  }

  // 찍은 칸에서 걸어서 갈 수 있는 빈 칸만 (벽 너머 · 다른 통로로 순간이동 금지)
  const int start_c = c0 - ca, start_r = r0 - ra;
  std::vector<char> seen(static_cast<std::size_t>(size * size), 0);
  std::deque<std::pair<int, int>> queue{{start_c, start_r}};
  seen[static_cast<std::size_t>(start_r * size + start_c)] = 1;
  const double click_clear = std::min(at(start_c, start_r), static_cast<double>(mr)) * res;
  double best_score = -kInf, best_clear = click_clear, best_moved = 0.0;
  Point2 best = clicked;
  bool found = false;
  constexpr int kSteps[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  while (!queue.empty()) {
    const auto [cc, rr] = queue.front();
    queue.pop_front();
    if (at(cc, rr) > 0.0) {
      const Point2 w = frame.center(ca + cc, ra + rr);
      const double moved = std::hypot(w.x - clicked.x, w.y - clicked.y);
      if (moved <= options_.search_m) {
        const double clear = std::min(at(cc, rr), static_cast<double>(mr)) * res;
        const double score = clear - options_.lambda * moved;
        if (!found || score > best_score) {
          found = true;
          best_score = score;
          best = w;
          best_clear = clear;
          best_moved = moved;
        }
      }
    }
    for (const auto& step : kSteps) {
      const int nc = cc + step[0], nr = rr + step[1];
      if (nc < 0 || nr < 0 || nc >= size || nr >= size) continue;
      if (std::abs(nc - start_c) > sr || std::abs(nr - start_r) > sr) continue;
      char& mark = seen[static_cast<std::size_t>(nr * size + nc)];
      if (mark || !free_at(nc, nr)) continue;
      mark = 1;
      queue.emplace_back(nc, nr);
    }
  }
  if (!found || best_moved < 1e-9 || best_clear - click_clear < options_.min_gain_m) return {clicked, click_clear, false};
  return {best, best_clear, true};
}

}  // namespace srf_viz::core
