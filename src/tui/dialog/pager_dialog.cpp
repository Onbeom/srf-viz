#include "srf_viz/tui/dialog/pager_dialog.hpp"

namespace srf_viz::tui {

using namespace ftxui;

std::vector<Element> PagerDialog::content(int) {
  std::vector<Element> rows;
  for (int i = model_.first(); i < model_.last(); ++i) rows.push_back(text(model_.lines()[static_cast<std::size_t>(i)]));
  if (model_.scrollable()) rows.push_back(text(model_.position_text()) | dim);
  return rows;
}

}  // namespace srf_viz::tui
