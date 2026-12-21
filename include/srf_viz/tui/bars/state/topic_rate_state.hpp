#pragma once
// 토픽 빈도 칸: 받은 적 없으면 ✗ · kStaleSec 넘게 끊기면 "Ns 끊김" (오류) · low Hz 보다 낮으면 주의
#include <string>
#include <utility>

#include "srf_viz/tui/bars/state/state.hpp"

namespace srf_viz::core {
class SlotBase;
}

namespace srf_viz::tui {

class TopicRateState final : public State {
 public:
  static constexpr double kStaleSec = 3.0;
  TopicRateState(const core::SlotBase& slot, std::string label, double low_hz) : slot_(slot), label_(std::move(label)), low_(low_hz) {}
  [[nodiscard]] std::string text() const override;
  [[nodiscard]] core::Tone tone() const override;

 private:
  const core::SlotBase& slot_;
  std::string label_;
  double low_;
};

}  // namespace srf_viz::tui
