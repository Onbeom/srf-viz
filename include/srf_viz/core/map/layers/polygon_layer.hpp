#pragma once
// 모델이 주는 다각형 목록 (영역) (Layer)
#include <functional>

#include <string>
#include <vector>

#include "srf_viz/core/map/layer.hpp"

namespace srf_viz::core {

class PolygonLayer final : public Layer {
 public:
  struct Item {
    std::vector<Point2> points;
    std::string label;
    Color color;
  };
  using Source = std::function<std::vector<Item>()>;
  PolygonLayer(std::string id, std::string title, Source source);
  void draw(MapPainter& painter) const override;

 private:
  Source source_;
};

}  // namespace srf_viz::core
