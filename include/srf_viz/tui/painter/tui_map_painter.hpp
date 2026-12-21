#pragma once
// 터미널 MapPainter (Bridge 의 구현): 지도 칸 = 1/4 블록 (한 글자 = 2×2 칸, 빈틈 없이 이어진 벽),
// 가는 선 · 점 = 점자 (한 글자 = 2×4 점), 색 = truecolor (터미널이 못 하면 FTXUI 가 줄인다).
// 화면 단위 = 1/4 블록 칸 (가로 2 · 세로 2 per 글자) — Viewport 는 cols*2 × rows*2 로 맞춘다.
#include <ftxui/dom/elements.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "srf_viz/core/map/map_painter.hpp"

namespace srf_viz::tui {

class TuiMapPainter final : public core::MapPainter {
 public:
  TuiMapPainter(const core::Viewport& viewport, int cols, int rows);

  [[nodiscard]] const core::Viewport& viewport() const override { return viewport_; }
  void grid(const core::MapGrid& grid) override;
  void costmap(const core::CostGrid& grid) override;
  void line(core::Point2 a, core::Point2 b, core::Color color, double width) override;
  void polygon(std::span<const core::Point2> points, core::Color stroke, std::optional<core::Color> fill) override;
  void dot(core::Point2 at, core::Color color, double radius) override;
  void arrow(core::Pose2 pose, double length, core::Color color) override;
  void text(core::Point2 at, std::string_view text, core::Color color) override;
  void crosshair(core::Color color) override;

  [[nodiscard]] ftxui::Element element() const;
  // 시험용: 글자만
  [[nodiscard]] std::string glyph(int col, int row) const;

 private:
  struct Cell {
    std::string glyph = " ";
    std::optional<core::Color> fg;
    std::optional<core::Color> bg;
    std::uint8_t braille = 0;  // 점자 비트 (0 이면 점자 아님)
    bool wall = false;         // 벽이 반쪽이라도 있다 (겹침이 벽 색을 지우지 않게)
    bool skip = false;         // 앞 글자가 넓어 이 칸을 차지했다
  };

  [[nodiscard]] Cell* at(int col, int row);
  // 점자 점 하나 (점 좌표: 가로 2 · 세로 4 per 글자)
  void braille_dot(int x, int y, core::Color color);
  // 화면 단위 → 점 좌표
  [[nodiscard]] std::pair<int, int> to_dots(core::Point2 world) const;
  void dots_line(std::pair<int, int> a, std::pair<int, int> b, core::Color color);

  const core::Viewport& viewport_;
  int cols_;
  int rows_;
  std::vector<Cell> cells_;
};

}  // namespace srf_viz::tui
