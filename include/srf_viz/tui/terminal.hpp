#pragma once
// 터미널 어댑터 (Adapter): FTXUI 의 화면 · 이벤트를 App 의 render / on_key 로 잇는다. App 은 FTXUI 루프를 모른다.
#include <ftxui/component/event.hpp>

#include "srf_viz/core/key.hpp"

namespace srf_viz::tui {

class App;

// FTXUI 이벤트 → 공용 키 이름 (모르는 이벤트는 빈 Key)
[[nodiscard]] core::Key key_from_event(const ftxui::Event& event);

// 전체 화면으로 App 을 돌린다. q 로 끝내면 0
class InteractiveTerminal {
 public:
  int run(App& app);
};

}  // namespace srf_viz::tui
