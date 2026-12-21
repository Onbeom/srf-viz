#pragma once
// 여러 칸 입력 창 그리기 (View): 칸 이름 | 값 줄들 · 고른 칸 도움 글 · 사유. 키 규칙은 core::FormDialogModel.
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "srf_viz/core/presentation/dialogs/form_dialog_model.hpp"
#include "srf_viz/tui/dialog/dialog.hpp"

namespace srf_viz::tui {

class FormDialog final : public Dialog {
 public:
  FormDialog(core::FormSpec spec, std::function<void(std::optional<core::FormValues>)> done) : Dialog(model_), model_(std::move(spec), std::move(done)) {}
  [[nodiscard]] std::size_t field_index() const { return model_.field_index(); }

 protected:
  std::vector<ftxui::Element> content(int width) override;

 private:
  core::FormDialogModel model_;
};

}  // namespace srf_viz::tui
