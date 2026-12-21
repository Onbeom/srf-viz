#pragma once
// 처리 중 창 손잡이 (RAII): 사라지면 창이 닫힌다. progress 로 진행 글을 바꾼다.
#include <string>
#include <utility>

#include "srf_viz/tui/window.hpp"

namespace srf_viz::tui {

class BusyHandle {
 public:
  BusyHandle() = default;
  BusyHandle(Window& window, DialogId id) : window_(&window), id_(id) {}
  ~BusyHandle() { close(); }
  BusyHandle(BusyHandle&& other) noexcept : window_(std::exchange(other.window_, nullptr)), id_(other.id_) {}
  BusyHandle& operator=(BusyHandle&& other) noexcept {
    if (this != &other) {
      close();
      window_ = std::exchange(other.window_, nullptr);
      id_ = other.id_;
    }
    return *this;
  }
  BusyHandle(const BusyHandle&) = delete;
  BusyHandle& operator=(const BusyHandle&) = delete;

  void progress(std::string text);
  void close();

 private:
  Window* window_ = nullptr;
  DialogId id_ = 0;
};

}  // namespace srf_viz::tui
