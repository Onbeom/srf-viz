#pragma once
// 포커스 가능한 큰 부품 (지도 · 글 · 표) 의 공통 부모.
#include "srf_viz/tui/component.hpp"

namespace srf_viz::tui {

class View : public Component {
 public:
  [[nodiscard]] bool focusable() const override { return true; }
};

}  // namespace srf_viz::tui
