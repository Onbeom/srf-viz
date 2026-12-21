#pragma once
// 격자 피라미드: level k = 2^k × 2^k 칸을 하나로 합친 격자. 합칠 때 가장 센 값 (max) 이 이긴다 —
// 멀리 줄여 봐도 가는 벽 · 치명 비용이 사라지지 않는다. 레벨은 처음 쓸 때 만든다 (화면 스레드 전용).
#include <algorithm>
#include <cstdint>
#include <vector>

namespace srf_viz::core {

template <class T>
class Pyramid {
 public:
  struct Level {
    int width = 0;
    int height = 0;
    std::vector<T> cells;  // 행 우선, y = 0 이 아래 (지도와 같은 방향)
  };

  Pyramid() = default;
  Pyramid(int width, int height, std::vector<T> cells, T outside)
      : outside_(outside), levels_{Level{width, height, std::move(cells)}} {}

  [[nodiscard]] bool empty() const { return levels_.empty() || levels_[0].width == 0; }
  [[nodiscard]] const Level& level(int k) const {
    k = std::max(0, k);
    while (static_cast<int>(levels_.size()) <= k && (levels_.back().width > 1 || levels_.back().height > 1)) build_next();
    return levels_[std::min(static_cast<std::size_t>(k), levels_.size() - 1)];  // 1×1 까지 줄었으면 그 레벨
  }
  [[nodiscard]] T at(int k, int ix, int iy) const {
    const Level& l = level(k);
    if (ix < 0 || iy < 0 || ix >= l.width || iy >= l.height) return outside_;
    return l.cells[static_cast<std::size_t>(iy) * static_cast<std::size_t>(l.width) + static_cast<std::size_t>(ix)];
  }

 private:
  void build_next() const {
    const Level& src = levels_.back();
    Level next;
    next.width = (src.width + 1) / 2;
    next.height = (src.height + 1) / 2;
    next.cells.resize(static_cast<std::size_t>(next.width) * static_cast<std::size_t>(next.height));
    for (int y = 0; y < next.height; ++y) {
      for (int x = 0; x < next.width; ++x) {
        T best{};
        bool any = false;
        for (int dy = 0; dy < 2; ++dy) {
          for (int dx = 0; dx < 2; ++dx) {
            const int sx = 2 * x + dx;
            const int sy = 2 * y + dy;
            if (sx >= src.width || sy >= src.height) continue;
            const T v = src.cells[static_cast<std::size_t>(sy) * static_cast<std::size_t>(src.width) + static_cast<std::size_t>(sx)];
            best = any ? std::max(best, v) : v;
            any = true;
          }
        }
        next.cells[static_cast<std::size_t>(y) * static_cast<std::size_t>(next.width) + static_cast<std::size_t>(x)] = best;
      }
    }
    levels_.push_back(std::move(next));
  }

  T outside_{};
  mutable std::vector<Level> levels_;
};

}  // namespace srf_viz::core
