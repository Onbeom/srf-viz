#pragma once
// 접고 펴기 기억 (화면 모름): 칸 안의 묶음 (왼쪽 Apps · Topics, 오른쪽 플러그인 패널) 마다 접혔나를 id 로 기억한다 — 앱이 도는 동안.
#include <set>
#include <string>

namespace srf_viz::core {

class FoldState {
 public:
  [[nodiscard]] bool folded(const std::string& id) const { return folded_.count(id) != 0; }
  void set_folded(const std::string& id, bool folded) {
    if (folded) folded_.insert(id);
    else folded_.erase(id);
  }
  void toggle(const std::string& id) { set_folded(id, !folded(id)); }
  // 머리 줄 표시: ▾ 펼침 · ▸ 접힘
  [[nodiscard]] const char* marker(const std::string& id) const { return folded(id) ? "▸" : "▾"; }

 private:
  std::set<std::string> folded_;
};

}  // namespace srf_viz::core
