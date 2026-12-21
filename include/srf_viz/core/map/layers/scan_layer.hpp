#pragma once
// 레이저 스캔 점 (Layer)
#include <string>

#include "srf_engine/msgs.hpp"
#include "srf_viz/core/frames.hpp"
#include "srf_viz/core/map/layer.hpp"

#include "srf_viz/core/topic_slot.hpp"

namespace srf_viz::core {

class ScanLayer final : public Layer {
 public:
  ScanLayer(std::string id, std::string title, TopicSlot<srf_engine::msgs::LaserScan>& slot, const Frames& frames, Color color);
  void draw(MapPainter& painter) const override;

 private:
  TopicSlot<srf_engine::msgs::LaserScan>& slot_;
  const Frames& frames_;
  Color color_;
};

}  // namespace srf_viz::core
