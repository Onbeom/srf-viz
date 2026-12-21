#include "features/default_tui_plugins.hpp"

#include <memory>

#include "features/apps/tui/apps_plugin.hpp"
#include "features/diagnostics/tui/diagnostics_plugin.hpp"
#include "features/log/tui/log_plugin.hpp"
#include "features/map/tui/map_plugin.hpp"
#include "features/teleop/tui/teleop_plugin.hpp"
#include "features/topics/tui/topics_plugin.hpp"
#include "srf_viz/core/models/teleop/drone_profile.hpp"
#include "srf_viz/core/models/teleop/ground_profile.hpp"

namespace srf_viz::features {

void DefaultTuiPlugins::add_to(tui::PluginRegistry& registry) {
  registry.add("map", [] { return std::make_unique<MapTuiPlugin>(); });
  registry.add("teleop", [] { return std::make_unique<TeleopTuiPlugin>(std::make_unique<core::GroundProfile>(), "d"); });
  registry.add("teleop_drone", [] { return std::make_unique<TeleopTuiPlugin>(std::make_unique<core::DroneProfile>(), "u"); }, false);
  registry.add("topics", [] { return std::make_unique<TopicsTuiPlugin>(); });
  registry.add("log", [] { return std::make_unique<LogTuiPlugin>(); });
  registry.add("diagnostics", [] { return std::make_unique<DiagnosticsTuiPlugin>(); });
  registry.add("apps", [] { return std::make_unique<AppsTuiPlugin>(); });
}

}  // namespace srf_viz::features
