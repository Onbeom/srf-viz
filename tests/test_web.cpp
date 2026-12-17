// 웹 Viz 플러그인 검사: 레지스트리 순서·덮어쓰기, plugins.json, configure()가 서비스 전에 불리고 add_www 폴더가 서빙되는지.
#undef NDEBUG  // assert는 Release 빌드에서도 검사한다 (connect/send도 assert 안에 있다)
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "srf_engine/context.hpp"
#include "srf_viz/web/viz_web.hpp"
#include "srf_viz/web/viz_web_plugins.hpp"

using namespace srf_viz::web;

namespace {

std::string http_get(std::uint16_t port, const std::string& path) {
  const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  assert(::connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0);
  const std::string request = "GET " + path + " HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n";
  assert(::send(fd, request.data(), request.size(), 0) == static_cast<ssize_t>(request.size()));
  std::string response;
  char buffer[4096];
  for (ssize_t n; (n = ::recv(fd, buffer, sizeof(buffer), 0)) > 0;) response.append(buffer, static_cast<std::size_t>(n));
  ::close(fd);
  return response;
}

struct Probe {
  bool configured = false;
  std::string folder;
};

class ProbePlugin final : public VizWebPlugin {
 public:
  explicit ProbePlugin(std::shared_ptr<Probe> probe) : VizWebPlugin({"probe", "Probe", "/plugins/probe.js"}), probe_(std::move(probe)) {}
  void configure(VizWebHost& host) override {
    probe_->configured = true;
    host.add_www(probe_->folder);
    host.add_topic({"probe/status", srf_engine::net::Kind::String, srf_engine::QOS_DEFAULT});
  }

 private:
  std::shared_ptr<Probe> probe_;
};

}  // namespace

int main() {
  // 레지스트리: 추가 순서, 같은 id는 자리 그대로 바꾼다, JS 전용 add(name, title, module).
  VizWebPluginRegistry registry;
  register_web_plugins(registry, {"diagnostics", "teleop"});
  registry.add("teleop", "Drive", "/plugins/drive.js");
  auto probe = std::make_shared<Probe>();
  registry.add("probe", [probe] { return std::make_unique<ProbePlugin>(probe); });
  assert((registry.ids() == std::vector<std::string>{"diagnostics", "teleop", "probe"}));
  assert(registry.create("teleop")->info().module == "/plugins/drive.js");
  assert(registry.create("nope") == nullptr);
  VizWebPluginRegistry drone;
  register_web_plugins(drone, {"teleop_drone"});
  assert(drone.create("teleop_drone")->info().module == "/plugins/teleop_drone.js");

  std::vector<std::unique_ptr<IVizWebPlugin>> plugins;
  plugins.push_back(registry.create("diagnostics"));
  assert(manifest_json(plugins) == R"([{"name":"diagnostics","title":"Diagnostics","module":"/plugins/diagnostics.js"}])");

  // configure()가 initialize()에서 불리고, 플러그인 www 폴더가 코어 www보다 먼저 서빙된다.
  const auto folder = std::filesystem::temp_directory_path() / "srf_viz_web_test_www";
  std::filesystem::create_directories(folder / "plugins");
  std::ofstream(folder / "plugins" / "probe.js") << "export function init() {} // probe";
  probe->folder = folder.string();

  srf_engine::Context context;
  VizWebOptions options;
  options.bind_address = "127.0.0.1";
  options.port = 0;
  options.robot_host.clear();
  VizWeb web(options, registry, context);
  std::string error;
  assert(web.initialize(error));
  assert(probe->configured);
  const std::string script = http_get(web.port(), "/plugins/probe.js");
  assert(script.find("200 OK") != std::string::npos && script.find("// probe") != std::string::npos);
  const std::string manifest = http_get(web.port(), "/plugins.json");
  assert(manifest.find(R"("name":"probe")") != std::string::npos && manifest.find("/plugins/drive.js") != std::string::npos);
  assert(http_get(web.port(), "/plugins/none.js").find("404") != std::string::npos);
  std::filesystem::remove_all(folder);

  std::printf("all tests passed (viz_web)\n");
  return 0;
}
