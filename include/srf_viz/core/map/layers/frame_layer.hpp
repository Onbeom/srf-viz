#pragma once
// 좌표계 하나의 자세 (로봇 = base_link 빨간 점 + 화살표, map/odom 원점 M · O) (Layer)
#include <optional>
#include <string>

#include "srf_viz/core/frames.hpp"
#include "srf_viz/core/map/layer.hpp"

namespace srf_viz::core {

class FrameLayer final : public Layer {
 public:
  FrameLayer(std::string id, std::string title, const Frames& frames, std::string frame, Color color, std::string label = {},
             bool visible = true);
  void draw(MapPainter& painter) const override;
  [[nodiscard]] std::optional<Pose2> anchor() const override;

 private:
  const Frames& frames_;
  std::string frame_;
  Color color_;
  std::string label_;
};

}  // namespace srf_viz::core
