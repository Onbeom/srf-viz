#pragma once
// 여러 개 고르는 창 그리기 (View): [x] 줄들 · 고른 줄 반전. 키 규칙은 core::MultiSelectDialogModel.
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "srf_viz/core/presentation/dialogs/multi_select_dialog_model.hpp"
#include "srf_viz/tui/dialog/dialog.hpp"

namespace srf_viz::tui {

class MultiSelectDialog final : public Dialog {
 public:
  MultiSelectDialog(std::string title, std::vector<std::string> options, std::vector<bool> checked,
                    std::function<void(std::optional<std::vector<std::size_t>>)> done) : Dialog(model_), model_(std::move(title), std::move(options), std::move(checked), std::move(done)) {}

 protected:
  std::vector<ftxui::Element> content(int width) override;

 private:
  core::MultiSelectDialogModel model_;
};

}  // namespace srf_viz::tui
