#pragma once
// 도움말 (?) 글: 키 규약 (docs/architecture.md §4) + 화면이 더하는 줄 + 지금 포커스의 안내.
#include <string>
#include <string_view>

namespace srf_viz::core {

// extra_line: 화면만의 줄 (Qt: 마우스) — 비면 없음. focused_hints: 지금 포커스된 부품의 안내 — 비면 없음
[[nodiscard]] std::string key_help(std::string_view extra_line, std::string_view focused_hints);

}  // namespace srf_viz::core
