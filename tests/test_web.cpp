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

#include <atomic>
#include <chrono>
#include <thread>

#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/net/topic_codec.hpp"
#include "srf_viz/web/context_link.hpp"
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


// 브라우저가 "토픽\0a,b" 로 보내면 연결된 App a · b 에게만 간다 (이름뿐이면 모두에게)
void context_link_send_reaches_only_the_chosen_robot() {
  using srf_engine::msgs::Twist;
  const auto options = [](const std::string& name, const std::vector<std::uint16_t>& servers = {}) {
    srf_engine::Context::Options o;
    o.network.name = name;
    o.network.host = "127.0.0.1";
    o.network.port = 0;
    for (const auto port : servers) o.network.add_server("127.0.0.1", port);
    return o;
  };
  srf_engine::Context r1(options("tg_r1")), r2(options("tg_r2"));
  srf_engine::Context viz(options("tg_viz", {r1.peer_network()->port(), r2.peer_network()->port()}));
  std::atomic<int> got1{0}, got2{0};
  auto s1 = r1.topics().subscribe<Twist>("cmd_vel_teleop", [&](const Twist&) { ++got1; }, srf_engine::QOS_COMMAND);
  auto s2 = r2.topics().subscribe<Twist>("cmd_vel_teleop", [&](const Twist&) { ++got2; }, srf_engine::QOS_COMMAND);
  ContextLink link(viz);
  srf_engine::net::RpcWriter writer;
  Twist twist;
  twist.linear.x = 0.1;
  srf_engine::net::find_topic_type(srf_engine::net::Kind::Twist)->encode(writer, &twist);
  const auto frame = [&](const std::string& topic) {
    return srf_engine::net::Frame{srf_engine::net::kFramePublish, topic, srf_engine::net::Kind::Twist, writer.data};
  };
  for (int i = 0; i < 100 && (got1 == 0 || got2 == 0); ++i) {  // 구독이 알려질 때까지 (대상 없이 = 모두에게)
    assert(link.send(frame("cmd_vel_teleop")));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
  assert(got1 > 0 && got2 > 0);
  std::this_thread::sleep_for(std::chrono::milliseconds(300));
  got1 = 0;
  got2 = 0;
  const auto pause = [] { std::this_thread::sleep_for(std::chrono::milliseconds(60)); };  // 명령 QoS 는 연속으로 오면 최신 것으로 합친다
  for (int i = 0; i < 3; ++i) {
    assert(link.send(frame(std::string("cmd_vel_teleop") + '\0' + "tg_r1")));
    pause();
  }
  assert(link.send(frame(std::string("cmd_vel_teleop") + '\0' + "tg_r1,tg_r2")));
  for (int i = 0; i < 100 && (got1 < 4 || got2 < 1); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
  std::this_thread::sleep_for(std::chrono::milliseconds(300));
  assert(got1 == 4 && got2 == 1);
}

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
  assert(http_get(web.port(), "/builtin_views.json").find(R"(["map","3d"])") != std::string::npos);  // 기본: 코어가 2D · 3D 를 만든다
  {
    srf_engine::Context no_views_context;
    VizWebOptions no_views = options;
    no_views.builtin_views.clear();  // 멀티 로봇 등: 코어 뷰 없음
    VizWeb bare(no_views, registry, no_views_context);
    assert(bare.initialize(error));
    assert(http_get(bare.port(), "/builtin_views.json").find("[]") != std::string::npos);
  }
  std::filesystem::remove_all(folder);

  context_link_send_reaches_only_the_chosen_robot();
  std::printf("all tests passed (viz_web)\n");
  return 0;
}
