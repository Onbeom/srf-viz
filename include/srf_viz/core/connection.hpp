#pragma once
// Signal 연결 손잡이 (RAII): 사라지면 끊긴다. 옮길 수만 있다.
#include <functional>
#include <utility>

namespace srf_viz::core {

class Connection {
 public:
  Connection() = default;
  explicit Connection(std::function<void()> disconnect) : disconnect_(std::move(disconnect)) {}
  ~Connection() { disconnect(); }
  Connection(Connection&& other) noexcept : disconnect_(std::exchange(other.disconnect_, nullptr)) {}
  Connection& operator=(Connection&& other) noexcept {
    if (this != &other) {
      disconnect();
      disconnect_ = std::exchange(other.disconnect_, nullptr);
    }
    return *this;
  }
  Connection(const Connection&) = delete;
  Connection& operator=(const Connection&) = delete;

  void disconnect() {
    if (disconnect_) std::exchange(disconnect_, nullptr)();
  }
  [[nodiscard]] bool connected() const { return static_cast<bool>(disconnect_); }

 private:
  std::function<void()> disconnect_;
};

}  // namespace srf_viz::core
