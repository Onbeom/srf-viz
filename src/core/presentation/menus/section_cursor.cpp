#include "srf_viz/core/presentation/menus/section_cursor.hpp"

namespace srf_viz::core {

std::vector<SectionCursor::Position> SectionCursor::visible(const std::vector<Section>& sections, const FoldState& folds) {
  std::vector<Position> out;
  for (std::size_t s = 0; s < sections.size(); ++s) {
    out.push_back({s, std::nullopt});
    if (folds.folded(sections[s].id)) continue;
    for (std::size_t r = 0; r < sections[s].rows; ++r) out.push_back({s, r});
  }
  return out;
}

bool SectionCursor::on_key(const Key& key, const std::vector<Section>& sections, FoldState& folds, std::optional<Position>* picked) {
  const auto rows = visible(sections, folds);
  if (rows.empty()) return false;
  const std::size_t n = rows.size();
  index_ = index(n);
  if (key == "down") index_ = (index_ + 1) % n;
  else if (key == "up") index_ = (index_ + n - 1) % n;
  else if (key == "home") index_ = 0;
  else if (key == "end") index_ = n - 1;
  else if (key == "pgdn" || key == "right") {  // 다음 묶음 머리 줄로 (마지막이면 첫 묶음)
    const std::size_t next = (rows[index_].section + 1) % sections.size();
    for (std::size_t i = 0; i < n; ++i) if (rows[i].section == next && !rows[i].row) index_ = i;
  } else if (key == "pgup" || key == "left") {  // 줄이면 제 묶음 머리, 머리면 앞 묶음 머리
    const std::size_t cur = rows[index_].section;
    const std::size_t want = rows[index_].row ? cur : (cur + sections.size() - 1) % sections.size();
    for (std::size_t i = 0; i < n; ++i) if (rows[i].section == want && !rows[i].row) index_ = i;
  }
  else if (key == "enter" || key == "space") {
    const Position at = rows[index_];
    if (!at.row) {
      folds.toggle(sections[at.section].id);  // 고른 줄은 그 머리 줄에 그대로 (머리 줄 앞은 바뀌지 않는다)
      return true;
    }
    if (key == "space") return false;
    if (picked != nullptr) *picked = at;
  } else {
    return false;
  }
  return true;
}

}  // namespace srf_viz::core
