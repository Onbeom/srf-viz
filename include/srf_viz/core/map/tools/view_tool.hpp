#pragma once
// 기본: 보기만 (이동 · 확대는 MapScene 이) (MapTool)
#include <string>

#include "srf_viz/core/map/map_tool.hpp"

namespace srf_viz::core {

class ViewTool final : public MapTool {
 public:
  [[nodiscard]] std::string title() const override { return "보기"; }
};

}  // namespace srf_viz::core
