#pragma once
// 동작 한 줄: activate() = action()
#include <functional>
#include <string>

#include "srf_viz/tui/menus/menu_item.hpp"

namespace srf_viz::tui {

class ActionItem final : public MenuItem {
 public:
  ActionItem(std::string key, LabelFn label, std::function<void()> action, PredicateFn enabled = {}, PredicateFn visible = {});
  ActionItem(std::string key, std::string label, std::function<void()> action, PredicateFn enabled = {}, PredicateFn visible = {});
  [[nodiscard]] std::string label() const override { return label_(); }
  [[nodiscard]] bool enabled() const override { return !enabled_ || enabled_(); }
  [[nodiscard]] bool visible() const override { return !visible_ || visible_(); }
  void activate() override {
    if (action_) action_();
  }

 private:
  LabelFn label_;
  std::function<void()> action_;
  PredicateFn enabled_;
  PredicateFn visible_;
};

}  // namespace srf_viz::tui
