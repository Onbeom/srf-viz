#include "features/teleop/tui/teleop_plugin.hpp"

#include <utility>

#include "features/teleop/tui/teleop_dialog.hpp"
#include "srf_viz/tui/app.hpp"
#include "srf_viz/tui/menus/action_item.hpp"

namespace srf_viz::features {

TeleopTuiPlugin::TeleopTuiPlugin(std::unique_ptr<core::TeleopProfile> profile, std::string menu_key)
    : menu_key_(std::move(menu_key)), model_(std::make_shared<core::TeleopModel>(std::move(profile))) {}

TeleopTuiPlugin::~TeleopTuiPlugin() = default;

tui::PluginInfo TeleopTuiPlugin::info() const { return {model_->profile().id(), model_->profile().title()}; }

void TeleopTuiPlugin::install(tui::App& app) {
  channel_ = std::make_shared<core::TeleopChannel>(app.bus(), app.robots());
  app.window().main_menu().add<tui::ActionItem>(menu_key_, model_->profile().title() + " (키보드)", [this, &app] {
    app.window().open(std::make_unique<TeleopDialog>(model_, channel_, [&app] { app.open_targets(); }));
  });
}

}  // namespace srf_viz::features
