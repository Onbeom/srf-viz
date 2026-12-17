#pragma once

#include "srf_viz/web/viz_web_plugins.hpp"

namespace srf_viz::web {

// 드론 Teleop 패널 (/plugins/teleop_drone.js): 일반 teleop 패널 + 옆 · 위아래 → cmd_vel_teleop (linear x · y · z, angular z).
// teleop.js 를 가져다 쓰므로 teleop 의 www 폴더도 붙인다.
class TeleopDroneWebPlugin final : public VizWebPlugin {
 public:
  TeleopDroneWebPlugin();
  void configure(VizWebHost& host) override;
};

}  // namespace srf_viz::web
