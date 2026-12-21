#include "srf_viz/tui/dialog/busy_dialog.hpp"

namespace srf_viz::tui {

using namespace ftxui;

std::vector<Element> BusyDialog::content(int) {
  std::vector<Element> rows = {hbox({text(model_.spinner() + " ") | color(Color::Cyan), paragraph(model_.label())}),
                               text(core::BusyDialogModel::kNote) | dim};
  if (!model_.progress().empty()) rows.push_back(paragraph(model_.progress()));
  return rows;
}

}  // namespace srf_viz::tui
