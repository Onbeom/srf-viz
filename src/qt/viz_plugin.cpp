#include "srf_viz/qt/viz_plugin.hpp"

namespace srf_viz::qt {

void VizPluginRegistry::add(const std::string& id, VizPluginFactory factory) { factories_[id] = std::move(factory); }

std::unique_ptr<IVizPlugin> VizPluginRegistry::create(const std::string& id) const {
  const auto found = factories_.find(id);
  if (found == factories_.end()) {
    return nullptr;
  }
  return found->second();
}

std::vector<std::string> VizPluginRegistry::ids() const {
  std::vector<std::string> result;
  result.reserve(factories_.size());
  for (const auto& [id, factory] : factories_) {
    (void)factory;
    result.push_back(id);
  }
  return result;
}

}  // namespace srf_viz::qt
