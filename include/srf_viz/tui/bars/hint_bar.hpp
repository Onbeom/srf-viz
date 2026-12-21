#pragma once
// 하단 한 줄: 포커스된 부품의 키 안내. 알림 (toast) 이 있으면 잠깐 그것을 보인다.
#include <chrono>
#include <string>

#include "srf_viz/core/tone.hpp"
#include "srf_viz/tui/bars/bar.hpp"

namespace srf_viz::tui {

class HintBar final : public Bar {
 public:
  using Clock = std::chrono::steady_clock;
  static constexpr std::chrono::seconds kToastFor{4};

  void set_hints(std::string hints) { hints_ = std::move(hints); }
  void toast(std::string text, core::Tone tone, Clock::time_point now = Clock::now());
  [[nodiscard]] const std::string& toast_text() const { return toast_; }

  [[nodiscard]] ftxui::Element render(const RenderContext& context) override;
  [[nodiscard]] int preferred_size(int) const override { return 1; }

 private:
  std::string hints_;
  std::string toast_;
  core::Tone toast_tone_ = core::Tone::Info;
  Clock::time_point toast_until_{};
};

}  // namespace srf_viz::tui
