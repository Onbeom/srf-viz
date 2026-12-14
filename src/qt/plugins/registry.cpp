#include "srf_viz/qt/plugins/registry.hpp"

#include <memory>

#include "srf_viz/qt/plugins/resources_plugin.hpp"
#include "srf_viz/qt/plugins/teleop_plugin.hpp"

namespace srf_viz::qt {

void register_core_plugins(VizPluginRegistry& registry, const std::vector<std::string>& ids) {
  for (const auto& id : ids) {
    if (id == "teleop") {
      registry.add(id, [] { return std::make_unique<TeleopPlugin>(); });
    } else if (id == "resources") {
      registry.add(id, [] { return std::make_unique<ResourcesPlugin>(); });
    }
  }
}

}  // namespace srf_viz::qt
