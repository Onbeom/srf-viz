#include "apps_web_plugin.hpp"

#include <stdexcept>
#include <string>

#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/net/net_protocol.hpp"
#include "srf_engine/qos.hpp"
#include "srf_engine/util/json.hpp"
#include "srf_viz/web/web_rpc.hpp"

namespace srf_viz::web {

AppsWebPlugin::AppsWebPlugin() : VizWebPlugin({"apps", "Apps", "/plugins/apps.js"}) {}

void AppsWebPlugin::configure(VizWebHost& host) {
  host.add_www(SRF_VIZ_APPS_WWW);
  host.add_topic({"srf/apps", srf_engine::net::Kind::String, srf_engine::QOS_DEFAULT});
  auto& context = host.context();
  host.rpc().add("apps/detail", [&context](const srf_engine::Json& params, const WebRpc::Notify&) {
    const std::string id = params["id"].as_string();
    if (id.size() != 16 || id.find_first_not_of("0123456789abcdef") != std::string::npos) {
      throw std::runtime_error("apps/detail: id 는 16 자리 16 진수다");  // 서비스 이름에 그대로 들어간다
    }
    const auto reply =
        context.services().call<srf_engine::msgs::Empty, srf_engine::msgs::String>("srf/apps/" + id, {});
    auto json = srf_engine::Json::parse(reply.data);
    if (!json) throw std::runtime_error("apps/detail: 응답이 JSON 이 아니다");
    return *json;
  });
}

}  // namespace srf_viz::web
