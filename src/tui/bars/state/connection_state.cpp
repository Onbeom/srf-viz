#include "srf_viz/tui/bars/state/connection_state.hpp"

#include "srf_engine/context.hpp"
#include "srf_engine/net/net_peer.hpp"

namespace srf_viz::tui {

bool ConnectionState::connected() const {
  const auto* network = context_.peer_network();
  return network != nullptr && !network->peers().empty();
}

std::string ConnectionState::text() const {
  if (context_.peer_network() == nullptr) return "● 로컬";
  return connected() ? "● 연결됨" : "○ 연결 안 됨";
}

core::Tone ConnectionState::tone() const {
  if (context_.peer_network() == nullptr) return core::Tone::Info;
  return connected() ? core::Tone::Good : core::Tone::Error;
}

}  // namespace srf_viz::tui
