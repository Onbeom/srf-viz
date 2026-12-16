#pragma once

// 코어 TUI 플러그인: topics(토픽 목록·주기·내용), teleop(키보드 주행), log(rosout), diagnostics(진단), apps(붙은 App · 왕복 지연 · 속도).
#include <string>
#include <vector>

#include "srf_viz/tui/tui_plugin.hpp"

namespace srf_viz::tui {

void register_tui_plugins(TuiPluginRegistry& registry);

// to_json 한 줄 JSON을 들여쓴 줄들로. 숫자·문자열만 든 배열은 한 줄로 둔다.
std::vector<std::string> pretty_json(const std::string& json, std::size_t max_lines);

}  // namespace srf_viz::tui
