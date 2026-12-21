#include "srf_viz/tui/menus/menu.hpp"

#include <utility>

namespace srf_viz::tui {

Menu::Menu(std::string title, Place place) : Page(std::move(title)), place_(place), text_([this] { return center_lines(); }) {}

}  // namespace srf_viz::tui
