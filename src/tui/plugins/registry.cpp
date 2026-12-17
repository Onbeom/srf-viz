#include "srf_viz/tui/plugins.hpp"

namespace srf_viz::tui {

std::unique_ptr<ITuiPlugin> make_topics_plugin();
std::unique_ptr<ITuiPlugin> make_teleop_plugin();       // plugins/teleop/tui
std::unique_ptr<ITuiPlugin> make_log_plugin();
std::unique_ptr<ITuiPlugin> make_diagnostics_plugin();  // plugins/diagnostics/tui
std::unique_ptr<ITuiPlugin> make_apps_plugin();         // plugins/apps/tui

void register_tui_plugins(TuiPluginRegistry& registry) {
  registry.add("topics", make_topics_plugin);
  registry.add("teleop", make_teleop_plugin);
  registry.add("log", make_log_plugin);
  registry.add("diagnostics", make_diagnostics_plugin);
  registry.add("apps", make_apps_plugin);
}

}  // namespace srf_viz::tui
