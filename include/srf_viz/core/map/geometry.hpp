#pragma once
// 지도 계산에 쓰는 작은 값 타입 (세 화면 공통). 단위: 월드 = 미터 · 라디안, 화면 = 화면 단위 (TUI 1/4 블록 칸 · Qt/Web 픽셀).
#include <cmath>
#include <cstdint>
#include <optional>

namespace srf_viz::core {

struct Point2 {
  double x = 0.0;
  double y = 0.0;
  friend bool operator==(const Point2&, const Point2&) = default;
};

struct Pose2 {
  double x = 0.0;
  double y = 0.0;
  double yaw = 0.0;  // 라디안, x 축에서 반시계
  [[nodiscard]] Point2 point() const { return {x, y}; }
};

struct Bounds {
  double min_x = 0.0, min_y = 0.0, max_x = 0.0, max_y = 0.0;
  [[nodiscard]] double width() const { return max_x - min_x; }
  [[nodiscard]] double height() const { return max_y - min_y; }
  [[nodiscard]] Point2 center() const { return {(min_x + max_x) / 2.0, (min_y + max_y) / 2.0}; }
  [[nodiscard]] bool contains(Point2 p) const { return p.x >= min_x && p.x <= max_x && p.y >= min_y && p.y <= max_y; }
};

struct Color {
  std::uint8_t r = 0, g = 0, b = 0, a = 255;
  friend bool operator==(const Color&, const Color&) = default;
};

// 화면 셋이 같은 색을 쓰도록 이름 붙인 색 (사용자 CLI 의 지도 색과 같다)
namespace palette {
inline constexpr Color kUnknown{70, 70, 78};
inline constexpr Color kFree{205, 205, 210};
inline constexpr Color kOccupied{18, 18, 24};
inline constexpr Color kRobot{235, 60, 60};
inline constexpr Color kGoal{60, 200, 90};
inline constexpr Color kStart{70, 150, 255};
inline constexpr Color kCursor{255, 80, 220};
inline constexpr Color kPlan{20, 90, 255};
inline constexpr Color kLocalPlan{170, 0, 255};
inline constexpr Color kWaypoint{255, 110, 0};
inline constexpr Color kMapFrame{90, 220, 255};
inline constexpr Color kOdomFrame{255, 150, 40};
inline constexpr Color kScan{255, 60, 60};
inline constexpr Color kMarker{240, 190, 40};
inline constexpr Color kInflated{125, 85, 25};
inline constexpr Color kLethal{175, 35, 35};
}  // namespace palette

[[nodiscard]] inline double normalize_angle(double a) { return std::atan2(std::sin(a), std::cos(a)); }

}  // namespace srf_viz::core
