#pragma once
// 연결 칸: peer 가 하나라도 붙었나 (peer 없이 도는 App 이면 "로컬")
#include "srf_viz/tui/bars/state/state.hpp"

namespace srf_engine {
class Context;
}

namespace srf_viz::tui {

class ConnectionState final : public State {
 public:
  explicit ConnectionState(srf_engine::Context& context) : context_(context) {}
  [[nodiscard]] std::string text() const override;
  [[nodiscard]] core::Tone tone() const override;

 private:
  [[nodiscard]] bool connected() const;
  srf_engine::Context& context_;
};

}  // namespace srf_viz::tui
