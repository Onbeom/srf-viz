#include "srf_viz/tui/dialog/form_dialog.hpp"

#include <algorithm>

namespace srf_viz::tui {

using namespace ftxui;

std::vector<Element> FormDialog::content(int) {
  auto rows = body_elements();
  if (!rows.empty()) rows.push_back(text(""));
  const auto& fields = model_.fields();
  std::size_t label_width = 4;
  for (const auto& f : fields) label_width = std::max(label_width, f.label.size());
  for (std::size_t i = 0; i < fields.size(); ++i) {
    const bool on = i == model_.field_index();
    Element label = text((on ? "❯ " : "  ") + fields[i].label) | size(WIDTH, GREATER_THAN, static_cast<int>(label_width) + 3);
    Element row = hbox({label, text(" "), text(model_.display_value(i)) | (on ? inverted : nothing)});
    rows.push_back(on ? row | color(Color::Cyan) : row);
    if (on && !fields[i].hint.empty()) rows.push_back(text("    " + fields[i].hint) | dim);
  }
  if (!model_.error().empty()) rows.push_back(paragraph(model_.error()) | color(Color::Red));
  return rows;
}

}  // namespace srf_viz::tui
