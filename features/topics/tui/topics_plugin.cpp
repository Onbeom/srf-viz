#include "features/topics/tui/topics_plugin.hpp"

#include <memory>

#include "features/topics/tui/topics_page.hpp"
#include "features/topics/tui/topics_section.hpp"
#include "srf_viz/tui/app.hpp"
#include "srf_viz/tui/menus/go_menu.hpp"

namespace srf_viz::features {

void TopicsTuiPlugin::install(tui::App& app) {
  app.navigator().route("topics", [&app](const core::Params& p) {
    return std::make_unique<TopicsPage>(app.store(), app.robots(), p.get<std::string>("name"));
  });
  app.window().main_menu().add<tui::GoMenu>(menu_key_, "토픽 (목록 · 내용)", app.window(), [&app] { return app.navigator().make("topics"); });
  app.window().left().add<TopicsSection>(1, app.store(), app.window());
}

}  // namespace srf_viz::features
