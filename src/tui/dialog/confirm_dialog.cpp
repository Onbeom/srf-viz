#include "srf_viz/tui/dialog/confirm_dialog.hpp"

namespace srf_viz::tui {

using namespace ftxui;

std::vector<Element> ConfirmDialog::content(int) {
  auto rows = body_elements();
  if (!rows.empty()) rows.push_back(text(""));
  rows.push_back(paragraph(model_.question()) | bold);
  return rows;
}

}  // namespace srf_viz::tui
