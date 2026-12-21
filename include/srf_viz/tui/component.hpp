#pragma once
// 화면 부품의 최상위 부모 (Composite). 메뉴 항목 · 상태 칸 · 막대 · 가운데 부품 · 창이 모두 이 아래다 (옛 CLI op/component.py).
//   focusable  키보드로 포커스할 수 있나     on_key    키 하나 → 처리했으면 true (못 받은 키는 부모가)
//   activate   Enter (항목 실행 · 칸 열기)    render    그리기 (RenderContext 크기 · 포커스 · 고름)
#include <ftxui/dom/elements.hpp>

#include <string>

#include "srf_viz/core/key.hpp"

namespace srf_viz::tui {

// 부품을 그릴 자리
struct RenderContext {
  int width = 80;
  int height = 24;
  bool focused = false;   // 키보드 포커스가 여기 (또는 부모 막대) 에 있다
  bool selected = false;  // 부모 안에서 지금 고른 자식이다 (메뉴 줄 · 상태 칸)
};

class Component {
 public:
  virtual ~Component() = default;
  Component() = default;
  Component(const Component&) = delete;
  Component& operator=(const Component&) = delete;

  [[nodiscard]] virtual bool focusable() const { return false; }
  // 포커스됐을 때 하단 안내 줄
  [[nodiscard]] virtual std::string hints() const { return {}; }
  virtual bool on_key(const core::Key& key) {
    (void)key;
    return false;
  }
  virtual void activate() {}
  [[nodiscard]] virtual ftxui::Element render(const RenderContext& context) = 0;
};

}  // namespace srf_viz::tui
