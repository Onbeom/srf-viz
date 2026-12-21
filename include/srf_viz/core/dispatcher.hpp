#pragma once
// 화면 스레드로 일 보내기 (추상). 엔진 콜백 스레드 · 작업 스레드가 화면 상태를 건드릴 때는 반드시 이것으로.
//   TUI: QueueDispatcher + wake (ScreenInteractive::PostEvent) · Qt: QtDispatcher (QueuedConnection) · 시험: QueueDispatcher + drain()
#include <functional>

namespace srf_viz::core {

class Dispatcher {
 public:
  virtual ~Dispatcher() = default;
  // 어느 스레드에서 불러도 된다. fn 은 화면 스레드에서 나중에 돈다
  virtual void post(std::function<void()> fn) = 0;
};

}  // namespace srf_viz::core
