// 토픽 화면 시나리오 (TUI): 목록 → 고르기 → 로봇별 빈도 · JSON, 코덱 없음 · JSON 없음 · 화면을 닫으면 구독 끝.
#include <chrono>
#include <cstdint>
#include <string>
#include <thread>

#include "features/topics/tui/topics_plugin.hpp"
#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/net/origin.hpp"
#include "srf_engine/net/topic_codec.hpp"
#include "srf_engine/node.hpp"
#include "srf_viz/core/models/topics/topic_probe.hpp"
#include "srf_viz/tui/app.hpp"
#include "srf_viz/tui/testing/tui_driver.hpp"
#include "support/check.hpp"

namespace topics_test {
struct NoCodec {
  int value = 0;
};
struct NoJson {
  int value = 0;
};
}  // namespace topics_test
SRF_MESSAGE_NAME(topics_test::NoCodec, "topics_test/NoCodec")
SRF_MESSAGE_NAME(topics_test::NoJson, "topics_test/NoJson")

using namespace srf_viz;
using namespace std::chrono_literals;

namespace {

class AsRobot {
 public:
  AsRobot(std::uint64_t id, const std::string& name) : saved_(srf_engine::net::detail::receiving_origin()) {
    srf_engine::net::detail::remember_app(id, name);
    srf_engine::net::detail::receiving_origin() = id;
  }
  ~AsRobot() { srf_engine::net::detail::receiving_origin() = saved_; }

 private:
  std::uint64_t saved_;
};

srf_engine::msgs::Twist twist(double x) {
  srf_engine::msgs::Twist t;
  t.linear.x = x;
  return t;
}

// 조건이 맞을 때까지 화면을 다시 그린다 (tick 이 dispatcher 를 돌린다)
template <class Pred>
bool draw_until(tui::TuiDriver& drive, Pred pred, std::chrono::milliseconds limit = 2000ms) {
  const auto end = std::chrono::steady_clock::now() + limit;
  while (std::chrono::steady_clock::now() < end) {
    drive.draw();
    if (pred()) return true;
    std::this_thread::sleep_for(5ms);
  }
  return pred();
}

std::size_t subscribers(srf_engine::Context& context, const std::string& name) {
  for (const auto& info : context.topics().topic_info()) {
    if (info.topic == name) return info.subscribers;
  }
  return 0;
}

}  // namespace

TEST(tui_topics_lists_picks_and_shows_per_robot) {
  srf_engine::Context context;
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  robot.publish("cmd_vel", twist(0.5));
  tui::App app(context, {.title = "t"});
  app.install(std::make_unique<features::TopicsTuiPlugin>("t"));
  tui::TuiDriver drive(app, 120, 40);
  CHECK(drive.shows(" t 토픽"));
  drive.press("t");  // 탭 글자 = 바로 그 탭
  CHECK(drive.shows("메인 › 토픽"));
  CHECK(drive.shows("1) cmd_vel"));
  CHECK(drive.shows("cmd_vel  geometry_msgs/Twist"));
  CHECK(subscribers(context, "cmd_vel") == 0);  // 고르기 전에는 구독하지 않는다
  drive.press("1").press("enter");
  CHECK(drive.shows("메시지를 기다리는 중"));
  CHECK(subscribers(context, "cmd_vel") == 1);
  robot.publish("cmd_vel", twist(0.25));
  CHECK(draw_until(drive, [&] { return drive.last().find("이 App의 마지막") != std::string::npos || drive.last().find("이 App 의 마지막") != std::string::npos; }));
  CHECK(drive.shows("● 이 App"));
  CHECK(drive.shows("1개"));
  CHECK(drive.shows("\"linear\": {"));
  CHECK(drive.shows("\"x\": 0.25"));
  {
    AsRobot pak(9201, "pak");
    robot.publish("cmd_vel", twist(0.75));
  }
  CHECK(draw_until(drive, [&] { return drive.last().find("● pak") != std::string::npos; }));  // 가장 최근에 보낸 로봇
  CHECK(drive.shows("○ 이 App"));
  CHECK(drive.shows("― pak 의 마지막 메시지 ―"));
  CHECK(drive.shows("\"x\": 0.75"));
  std::this_thread::sleep_for(core::TopicProbe::kSampleEvery + 20ms);  // 잴 차례가 오게 (로봇마다 초당 10 번)
  app.robots().set_focus("");  // ★ 없음 = 가장 최근에 보낸 App (pak 이 붙으며 ★ 이 됐다)
  robot.publish("cmd_vel", twist(0.125));
  CHECK(draw_until(drive, [&] { return drive.last().find("\"x\": 0.125") != std::string::npos; }));
  app.robots().set_focus("pak");
  CHECK(drive.shows("― pak 의 마지막 메시지 ―"));  // 보는 로봇 것
  drive.press("esc");
  CHECK(!drive.shows("메인 › 토픽"));
  CHECK(subscribers(context, "cmd_vel") == 0);  // 화면을 닫으면 구독도 끝
}

TEST(tui_topics_no_codec_and_no_json_states) {
  srf_engine::net::register_topic_type<topics_test::NoJson>(
      231, [](srf_engine::net::RpcWriter& w, const topics_test::NoJson& m) { w.u32(static_cast<std::uint32_t>(m.value)); },
      [](srf_engine::net::RpcReader& r, topics_test::NoJson& m) {
        m.value = static_cast<int>(r.u32());
        return true;
      });
  srf_engine::Context context;
  context.topics().publish("a_no_codec", topics_test::NoCodec{1});
  context.topics().publish("b_no_json", topics_test::NoJson{2});
  tui::App app(context, {.title = "t"});
  app.install(std::make_unique<features::TopicsTuiPlugin>("t"));
  tui::TuiDriver drive(app, 120, 40);
  drive.press("t");
  CHECK(drive.shows("a_no_codec  topics_test/NoCodec"));
  drive.press("1").press("enter");
  CHECK(drive.shows("코덱이 없어 받을 수 없습니다"));
  drive.press("2").press("enter");
  CHECK(drive.shows("b_no_json ●"));
  context.topics().publish("b_no_json", topics_test::NoJson{3});
  CHECK(draw_until(drive, [&] { return drive.last().find("JSON 변환이 없습니다") != std::string::npos; }));
  CHECK(drive.shows("4 B"));
}

TEST(tui_topics_left_section_opens_topic_in_main) {
  srf_engine::Context context;
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  robot.publish("cmd_vel", twist(0.5));
  tui::App app(context, {.title = "t"});
  app.install(std::make_unique<features::TopicsTuiPlugin>("t"));
  tui::TuiDriver drive(app, 160, 40);
  CHECK(draw_until(drive, [&] { return drive.last().find("○ cmd_vel - · Twist") != std::string::npos; }));  // 왼쪽 칸 Topics (구독 안 함 = 빈도 -)
  CHECK(drive.shows("▾ Topics"));
  drive.press("shift+tab").press("shift+tab");  // 오른쪽 → 가운데 → 왼쪽
  CHECK(app.window().focus() == tui::Window::Focus::Left);
  drive.press("down").press("enter");  // 첫 토픽 → 토픽 탭 + 가운데 큰 보기
  CHECK(drive.shows("메인 › 토픽"));
  CHECK(draw_until(drive, [&] { return subscribers(context, "cmd_vel") == 1; }));
  CHECK(drive.shows("cmd_vel ●"));
  CHECK(app.window().view() == &app.window().page());  // 가운데 = 토픽 내용
  for (int i = 0; i < 3 && app.window().focus() != tui::Window::Focus::Left; ++i) drive.press("shift+tab");
  drive.press("up").press("enter");  // 머리 줄에서 Enter = 접기 (기억)
  CHECK(drive.shows("▸ Topics"));
  CHECK(!drive.shows("cmd_vel - · Twist"));
}

TEST(tui_topics_left_section_space_subscribes_and_shows_hz) {
  srf_engine::Context context;
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  robot.publish("cmd_vel", twist(0.5));
  tui::App app(context, {.title = "t"});
  app.install(std::make_unique<features::TopicsTuiPlugin>("t"));
  tui::TuiDriver drive(app, 160, 40);
  CHECK(draw_until(drive, [&] { return drive.last().find("○ cmd_vel - · Twist") != std::string::npos; }));
  drive.press("shift+tab").press("shift+tab").press("down").press("space");  // 첫 토픽에서 Space = 구독 켜기
  CHECK(draw_until(drive, [&] { return subscribers(context, "cmd_vel") == 1; }));
  for (int i = 0; i < 5; ++i) {
    robot.publish("cmd_vel", twist(0.5));
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }
  CHECK(draw_until(drive, [&] { return drive.last().find("● cmd_vel ") != std::string::npos && drive.last().find("Hz · Twist") != std::string::npos; }));
  CHECK(!drive.shows("메인 › 토픽"));  // Space 는 열지 않는다
  drive.press("space");  // 다시 Space = 끄기
  CHECK(draw_until(drive, [&] { return subscribers(context, "cmd_vel") == 0; }));
  CHECK(drive.shows("○ cmd_vel - · Twist"));
}
