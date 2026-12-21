#pragma once
// 결과창 그리기 (View): 보이는 줄들 · 위치. 스크롤 규칙은 core::PagerDialogModel.
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "srf_viz/core/presentation/dialogs/pager_dialog_model.hpp"
#include "srf_viz/tui/dialog/dialog.hpp"

namespace srf_viz::tui {

class PagerDialog final : public Dialog {
 public:
  PagerDialog(std::string title, const std::string& text) : Dialog(model_), model_(std::move(title), text) {}

 protected:
  std::vector<ftxui::Element> content(int width) override;

 private:
  core::PagerDialogModel model_;
};

}  // namespace srf_viz::tui
