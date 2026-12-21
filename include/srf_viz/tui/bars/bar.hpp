#pragma once
// 막대 (MenuBar · StateBar · HintBar) 의 공통 부모.
#include "srf_viz/tui/component.hpp"

namespace srf_viz::tui {

class Bar : public Component {
 public:
  // 막대가 원하는 줄 수 (가로 막대) 또는 폭 (세로 막대)
  [[nodiscard]] virtual int preferred_size(int available) const = 0;
};

}  // namespace srf_viz::tui
