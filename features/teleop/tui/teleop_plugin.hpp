#pragma once
// 기본 기능: 키보드 주행. 방식 (바퀴 · 드론) 을 받아 메인 메뉴에 항목 하나 → TeleopDialog.
//   app.install(std::make_unique<TeleopTuiPlugin>(std::make_unique<core::GroundProfile>(), "d"));
//   app.install(std::make_unique<TeleopTuiPlugin>(std::make_unique<core::DroneProfile>(), "u"));
#include <memory>
#include <string>

#include "srf_viz/core/models/teleop/teleop_channel.hpp"
#include "srf_viz/core/models/teleop/teleop_model.hpp"
#include "srf_viz/tui/plugin.hpp"

namespace srf_viz::features {

class TeleopTuiPlugin final : public tui::Plugin {
 public:
  TeleopTuiPlugin(std::unique_ptr<core::TeleopProfile> profile, std::string menu_key);
  ~TeleopTuiPlugin() override;
  [[nodiscard]] tui::PluginInfo info() const override;
  void install(tui::App& app) override;

 private:
  std::string menu_key_;
  // 창이 같이 쥔다 — 플러그인이 먼저 사라져도 창이 안전하게 닫힌다
  std::shared_ptr<core::TeleopModel> model_;
  std::shared_ptr<core::TeleopChannel> channel_;
};

}  // namespace srf_viz::features
