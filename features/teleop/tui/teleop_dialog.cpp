#include "features/teleop/tui/teleop_dialog.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace srf_viz::features {

using namespace ftxui;

namespace {
Element meter(const std::string& label, double value, double limit, const char* unit) {
  char text_value[32];
  std::snprintf(text_value, sizeof(text_value), "%+.2f %s", value, unit);
  const float ratio = limit > 0 ? static_cast<float>(std::min(1.0, std::abs(value) / limit)) : 0.f;
  return hbox({text(label) | size(WIDTH, EQUAL, 8), text(text_value) | size(WIDTH, EQUAL, 14),
               gauge(ratio) | flex | color(value >= 0 ? Color::Green : Color::Yellow)});
}
}  // namespace

TeleopDialog::TeleopDialog(std::shared_ptr<core::TeleopModel> model, std::shared_ptr<core::TeleopChannel> channel,
                           std::function<void()> pick_targets)
    : Dialog(model_), model_(std::move(model), std::move(channel), std::move(pick_targets)) {}

std::vector<Element> TeleopDialog::content(int) {
  const auto& teleop = model_.teleop();
  const core::TeleopCommand c = teleop.command();
  const auto& profile = teleop.profile();
  const auto& limits = profile.limits();
  std::vector<Element> rows;
  Element route = paragraph(model_.channel().route_text());
  rows.push_back(route);
  rows.push_back(separatorLight());
  rows.push_back(meter("앞뒤", c.linear, limits.max_linear, "m/s"));
  rows.push_back(meter("회전", c.angular, limits.max_angular, "rad/s"));
  if (profile.uses_side_and_up()) {
    rows.push_back(meter("옆", c.lateral, limits.max_linear, "m/s"));
    rows.push_back(meter("위아래", c.vertical, limits.max_linear, "m/s"));
  }
  rows.push_back(separatorLight());
  rows.push_back(text(model_.key_status()));
  return rows;
}

}  // namespace srf_viz::features
