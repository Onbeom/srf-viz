#include "srf_viz/tui/bars/state/state.hpp"

#include "srf_viz/tui/style.hpp"

namespace srf_viz::tui {

ftxui::Element State::render(const RenderContext& context) {
  ftxui::Element cell = ftxui::text(text()) | tone_style(tone());
  return context.selected ? cell | ftxui::inverted : cell;
}

}  // namespace srf_viz::tui
