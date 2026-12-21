#include "srf_viz/core/presentation/pages/main_menu_model.hpp"

#include <string>
#include <utility>

#include "srf_engine/context.hpp"
#include "srf_viz/core/models/apps/apps_format.hpp"
#include "srf_viz/core/robots.hpp"

namespace srf_viz::core {

MainMenuModel::MainMenuModel(srf_engine::Context& context, Robots& robots)
    : context_(context), robots_(robots), on_robots_(robots.changed.connect([this] { changed_ = true; })) {}

bool MainMenuModel::take_changed() { return std::exchange(changed_, false); }

std::string MainMenuModel::robot_label(const std::string& name) const {
  for (const auto& row : robots_.rows()) {
    if (row.name != name) continue;
    std::string out = std::string(row.targeted ? "☑ " : "☐ ") + (row.reference ? "★ " : "  ") + (row.live ? "● " : "○ ") + row.label;
    return out + " · " + (row.age_sec ? AppsFormat::age(*row.age_sec) : std::string(robots_.connected(name) ? "연결됨" : "못 들음"));
  }
  return robots_.label(name);
}

std::vector<MenuEntry> MainMenuModel::entries() {
  const auto names = robots_.names();
  if (names.empty()) {
    const bool local = context_.peer_network() == nullptr;
    return {{.key = "", .label = [local] { return std::string(local ? "로봇 없음 — 이 App 안의 토픽" : "로봇 없음 — 연결을 기다리는 중"); }, .action = {}}};
  }
  std::vector<MenuEntry> out;
  for (const auto& name : names) {
    out.push_back({.key = "", .label = [this, name] { return robot_label(name); }, .action = [this, name] { robots_.set_focus(name); }});
  }
  return out;
}

Lines MainMenuModel::center_lines(const Lines& summary) const {
  Lines lines = {{"요약", Tone::Accent, true}};
  lines.insert(lines.end(), summary.begin(), summary.end());
  lines.push_back({""});
  lines.push_back({"Enter 기준 ★ · t 대상 고르기 · 탭 글자 = 그 화면 · ? 도움말", Tone::Dim});
  return lines;
}

}  // namespace srf_viz::core
