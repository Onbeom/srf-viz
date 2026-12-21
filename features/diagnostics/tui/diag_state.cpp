#include "features/diagnostics/tui/diag_state.hpp"

#include "srf_viz/core/models/diagnostics/diagnostics_model.hpp"
#include "srf_viz/tui/window.hpp"

namespace srf_viz::features {

std::string DiagState::text() const {
  const auto s = model_.summary();
  if (s.total == 0) return "진단 -";
  if (s.error > 0) return "진단 오류 " + std::to_string(s.error) + (s.warn > 0 ? " · 주의 " + std::to_string(s.warn) : "");
  if (s.warn > 0) return "진단 주의 " + std::to_string(s.warn);
  return "진단 OK(" + std::to_string(s.total) + ")";
}

core::Tone DiagState::tone() const {
  const auto s = model_.summary();
  if (s.total == 0) return core::Tone::Dim;
  if (s.error > 0) return core::Tone::Error;
  return s.warn > 0 ? core::Tone::Warn : core::Tone::Good;
}

void DiagState::activate() { window_.navigate("diagnostics"); }

}  // namespace srf_viz::features
