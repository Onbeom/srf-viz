#include "srf_viz/core/models/diagnostics/raw_diagnostics.hpp"

namespace srf_viz::core {

void RawDiagnostics::add(const srf_engine::msgs::DiagnosticArray& array, Clock::time_point now) {
  for (const auto& status : array.status) statuses_[status.name] = Heard{status, now};
}

std::vector<DiagnosticsRow> RawDiagnostics::rows(const std::string& robot, Clock::time_point now) const {
  std::vector<DiagnosticsRow> out;
  for (const auto& [name, heard] : statuses_) {
    const auto& s = heard.status;
    const int level = now - heard.at > kStale ? DiagnosticsRow::kStale : s.level;
    out.push_back({robot, 0, false, name, name, level, s.message, s.hardware_id, s.values});
  }
  return out;
}

}  // namespace srf_viz::core
