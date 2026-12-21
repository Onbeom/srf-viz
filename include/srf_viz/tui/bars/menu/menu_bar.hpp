#pragma once
// 왼쪽 메뉴 막대: 화면 (Page) 의 메뉴 항목을 세로로 늘어놓고 고른 줄을 그린다. 키 규칙 (↑↓ · 숫자 · 항목 키) 은 core::MenuCursor.
// Enter 는 activate() → 고른 항목의 activate(). 줄 그리기는 항목이 (MenuItem::render).
#include <string>
#include <vector>

#include "srf_viz/core/presentation/menus/menu_cursor.hpp"
#include "srf_viz/tui/bars/bar.hpp"

namespace srf_viz::tui {

class Page;
class MenuItem;

class MenuBar final : public Bar {
 public:
  // 항목 키로 못 쓰는 글자 (Window 의 이동 키)
  static constexpr const char* kNavigationKeys = core::MenuCursor::kNavigationKeys;

  explicit MenuBar(Page& page) : page_(page) {}

  [[nodiscard]] bool focusable() const override { return true; }
  [[nodiscard]] std::string hints() const override;
  void activate() override;
  bool on_key(const core::Key& key) override;
  [[nodiscard]] ftxui::Element render(const RenderContext& context) override;
  [[nodiscard]] int preferred_size(int available) const override;

  [[nodiscard]] MenuItem* focused() const;
  void focus_index(std::size_t index) { cursor_.move_to(index); }
  [[nodiscard]] std::size_t index() const { return cursor_.raw_index(); }

 private:
  [[nodiscard]] std::vector<MenuItem*> items() const;

  Page& page_;
  core::MenuCursor cursor_;
};

}  // namespace srf_viz::tui
