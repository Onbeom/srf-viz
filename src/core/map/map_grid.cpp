#include "srf_viz/core/map/map_grid.hpp"

#include <vector>

namespace srf_viz::core {

MapGrid::MapGrid(const srf_engine::msgs::OccupancyGrid& grid) : frame_(grid.info) {
  const std::size_t n = static_cast<std::size_t>(frame_.width()) * static_cast<std::size_t>(frame_.height());
  if (n == 0 || grid.data.size() < n) return;
  std::vector<Cell> cells(n);
  for (std::size_t i = 0; i < n; ++i) {
    const int v = grid.data[i];
    cells[i] = v < 0 ? Cell::Unknown : (v >= kOccupiedAt ? Cell::Occupied : Cell::Free);
  }
  pyramid_ = Pyramid<Cell>(frame_.width(), frame_.height(), std::move(cells), Cell::Outside);
}

Cell MapGrid::at(int level, Point2 world) const {
  if (empty()) return Cell::Outside;
  const auto [ix, iy] = frame_.index(level, world);
  return pyramid_.at(level, ix, iy);
}

}  // namespace srf_viz::core
