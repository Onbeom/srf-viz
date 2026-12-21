#pragma once
// 예 / 아니오 창 그리기 (View): body · 굵은 질문. 키 규칙은 core::ConfirmDialogModel.
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "srf_viz/core/presentation/dialogs/confirm_dialog_model.hpp"
#include "srf_viz/tui/dialog/dialog.hpp"

namespace srf_viz::tui {

class ConfirmDialog final : public Dialog {
 public:
  ConfirmDialog(core::ConfirmSpec spec, std::function<void(bool)> done) : Dialog(model_), model_(std::move(spec), std::move(done)) {}

 protected:
  std::vector<ftxui::Element> content(int width) override;

 private:
  core::ConfirmDialogModel model_;
};

}  // namespace srf_viz::tui
