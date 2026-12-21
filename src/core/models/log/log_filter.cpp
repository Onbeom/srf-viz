#include "srf_viz/core/models/log/log_filter.hpp"

#include <array>

namespace srf_viz::core {

namespace {
constexpr std::array<LogFilter::Choice, 4> kChoices = {{
    {"d", LogFilter::Level::All, "전부"},
    {"i", LogFilter::Level::Info, "INFO 이상"},
    {"w", LogFilter::Level::Warn, "WARN 이상"},
    {"e", LogFilter::Level::Error, "ERROR 이상"},
}};
}  // namespace

std::span<const LogFilter::Choice> LogFilter::choices() { return kChoices; }

std::optional<LogFilter::Level> LogFilter::from_key(std::string_view key) {
  for (const auto& choice : kChoices) {
    if (key == choice.key) return choice.level;
  }
  return std::nullopt;
}

std::string_view LogFilter::label(Level level) {
  for (const auto& choice : kChoices) {
    if (choice.level == level) return choice.label;
  }
  return {};
}

bool LogFilter::accepts(const LogEntry& entry, const std::string& robot) const {
  if (entry.log.level < static_cast<int>(level_)) return false;
  return robot.empty() || entry.origin == robot;
}

}  // namespace srf_viz::core
