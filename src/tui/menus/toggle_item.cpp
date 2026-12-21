#include "srf_viz/tui/menus/toggle_item.hpp"

#include <utility>

namespace srf_viz::tui {

ToggleItem::ToggleItem(std::string key, std::string label, std::function<bool()> get, std::function<void(bool)> set)
    : MenuItem(std::move(key)), label_(std::move(label)), get_(std::move(get)), set_(std::move(set)) {}

std::string ToggleItem::label() const { return label_ + (get_() ? " — ● 켜짐" : " — ○ 꺼짐"); }

}  // namespace srf_viz::tui
