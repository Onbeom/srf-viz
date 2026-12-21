#pragma once
// 왼쪽 메뉴의 고른 줄과 키 규칙 (Presentation Model): ↑↓ (돌아 감) · Home/End · 숫자 (1 초 안에 이어 치면 10 · 11 …) · 글자 (항목 키).
// 화면의 MenuBar 는 보이는 항목의 키 목록을 넘기고, 고른 줄을 그리기만 한다.
#include <chrono>
#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "srf_viz/core/key.hpp"

namespace srf_viz::core {

class MenuCursor {
 public:
  using Clock = std::chrono::steady_clock;
  // 항목 키로 못 쓰는 글자 (Window 의 이동 키: 뒤로 · 메인 · 끝 · 새로고침 · 도움말)
  static constexpr const char* kNavigationKeys = "bmqr?";
  static constexpr std::chrono::seconds kDigitGap{1};

  // now: 시험이 시계를 바꿔 끼운다
  explicit MenuCursor(std::function<Clock::time_point()> now = [] { return Clock::now(); }) : now_(std::move(now)) {}

  // keys = 보이는 항목들의 키 (순서대로, 비면 키 없음). 받았으면 true (못 받은 키는 Window 가)
  bool on_key(const Key& key, const std::vector<std::string>& keys);
  // 고른 줄 (항목이 줄었으면 마지막 줄로 자른 값)
  [[nodiscard]] std::size_t index(std::size_t count) const;
  [[nodiscard]] std::size_t raw_index() const { return index_; }
  // 그 줄로 (화면이 목록을 다시 만든 뒤 고른 줄에 머물기) — 치던 숫자는 그대로
  void move_to(std::size_t index) { index_ = index; }
  // 마우스로 그 줄을 골랐다 — 치던 숫자는 잊는다
  void pick(std::size_t index);
  // 둘 이상이 쓰는 항목 키 (빈 키 빼고, 처음 나온 순서). 겹치면 뒤 항목은 키로 못 고른다 — 메뉴 · 등록부가 막는다
  [[nodiscard]] static std::vector<std::string> duplicates(const std::vector<std::string>& keys);

 private:
  bool on_digit(const Key& key, const std::vector<std::string>& keys);

  std::function<Clock::time_point()> now_;
  std::size_t index_ = 0;
  std::string digits_;
  Clock::time_point digits_at_{};
};

}  // namespace srf_viz::core
