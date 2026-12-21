#pragma once
// 경로 (Path 를 고정 좌표계로 옮겨 선으로) (Layer)
#include <string>

#include "srf_engine/msgs.hpp"
#include "srf_viz/core/frames.hpp"
#include "srf_viz/core/map/layer.hpp"

#include "srf_viz/core/topic_slot.hpp"

namespace srf_viz::core {

class PathLayer final : public Layer {
 public:
  PathLayer(std::string id, std::string title, TopicSlot<srf_engine::msgs::Path>& slot, const Frames& frames, Color color);
  void draw(MapPainter& painter) const override;

 private:
  TopicSlot<srf_engine::msgs::Path>& slot_;
  const Frames& frames_;
  Color color_;
};

}  // namespace srf_viz::core
