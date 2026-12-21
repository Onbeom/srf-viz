#pragma once
// 메뉴 한 줄의 설명 (화면 모름): core 모델이 "이런 줄들" 을 내면 화면의 Page 가 ActionItem · InfoItem 으로 바꿔 단다.
#include <functional>
#include <string>

namespace srf_viz::core {

using LabelFn = std::function<std::string()>;
using PredicateFn = std::function<bool()>;

struct MenuEntry {
  std::string key;               // 항목 키 ("1" · "n" …). 비면 키 없음
  LabelFn label;                 // 그릴 때마다 다시 부른다
  std::function<void()> action;  // 비면 안내 줄 (InfoItem — 실행 안 됨)
  PredicateFn enabled = {};      // 비면 늘 쓸 수 있음
  PredicateFn visible = {};      // 비면 늘 보임
};

}  // namespace srf_viz::core
