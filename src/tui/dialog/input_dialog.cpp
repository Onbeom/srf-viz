#include "srf_viz/tui/dialog/input_dialog.hpp"

namespace srf_viz::tui {

using namespace ftxui;

std::vector<Element> InputDialog::content(int) {
  auto rows = body_elements();
  if (!rows.empty()) rows.push_back(text(""));
  Element field = hbox({text(model_.prompt() + "> "), text(model_.shown_value()), text("▏") | blink});
  if (const std::string hint = model_.default_hint(); !hint.empty()) field = hbox({field, text("  " + hint) | dim});
  rows.push_back(field);
  if (!model_.error().empty()) rows.push_back(paragraph(model_.error()) | color(Color::Red));
  return rows;
}

}  // namespace srf_viz::tui
