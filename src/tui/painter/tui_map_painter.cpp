#include "srf_viz/tui/painter/tui_map_painter.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>

#include <ftxui/screen/string.hpp>

#include "srf_viz/tui/style.hpp"

namespace srf_viz::tui {

namespace {

// 1/4 블록: 비트 왼위 1 · 오른위 2 · 왼아래 4 · 오른아래 8
constexpr std::array<const char*, 16> kQuad = {" ", "▘", "▝", "▀", "▖", "▌", "▞", "▛", "▗", "▚", "▐", "▜", "▄", "▙", "▟", "█"};

std::optional<core::Color> cell_color(core::Cell c) {
  switch (c) {
    case core::Cell::Unknown: return core::palette::kUnknown;
    case core::Cell::Free: return core::palette::kFree;
    case core::Cell::Occupied: return core::palette::kOccupied;
    case core::Cell::Outside: return std::nullopt;  // 터미널 바탕 그대로
  }
  return std::nullopt;
}

// 점자 점 비트 (가로 dx 0..1, 세로 dy 0..3)
std::uint8_t braille_bit(int dx, int dy) {
  static constexpr std::uint8_t bits[4][2] = {{0x01, 0x08}, {0x02, 0x10}, {0x04, 0x20}, {0x40, 0x80}};
  return bits[dy][dx];
}

std::string braille_glyph(std::uint8_t bits) {
  const char32_t cp = 0x2800 + bits;
  std::string out;
  out += static_cast<char>(0xE0 | ((cp >> 12) & 0x0F));
  out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
  out += static_cast<char>(0x80 | (cp & 0x3F));
  return out;
}

core::Color blend(core::Color under, core::Color over) {
  const double a = over.a / 255.0;
  const auto mix = [a](std::uint8_t u, std::uint8_t o) { return static_cast<std::uint8_t>(std::lround(u * (1 - a) + o * a)); };
  return {mix(under.r, over.r), mix(under.g, over.g), mix(under.b, over.b), 255};
}

bool inside(std::span<const core::Point2> poly, core::Point2 p) {
  bool in = false;
  for (std::size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
    if (((poly[i].y > p.y) != (poly[j].y > p.y)) &&
        (p.x < (poly[j].x - poly[i].x) * (p.y - poly[i].y) / (poly[j].y - poly[i].y) + poly[i].x)) {
      in = !in;
    }
  }
  return in;
}

}  // namespace

TuiMapPainter::TuiMapPainter(const core::Viewport& viewport, int cols, int rows)
    : viewport_(viewport), cols_(std::max(1, cols)), rows_(std::max(1, rows)), cells_(static_cast<std::size_t>(cols_ * rows_)) {}

TuiMapPainter::Cell* TuiMapPainter::at(int col, int row) {
  if (col < 0 || row < 0 || col >= cols_ || row >= rows_) return nullptr;
  return &cells_[static_cast<std::size_t>(row * cols_ + col)];
}

std::string TuiMapPainter::glyph(int col, int row) const {
  if (col < 0 || row < 0 || col >= cols_ || row >= rows_) return {};
  return cells_[static_cast<std::size_t>(row * cols_ + col)].glyph;
}

void TuiMapPainter::grid(const core::MapGrid& grid) {
  const int level = viewport_.level(grid.frame().resolution());
  for (int row = 0; row < rows_; ++row) {
    for (int col = 0; col < cols_; ++col) {
      // 글자 한 칸 = 화면 단위 2×2. 칸마다 가운데 점의 칸 종류
      std::array<core::Cell, 4> quad{};
      for (int q = 0; q < 4; ++q) {
        const int dx = q % 2;
        const int dy = q / 2;
        quad[static_cast<std::size_t>(q)] = grid.at(level, viewport_.to_world({col * 2.0 + dx + 0.5, row * 2.0 + dy + 0.5}));
      }
      Cell& cell = *at(col, row);
      std::map<core::Cell, int> count;
      for (auto c : quad) ++count[c];
      cell.wall = count.count(core::Cell::Occupied) != 0;
      if (count.size() == 1) {
        cell.glyph = " ";
        cell.fg.reset();
        cell.bg = cell_color(quad[0]);
        continue;
      }
      // 앞색 = 벽 > 모름 > 빈 곳 중 있는 가장 센 것, 배경 = 나머지 중 많은 것
      core::Cell front = core::Cell::Free;
      for (auto c : {core::Cell::Occupied, core::Cell::Unknown, core::Cell::Free}) {
        if (count.count(c) != 0) {
          front = c;
          break;
        }
      }
      core::Cell back = core::Cell::Outside;
      int most = -1;
      for (const auto& [c, n] : count) {
        if (c != front && n > most) {
          back = c;
          most = n;
        }
      }
      int bits = 0;
      for (int q = 0; q < 4; ++q) {
        if (quad[static_cast<std::size_t>(q)] == front) bits |= 1 << q;
      }
      cell.glyph = kQuad[static_cast<std::size_t>(bits)];
      cell.fg = cell_color(front);
      cell.bg = cell_color(back);
    }
  }
}

void TuiMapPainter::costmap(const core::CostGrid& grid) {
  const int level = viewport_.level(grid.frame().resolution());
  for (int row = 0; row < rows_; ++row) {
    for (int col = 0; col < cols_; ++col) {
      Cell& cell = *at(col, row);
      if (cell.wall) continue;  // 벽은 그대로 보이게
      const auto color = core::cost_color(grid.at(level, viewport_.to_world({col * 2.0 + 1.0, row * 2.0 + 1.0})));
      if (!color) continue;
      cell.bg = blend(cell.bg.value_or(core::palette::kFree), *color);
      if (cell.fg) cell.fg = blend(*cell.fg, *color);
    }
  }
}

std::pair<int, int> TuiMapPainter::to_dots(core::Point2 world) const {
  const core::Point2 s = viewport_.to_screen(world);  // 화면 단위 (글자당 2×2) → 점 (글자당 2×4)
  return {static_cast<int>(std::floor(s.x)), static_cast<int>(std::floor(s.y * 2.0))};
}

void TuiMapPainter::braille_dot(int x, int y, core::Color color) {
  Cell* cell = at(x >= 0 ? x / 2 : -1, y >= 0 ? y / 4 : -1);
  if (cell == nullptr || cell->skip) return;
  if (cell->braille == 0) {
    // 블록 글자를 점자로 바꾼다: 배경은 한 색뿐이라, 벽이 반쪽이라도 있으면 벽 색 (겹침이 벽을 지우지 않게)
    cell->bg = cell->wall ? std::optional<core::Color>(core::palette::kOccupied) : (cell->bg ? cell->bg : cell->fg);
  }
  cell->braille |= braille_bit(x % 2, y % 4);
  cell->glyph = braille_glyph(cell->braille);
  cell->fg = color;
}

void TuiMapPainter::dots_line(std::pair<int, int> a, std::pair<int, int> b, core::Color color) {
  auto [x0, y0] = a;
  const auto [x1, y1] = b;
  const int dx = std::abs(x1 - x0);
  const int dy = -std::abs(y1 - y0);
  const int sx = x0 < x1 ? 1 : -1;
  const int sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  // 화면 밖으로 아주 긴 선은 자른다 (점 수 제한)
  for (int steps = 0; steps < 20000; ++steps) {
    braille_dot(x0, y0, color);
    if (x0 == x1 && y0 == y1) return;
    const int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void TuiMapPainter::line(core::Point2 a, core::Point2 b, core::Color color, double) { dots_line(to_dots(a), to_dots(b), color); }

void TuiMapPainter::polygon(std::span<const core::Point2> points, core::Color stroke, std::optional<core::Color> fill) {
  if (points.size() < 2) return;
  if (fill && points.size() >= 3) {
    for (int row = 0; row < rows_; ++row) {
      for (int col = 0; col < cols_; ++col) {
        if (!inside(points, viewport_.to_world({col * 2.0 + 1.0, row * 2.0 + 1.0}))) continue;
        Cell& cell = *at(col, row);
        if (!cell.wall) cell.bg = blend(cell.bg.value_or(core::palette::kFree), *fill);
      }
    }
  }
  for (std::size_t i = 0; i < points.size(); ++i) line(points[i], points[(i + 1) % points.size()], stroke, 1.0);
}

void TuiMapPainter::dot(core::Point2 at_world, core::Color color, double radius) {
  if (radius < 1.5) {
    const auto [x, y] = to_dots(at_world);
    braille_dot(x, y, color);
    return;
  }
  const core::Point2 s = viewport_.to_screen(at_world);
  Cell* cell = at(static_cast<int>(std::floor(s.x / 2.0)), static_cast<int>(std::floor(s.y / 2.0)));
  if (cell == nullptr || cell->skip) return;
  cell->glyph = "●";
  cell->braille = 0;
  cell->fg = color;
}

void TuiMapPainter::arrow(core::Pose2 pose, double length, core::Color color) {
  // 점 좌표는 정사각형 (가로 1 점 = 화면 단위 1, 세로 1 점 = 화면 단위 0.5 → 월드 거리 같게 세로를 두 배)
  const auto [cx, cy] = to_dots(pose.point());
  const auto ray = [&](double x0, double y0, double angle, double from, double to) {
    for (double t = from; t <= to; t += 0.5) {
      braille_dot(static_cast<int>(std::lround(x0 + t * std::cos(angle))), static_cast<int>(std::lround(y0 - t * std::sin(angle))), color);
    }
  };
  const double gap = 2.0;
  ray(cx, cy, pose.yaw, gap, length);
  const double tip_x = cx + length * std::cos(pose.yaw);
  const double tip_y = cy - length * std::sin(pose.yaw);
  const double head = std::max(2.0, length * 0.3);
  for (int side : {-1, 1}) ray(tip_x, tip_y, pose.yaw + M_PI + side * 28.0 * M_PI / 180.0, 0.0, head);
}

void TuiMapPainter::text(core::Point2 at_world, std::string_view label, core::Color color) {
  const core::Point2 s = viewport_.to_screen(at_world);
  int col = static_cast<int>(std::floor(s.x / 2.0)) + 1;
  const int row = static_cast<int>(std::floor(s.y / 2.0));
  for (const auto& g : ftxui::Utf8ToGlyphs(std::string(label))) {
    const int width = std::max(1, ftxui::string_width(g));
    Cell* cell = at(col, row);
    if (cell == nullptr) return;
    cell->glyph = g;
    cell->braille = 0;
    cell->fg = color;
    cell->skip = false;
    for (int extra = 1; extra < width; ++extra) {
      if (Cell* next = at(col + extra, row)) next->skip = true;  // 넓은 글자 (한글) 가 두 칸
    }
    col += width;
  }
}

void TuiMapPainter::crosshair(core::Color color) {
  Cell* cell = at(cols_ / 2, rows_ / 2);
  if (cell == nullptr) return;
  cell->glyph = "┼";
  cell->braille = 0;
  cell->fg = color;
}

ftxui::Element TuiMapPainter::element() const {
  using namespace ftxui;
  Elements rows;
  rows.reserve(static_cast<std::size_t>(rows_));
  for (int row = 0; row < rows_; ++row) {
    Elements runs;
    std::string run;
    std::optional<core::Color> run_fg, run_bg;
    const auto flush = [&] {
      if (run.empty()) return;
      Element e = ftxui::text(run);
      if (run_fg) e = e | ftxui::color(to_color(*run_fg));
      if (run_bg) e = e | bgcolor(to_color(*run_bg));
      runs.push_back(e);
      run.clear();
    };
    for (int col = 0; col < cols_; ++col) {
      const Cell& c = cells_[static_cast<std::size_t>(row * cols_ + col)];
      if (c.skip) continue;
      if (c.fg != run_fg || c.bg != run_bg) {  // 같은 색이 이어지는 동안 한 글로 (요소 수를 줄인다)
        flush();
        run_fg = c.fg;
        run_bg = c.bg;
      }
      run += c.glyph;
    }
    flush();
    rows.push_back(hbox(std::move(runs)));
  }
  return vbox(std::move(rows));
}

}  // namespace srf_viz::tui
