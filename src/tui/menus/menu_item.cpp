#include "srf_viz/tui/menus/menu_item.hpp"

namespace srf_viz::tui {

using namespace ftxui;

Element MenuItem::render(const RenderContext& context) {
  const std::string row = std::string(context.selected ? "❯ " : "  ") + (key().empty() ? "   " : key() + ") ") + label() +
                          (opens_page() ? " ›" : "");
  Element e = text(row);
  if (!enabled()) e = e | dim;
  if (context.selected && context.focused) return e | inverted | color(Color::Cyan) | bold;
  return context.selected ? e | bold : e;
}

}  // namespace srf_viz::tui
