#include <cstdio>
#include <string>
#include <utility>

#include "srf_engine/app.hpp"
#include "srf_viz/web/viz_web.hpp"
#include "srf_viz/web/viz_web_cli.hpp"
#include "srf_viz/web/viz_web_plugins.hpp"

int main(int argc, char** argv) {
  srf_viz::web::VizWebOptions options;
  bool help = false;
  std::string error;
  if (!srf_viz::web::parse_viz_web_options(argc, argv, options, help, error)) {
    std::fprintf(stderr, "[viz-web] %s\n", error.c_str());
    return 1;
  }
  if (help) {
    return 0;
  }

  // Core web viewer plugins. Navigation / map panels come from srf-nav's viz/web, map markers from srf-map's, the schedule
  // from srf-scheduler's; project gateways add those and their own.
  srf_viz::web::VizWebPluginRegistry registry;
  srf_viz::web::register_web_plugins(registry,
                                            {"teleop", "diagnostics", "apps"});

  srf_engine::net::PeerNetworkOptions network;
  network.name = "srf_viz_web";
  if (!options.robot_host.empty()) {
    network.add_server(options.robot_host, options.robot_port);
  }
  network.token = options.token;
  if (options.peer_port != 0) {  // 다른 srf 앱이 이 게이트웨이를 거쳐 로봇에 붙는다 (같은 토큰)
    network.host = "0.0.0.0";
    network.port = options.peer_port;
    network.announce = false;
  }
  srf_engine::App app(nullptr, network);
  srf_viz::web::VizWeb web(std::move(options), std::move(registry), app.context());
  if (!web.initialize(error)) {
    std::fprintf(stderr, "[viz-web] %s\n", error.c_str());
    return 1;
  }
  return web.run();
}
