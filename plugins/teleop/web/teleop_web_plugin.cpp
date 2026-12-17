#include "teleop_web_plugin.hpp"

namespace srf_viz::web {

TeleopWebPlugin::TeleopWebPlugin() : VizWebPlugin({"teleop", "Teleop", "/plugins/teleop.js"}) {}

void TeleopWebPlugin::configure(VizWebHost& host) { host.add_www(SRF_VIZ_TELEOP_WWW); }

}  // namespace srf_viz::web
