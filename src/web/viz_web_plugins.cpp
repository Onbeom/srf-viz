#include "srf_viz/web/viz_web_plugins.hpp"

#include "srf_engine/util/json.hpp"

namespace srf_viz::web {

std::string manifest_json(const std::vector<std::unique_ptr<IVizWebPlugin>>& plugins) {
  srf_engine::Json list = srf_engine::Json::array();
  for (const auto& plugin : plugins) {
    const VizWebPluginInfo info = plugin->info();
    srf_engine::Json entry = srf_engine::Json::object();
    entry["name"] = info.name;
    entry["title"] = info.title;
    entry["module"] = info.module;
    list.push(std::move(entry));
  }
  return list.dump();
}

void register_core_web_plugins(VizWebPluginRegistry& registry,
                               const std::vector<std::string>& ids) {
  for (const auto& id : ids) {
    if (id == "teleop") {
      registry.add(id, "Teleop", "/plugins/teleop.js");
    } else if (id == "diagnostics") {
      registry.add(id, "Diagnostics", "/plugins/diagnostics.js");
    } else if (id == "markers") {
      registry.add(id, "지도 마커 · 구역", "/plugins/markers.js");
    } else if (id == "scheduler") {
      registry.add(id, "스케줄", "/plugins/scheduler.js");
    } else if (id == "resources") {
      registry.add(id, "Resources", "/plugins/resources.js");
    }
  }
}

}  // namespace srf_viz::web
