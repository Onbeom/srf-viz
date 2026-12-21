#include "features/map/tui/map_page.hpp"

#include "srf_viz/core/map/map_scene.hpp"
#include "srf_viz/tui/menus/action_item.hpp"
#include "srf_viz/tui/menus/toggle_item.hpp"

namespace srf_viz::features {

MapPage::MapPage(core::MapScene& scene) : Page("지도") {
  add<tui::ActionItem>("+", "확대", [&scene] { scene.on_key(core::Key("+")); });
  add<tui::ActionItem>("-", "축소", [&scene] { scene.on_key(core::Key("-")); });
  add<tui::ActionItem>("f", "전체 보기", [&scene] { scene.fit(); });
  add<tui::ToggleItem>("", "로봇 따라가기 (r)", [&scene] { return scene.following(); }, [&scene](bool on) { scene.set_following(on); });
}

}  // namespace srf_viz::features
