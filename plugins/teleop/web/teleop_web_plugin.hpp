#pragma once

#include "srf_viz/web/viz_web_plugins.hpp"

namespace srf_viz::web {

// Teleop 패널 (/plugins/teleop.js): 속도 슬라이더 · 방향 버튼 → cmd_vel_teleop. 브라우저 쪽만 있고, 여기서는 www 폴더만 붙인다.
class TeleopWebPlugin final : public VizWebPlugin {
 public:
  TeleopWebPlugin();
  void configure(VizWebHost& host) override;
};

}  // namespace srf_viz::web
