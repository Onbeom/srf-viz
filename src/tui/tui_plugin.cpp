#include "srf_viz/tui/tui_plugin.hpp"

namespace srf_viz::tui {

void TuiPluginRegistry::add(const std::string& id, TuiPluginFactory factory) {
  if (factories_.emplace(id, std::move(factory)).second) {
    order_.push_back(id);
  }
}

std::unique_ptr<ITuiPlugin> TuiPluginRegistry::create(const std::string& id) const {
  const auto found = factories_.find(id);
  return found == factories_.end() ? nullptr : found->second();
}

}  // namespace srf_viz::tui
