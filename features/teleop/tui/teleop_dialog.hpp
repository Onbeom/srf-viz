#pragma once
// 텔레옵 창 그리기 (TUI View): 보낼 곳 · 축마다 미터 · 키 상태. 키 · 보내기 · 정지 규칙은 core::TeleopDialogModel.
#include <functional>
#include <memory>
#include <vector>

#include "srf_viz/core/models/teleop/teleop_channel.hpp"
#include "srf_viz/core/models/teleop/teleop_dialog_model.hpp"
#include "srf_viz/core/models/teleop/teleop_model.hpp"
#include "srf_viz/tui/dialog/dialog.hpp"

namespace srf_viz::features {

class TeleopDialog final : public tui::Dialog {
 public:
  TeleopDialog(std::shared_ptr<core::TeleopModel> model, std::shared_ptr<core::TeleopChannel> channel,
               std::function<void()> pick_targets);

 protected:
  std::vector<ftxui::Element> content(int width) override;

 private:
  core::TeleopDialogModel model_;
};

}  // namespace srf_viz::features
