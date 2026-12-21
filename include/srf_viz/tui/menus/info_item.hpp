#pragma once
// 고를 게 없을 때 안내 한 줄 (실행 안 됨)
#include <string>
#include <utility>

#include "srf_viz/tui/menus/menu_item.hpp"

namespace srf_viz::tui {

class InfoItem final : public MenuItem {
 public:
  explicit InfoItem(std::string text) : MenuItem(""), text_(std::move(text)) {}
  [[nodiscard]] std::string label() const override { return text_; }
  [[nodiscard]] bool enabled() const override { return false; }

 private:
  std::string text_;
};

}  // namespace srf_viz::tui
