#include "srf_viz/qt/plugins/registry.hpp"

#include <memory>

#include "diagnostics_qt_plugin.hpp"  // plugins/diagnostics/qt
#include "srf_viz/qt/plugins/teleop_plugin.hpp"

namespace srf_viz::qt {

void register_qt_plugins(VizPluginRegistry& registry, const std::vector<std::string>& ids) {
  for (const auto& id : ids) {
    if (id == "teleop") {
      registry.add(id, [] { return std::make_unique<TeleopPlugin>(); });
    } else if (id == "diagnostics") {
      registry.add(id, [] { return std::make_unique<DiagnosticsPlugin>(); });
    }
  }
}

}  // namespace srf_viz::qt
