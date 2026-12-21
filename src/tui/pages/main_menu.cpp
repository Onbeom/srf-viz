#include "srf_viz/tui/pages/main_menu.hpp"

namespace srf_viz::tui {

std::vector<MenuItem*> MainMenu::menu_items() const {
  std::vector<MenuItem*> out;
  for (const auto& item : overview_) {
    if (item->visible()) out.push_back(item.get());
  }
  return out;
}

void MainMenu::tick() {
  if (!model_.take_changed()) return;
  overview_.clear();
  for (const auto& entry : model_.entries()) overview_.push_back(make_item(entry));
}

}  // namespace srf_viz::tui
