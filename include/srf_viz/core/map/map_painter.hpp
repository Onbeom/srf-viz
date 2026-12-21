#pragma once
// Bridge: 겹침 (Layer) 은 무엇을 그릴지만 알고, 어떻게 그릴지는 화면의 MapPainter 가 안다.
//   TUI = 1/4 블록 (지도 칸) + 점자 (가는 선) · Qt = QPainter · Web = Canvas2D (JS 에 같은 이름)
// 좌표는 모두 월드 (미터). 크기 인자 (width · radius · length) 는 화면 단위.
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "srf_viz/core/map/geometry.hpp"
#include "srf_viz/core/map/cost_grid.hpp"
#include "srf_viz/core/map/map_grid.hpp"
#include "srf_viz/core/map/viewport.hpp"

namespace srf_viz::core {

class MapPainter {
 public:
  virtual ~MapPainter() = default;

  [[nodiscard]] virtual const Viewport& viewport() const = 0;

  // 지도 칸. 화면이 viewport.level() 로 피라미드 레벨을 고르고 칸 모양을 정한다
  virtual void grid(const MapGrid& grid) = 0;
  // costmap 겹침 (비용 0 칸은 칠하지 않는다)
  virtual void costmap(const CostGrid& grid) = 0;

  virtual void line(Point2 a, Point2 b, Color color, double width = 1.0) = 0;
  virtual void polyline(std::span<const Point2> points, Color color, double width = 1.0) {
    for (std::size_t i = 1; i < points.size(); ++i) line(points[i - 1], points[i], color, width);
  }
  virtual void polygon(std::span<const Point2> points, Color stroke, std::optional<Color> fill) = 0;
  virtual void dot(Point2 at, Color color, double radius = 1.0) = 0;
  // pose 에서 yaw 방향으로 length (화면 단위) 의 화살표
  virtual void arrow(Pose2 pose, double length, Color color) = 0;
  virtual void text(Point2 at, std::string_view text, Color color) = 0;
  // 화면 한가운데 십자선 (찍을 자리)
  virtual void crosshair(Color color) = 0;
};

}  // namespace srf_viz::core
