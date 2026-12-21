#pragma once
// 한 줄 입력 창 그리기 (View): 입력 줄 · 기본값 안내 · 검증 사유. 키 규칙은 core::InputDialogModel.
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "srf_viz/core/presentation/dialogs/input_dialog_model.hpp"
#include "srf_viz/tui/dialog/dialog.hpp"

namespace srf_viz::tui {

class InputDialog final : public Dialog {
 public:
  InputDialog(core::InputSpec spec, std::function<void(std::optional<std::string>)> done) : Dialog(model_), model_(std::move(spec), std::move(done)) {}
  [[nodiscard]] const std::string& value() const { return model_.value(); }

 protected:
  std::vector<ftxui::Element> content(int width) override;

 private:
  core::InputDialogModel model_;
};

}  // namespace srf_viz::tui
