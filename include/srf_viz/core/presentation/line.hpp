#pragma once
// 글 한 줄 (가운데 글 화면 · 결과창): 글 · 뜻 (Tone) · 굵게. 세 화면이 같은 값을 그린다.
#include <string>
#include <vector>

#include "srf_viz/core/tone.hpp"

namespace srf_viz::core {

struct Line {
  std::string text;
  Tone tone = Tone::Normal;
  bool bold = false;
  friend bool operator==(const Line&, const Line&) = default;
};
using Lines = std::vector<Line>;

}  // namespace srf_viz::core
