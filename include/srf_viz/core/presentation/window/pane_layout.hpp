#pragma once
// 세 칸 배치 규칙 (화면 모름): 폭 · 접은 칸 · 포커스 → 왼쪽 / 가운데 / 오른쪽 칸을 보일지와 폭. 웹 viz 의 left · main · right 와 같은 틀.
//   넓음 (≥ kNarrow)  왼쪽 · 가운데 · 오른쪽 (접은 칸은 빼고)
//   좁음 (≥ kTiny)    가운데 + 옆 칸 하나 (왼쪽에 포커스가 있으면 왼쪽, 아니면 오른쪽) — 왼쪽은 저절로 접힌다
//   아주 좁음         포커스된 칸 하나만 (오른쪽이 가운데 위에 탭처럼)
#include "srf_viz/core/presentation/window/window_focus.hpp"

namespace srf_viz::core {

class PaneLayout {
 public:
  static constexpr int kNarrow = 100;
  static constexpr int kTiny = 70;

  // left_open · right_open = 사용자가 접지 않았다 (왼쪽은 보일 것이 있을 때만 true 로 넘긴다)
  [[nodiscard]] static PaneLayout compute(int width, bool left_open, bool right_open, WindowFocus focus);

  bool left = false;
  bool main = true;
  bool right = false;
  int left_width = 0;
  int main_width = 0;
  int right_width = 0;
};

}  // namespace srf_viz::core
