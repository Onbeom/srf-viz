#pragma once
// 목록에서 하나 고르는 창 그리기 (View): 고른 줄 반전. 키 규칙은 core::SelectDialogModel.
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "srf_viz/core/presentation/dialogs/select_dialog_model.hpp"
#include "srf_viz/tui/dialog/dialog.hpp"

namespace srf_viz::tui {

class SelectDialog final : public Dialog {
 public:
  SelectDialog(std::string title, std::vector<std::string> options, std::size_t initial,
               std::function<void(std::optional<std::size_t>)> done) : Dialog(model_), model_(std::move(title), std::move(options), initial, std::move(done)) {}

 protected:
  std::vector<ftxui::Element> content(int width) override;

 private:
  core::SelectDialogModel model_;
};

}  // namespace srf_viz::tui
