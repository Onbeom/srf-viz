#pragma once

#include <string>
#include <vector>

#include "srf_viz/qt/viz_plugin.hpp"

namespace srf_viz::qt {

// Registers only the core plugins named in ids (teleop, diagnostics, apps); an empty list registers nothing.
// Navigation / map panels (slam, navigation) come from srf-nav's viz/qt, the arm panel (manipulator) from srf-manipulation's,
// machine resources (resources) from srf-system-agent's.
void register_qt_plugins(VizPluginRegistry& registry, const std::vector<std::string>& ids);

}  // namespace srf_viz::qt
