#include "srf_viz/tui/bars/hint_bar.hpp"

#include "srf_viz/tui/style.hpp"

namespace srf_viz::tui {

using namespace ftxui;

void HintBar::toast(std::string text, core::Tone tone, Clock::time_point now) {
  toast_ = std::move(text);
  toast_tone_ = tone;
  toast_until_ = now + kToastFor;
}

Element HintBar::render(const RenderContext&) {
  if (!toast_.empty() && Clock::now() < toast_until_) return text(" " + toast_) | tone_style(toast_tone_) | bold;
  return text(" " + hints_) | dim;
}

}  // namespace srf_viz::tui
