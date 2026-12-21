#pragma once
// TUI 플러그인 등록부 = core::PluginRegistry (이름 → 만들기 · 더한 순서 · 기본으로 켤 것) 를 TUI Plugin 으로.
#include "srf_viz/core/presentation/plugin_registry.hpp"
#include "srf_viz/tui/plugin.hpp"

namespace srf_viz::tui {

using PluginRegistry = core::PluginRegistry<Plugin>;
using PluginFactory = PluginRegistry::Factory;

}  // namespace srf_viz::tui
