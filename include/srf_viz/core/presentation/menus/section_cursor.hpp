#pragma once
// 접을 수 있는 묶음 목록의 고른 줄 (Presentation Model): 묶음마다 머리 줄 + (펼쳤으면) 줄들. ↑↓ (돌아 감) · Home/End · →/PgDn 다음 묶음 · ←/PgUp 제 묶음 머리 / 앞 묶음.
// Enter · Space 를 머리 줄에서 치면 접고 펴기 (FoldState), 줄에서 Enter 면 그 줄을 고른다 — 화면의 SidePanel 이 실행한다.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "srf_viz/core/key.hpp"
#include "srf_viz/core/presentation/menus/fold_state.hpp"

namespace srf_viz::core {

class SectionCursor {
 public:
  struct Section {
    std::string id;
    std::size_t rows = 0;
  };
  // 고른 자리: row 가 없으면 머리 줄
  struct Position {
    std::size_t section = 0;
    std::optional<std::size_t> row;
    friend bool operator==(const Position&, const Position&) = default;
  };

  // 받았으면 true. Enter 를 줄에서 치면 picked 에 그 자리 (머리 줄이면 접고 펴기만)
  bool on_key(const Key& key, const std::vector<Section>& sections, FoldState& folds, std::optional<Position>* picked = nullptr);
  // 보이는 줄 차례 (묶음 머리 · 펼친 줄) — 그리기용
  [[nodiscard]] static std::vector<Position> visible(const std::vector<Section>& sections, const FoldState& folds);
  // 지금 고른 줄 (목록이 줄었으면 마지막 줄로)
  [[nodiscard]] std::size_t index(std::size_t count) const { return count == 0 ? 0 : (index_ < count ? index_ : count - 1); }

 private:
  std::size_t index_ = 0;
};

}  // namespace srf_viz::core
