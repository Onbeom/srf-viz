#include "srf_viz/tui/menus/go_menu.hpp"

#include <utility>

#include "srf_viz/tui/pages/page.hpp"
#include "srf_viz/tui/window.hpp"

namespace srf_viz::tui {

GoMenu::GoMenu(std::string key, std::string label, Window& window, Factory factory, PredicateFn visible)
    : MenuItem(std::move(key)), label_(std::move(label)), window_(window), factory_(std::move(factory)), visible_(std::move(visible)) {}

void GoMenu::activate() {
  if (factory_) window_.push(factory_());
}

}  // namespace srf_viz::tui
