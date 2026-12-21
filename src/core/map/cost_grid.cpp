#include "srf_viz/core/map/cost_grid.hpp"

#include <algorithm>
#include <vector>

namespace srf_viz::core {

CostGrid::CostGrid(const srf_engine::msgs::OccupancyGrid& grid) : frame_(grid.info) {
  const std::size_t n = static_cast<std::size_t>(frame_.width()) * static_cast<std::size_t>(frame_.height());
  if (n == 0 || grid.data.size() < n) return;
  std::vector<std::uint8_t> cells(n);
  for (std::size_t i = 0; i < n; ++i) cells[i] = static_cast<std::uint8_t>(std::clamp<int>(grid.data[i], 0, 100));
  pyramid_ = Pyramid<std::uint8_t>(frame_.width(), frame_.height(), std::move(cells), 0);
}

std::uint8_t CostGrid::at(int level, Point2 world) const {
  if (empty()) return 0;
  const auto [ix, iy] = frame_.index(level, world);
  return pyramid_.at(level, ix, iy);
}

std::optional<Color> cost_color(std::uint8_t cost) {
  if (cost == 0) return std::nullopt;
  if (cost >= CostGrid::kLethal) return palette::kLethal;
  // 팽창: 비용이 클수록 진하게
  const double t = cost / 98.0;
  const Color base = palette::kInflated;
  return Color{base.r, base.g, base.b, static_cast<std::uint8_t>(60 + 140 * t)};
}

}  // namespace srf_viz::core
