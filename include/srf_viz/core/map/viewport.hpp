#pragma once
// 지도의 어느 부분을 얼마나 크게 보여 줄지: 중심 (월드) · scale (화면 한 단위 = scale 미터) · 화면 크기 (단위).
// 화면 한가운데 = 중심 = 십자선. y 는 화면 아래로, 월드는 위로 커진다.
#include <algorithm>
#include <cmath>

#include "srf_viz/core/map/geometry.hpp"

namespace srf_viz::core {

class Viewport {
 public:
  static constexpr double kMinScale = 0.002;  // 단위당 2 mm
  static constexpr double kMaxScale = 50.0;   // 단위당 50 m

  void resize(double width, double height) {
    width_ = std::max(1.0, width);
    height_ = std::max(1.0, height);
  }
  [[nodiscard]] double width() const { return width_; }
  [[nodiscard]] double height() const { return height_; }

  [[nodiscard]] double scale() const { return scale_; }
  void set_scale(double scale) { scale_ = std::clamp(scale, kMinScale, kMaxScale); }

  [[nodiscard]] Point2 center() const { return center_; }
  void center_on(Point2 world) { center_ = world; }

  [[nodiscard]] Point2 to_screen(Point2 world) const {
    return {(world.x - center_.x) / scale_ + width_ / 2.0, height_ / 2.0 - (world.y - center_.y) / scale_};
  }
  [[nodiscard]] Point2 to_world(Point2 screen) const {
    return {center_.x + (screen.x - width_ / 2.0) * scale_, center_.y + (height_ / 2.0 - screen.y) * scale_};
  }

  // 화면 단위로 중심을 민다 (dy > 0 = 위쪽 지도를 보러)
  void pan(double dx, double dy) { center_ = {center_.x + dx * scale_, center_.y + dy * scale_}; }

  // factor > 1 = 확대. anchor (화면 좌표) 의 월드 점이 그 자리에 남는다 (마우스 휠). 없으면 중심 기준
  void zoom(double factor, const Point2* anchor = nullptr) {
    if (factor <= 0.0) return;
    const Point2 before = anchor != nullptr ? to_world(*anchor) : center_;
    set_scale(scale_ / factor);
    if (anchor != nullptr) {
      const Point2 after = to_world(*anchor);
      center_ = {center_.x + before.x - after.x, center_.y + before.y - after.y};
    }
  }

  // b 전체가 화면에 들어오는 가장 큰 확대, 중심 = b 가운데
  void fit(const Bounds& b, double margin = 1.05) {
    if (b.width() <= 0.0 || b.height() <= 0.0) return;
    set_scale(std::max(b.width() / width_, b.height() / height_) * margin);
    center_ = b.center();
  }
  [[nodiscard]] bool shows_all(const Bounds& b) const { return b.width() / scale_ <= width_ && b.height() / scale_ <= height_; }

  [[nodiscard]] Bounds visible() const {
    const Point2 a = to_world({0.0, height_});
    const Point2 c = to_world({width_, 0.0});
    return {a.x, a.y, c.x, c.y};
  }

  // 이 확대에서 쓸 피라미드 레벨: 화면 한 단위에 지도 칸 2^k 개가 들어가게
  [[nodiscard]] int level(double resolution) const {
    if (resolution <= 0.0) return 0;
    return std::max(0, static_cast<int>(std::floor(std::log2(scale_ / resolution) + 1e-9)));
  }

 private:
  Point2 center_{};
  double scale_ = 0.05;
  double width_ = 80.0;
  double height_ = 40.0;
};

}  // namespace srf_viz::core
