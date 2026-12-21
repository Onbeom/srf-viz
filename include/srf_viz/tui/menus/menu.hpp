#pragma once
// 내용이 글인 화면 (옛 CLI op/menus/menu.py). center_lines() 를 그릴 때마다 다시 부른다 (Template Method 의 고리).
// 글을 둘 곳: Place::Status = 오른쪽 칸 메뉴 아래 (짧은 상태 — 기본), Place::Main = 가운데 큰 보기 (긴 표 · 그래프 · JSON).
#include <string>

#include "srf_viz/tui/pages/page.hpp"
#include "srf_viz/tui/style.hpp"
#include "srf_viz/tui/views/text_view.hpp"

namespace srf_viz::tui {

class Menu : public Page {
 public:
  enum class Place { Status, Main };

  explicit Menu(std::string title, Place place = Place::Status);
  [[nodiscard]] Component* status() override { return place_ == Place::Status ? &text_ : nullptr; }
  [[nodiscard]] Component* main_view() override { return place_ == Place::Main ? &text_ : nullptr; }
  [[nodiscard]] virtual Lines center_lines() { return {}; }

 private:
  Place place_;
  TextView text_;
};

}  // namespace srf_viz::tui
