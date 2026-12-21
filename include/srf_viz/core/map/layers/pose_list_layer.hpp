#pragma once
// 모델이 주는 자세 목록 (경유점 · 마커 · 목표). numbered 면 1, 2, … 를 붙이고 선으로 잇는다 (Layer)
#include <functional>

#include <string>
#include <vector>

#include "srf_viz/core/map/layer.hpp"

namespace srf_viz::core {

class PoseListLayer final : public Layer {
 public:
  struct Item {
    Pose2 pose;
    std::string label;
    bool show_heading = true;
  };
  using Source = std::function<std::vector<Item>()>;
  PoseListLayer(std::string id, std::string title, Source source, Color color, bool connect = false);
  void draw(MapPainter& painter) const override;

 private:
  Source source_;
  Color color_;
  bool connect_;
};

}  // namespace srf_viz::core
