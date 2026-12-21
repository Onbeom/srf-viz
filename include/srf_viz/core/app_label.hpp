#pragma once
// App 을 보이는 꼴 하나 (화면 셋 · 모든 목록 · 이름표): "이름(id 앞 6 자리)". id 를 모르면 이름만.
//   이름 = App 의 네트워크 이름 (= 호스트 이름 = artifacts/<이름> 폴더) — 바꾸지 않는다 (별칭 없음)
#include <string>
#include <string_view>

namespace srf_viz::core {

[[nodiscard]] inline std::string app_label(std::string_view name, std::string_view id) {
  std::string out(name);
  if (!id.empty()) out.append("(").append(id.substr(0, 6)).append(")");
  return out;
}

}  // namespace srf_viz::core
