#include "teleop_drone_web_plugin.hpp"

namespace srf_viz::web {

TeleopDroneWebPlugin::TeleopDroneWebPlugin() : VizWebPlugin({"teleop_drone", "Teleop (drone)", "/plugins/teleop_drone.js"}) {}

void TeleopDroneWebPlugin::configure(VizWebHost& host) {
  host.add_www(SRF_VIZ_TELEOP_DRONE_WWW);
  host.add_www(SRF_VIZ_TELEOP_WWW);  // teleop.js (패널 본체)
}

}  // namespace srf_viz::web
