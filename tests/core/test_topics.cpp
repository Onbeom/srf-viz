// 토픽 모델 단위 시험: PrettyJson · TopicCatalog · TopicProbe (형식 없는 구독 · 로봇별) · TopicsModel (하나만 구독).
#include <chrono>
#include <cstdint>
#include <string>
#include <thread>

#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/net/origin.hpp"
#include "srf_engine/node.hpp"
#include "srf_viz/core/models/topics/pretty_json.hpp"
#include "srf_viz/core/models/topics/topics_model.hpp"
#include "srf_viz/core/queue_dispatcher.hpp"
#include "srf_viz/core/store.hpp"
#include "support/check.hpp"

using namespace srf_viz::core;
using namespace std::chrono_literals;

namespace {

template <class Pred>
bool pump_until(QueueDispatcher& dispatcher, Pred pred, std::chrono::milliseconds limit = 2000ms) {
  const auto end = std::chrono::steady_clock::now() + limit;
  while (std::chrono::steady_clock::now() < end) {
    dispatcher.drain();
    if (pred()) return true;
    std::this_thread::sleep_for(2ms);
  }
  dispatcher.drain();
  return pred();
}

// 이 스레드의 발행을 다른 App (로봇) 이 보낸 것처럼 (peer 에서 받은 것과 같은 길)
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

}  // namespace

TEST(pretty_json_indents_and_keeps_flat_arrays_inline) {
  const auto lines = PrettyJson::lines(R"({"a":1,"s":"x{,}\"y","v":[1,2,3],"o":{"b":[{"c":true}],"e":{},"f":[]}})");
  const std::vector<std::string> want = {
      "{",
      R"(  "a": 1,)",
      R"(  "s": "x{,}\"y",)",
      R"(  "v": [1, 2, 3],)",
      R"(  "o": {)",
      R"(    "b": [)",
      "      {",
      R"(        "c": true)",
      "      }",
      "    ],",
      R"(    "e": {},)",
      R"(    "f": [])",
      "  }",
      "}",
  };
  CHECK(lines == want);
  CHECK(PrettyJson::lines(R"({"a":1,"b":2,"c":3})", 2).size() == 2);
  CHECK(PrettyJson::lines("[\"a]\",\"b\"]") == std::vector<std::string>{"[\"a]\", \"b\"]"});
}

TEST(topic_catalog_lists_published_topics_and_refreshes_on_period) {
  srf_engine::Context context;
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  auto unused = robot.subscribe<srf_engine::msgs::Twist>("only_subscribed", [](const srf_engine::msgs::Twist&) {});
  robot.publish("cmd_vel", twist(1));
  TopicCatalog catalog(context);
  int changed = 0;
  Connection c = catalog.changed.connect([&] { ++changed; });
  const auto t0 = TopicCatalog::Clock::now();
  catalog.tick(t0);
  CHECK(changed == 1);
  CHECK(catalog.find("cmd_vel") != nullptr && catalog.find("cmd_vel")->type == "geometry_msgs/Twist");
  CHECK(catalog.find("only_subscribed") == nullptr);  // 발행된 적 없는 통로는 토픽이 아니다
  robot.publish("odom_x", twist(2));
  catalog.tick(t0 + 1s);
  CHECK(catalog.find("odom_x") == nullptr);  // 아직 kPeriod 전
  catalog.tick(t0 + 2s);
  CHECK(catalog.find("odom_x") != nullptr && changed == 2);
  catalog.tick(t0 + 4s);
  CHECK(changed == 2);  // 그대로면 알리지 않는다
  CHECK(catalog.entries().front().name == "cmd_vel");
}

TEST(topic_probe_counts_per_robot_and_follows_focus) {
  srf_engine::Context context;
  QueueDispatcher dispatcher;
  Robots robots(context, dispatcher);
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  auto probe = TopicProbe::open(context, dispatcher, robots, "cmd_vel", "geometry_msgs/Twist");
  CHECK(probe->decodable() && probe->has_json() && probe->error().empty());
  int changed = 0;
  Connection c = probe->changed.connect([&] { ++changed; });
  robot.publish("cmd_vel", twist(1));
  {
    AsRobot pak(9001, "pak");
    robot.publish("cmd_vel", twist(2));
    robot.publish("cmd_vel", twist(3));
  }
  CHECK(pump_until(dispatcher, [&] { return probe->count() == 3; }));
  CHECK(changed >= 1 && changed <= 3);  // 몰아서
  CHECK(probe->robots() == (std::vector<std::string>{"", "pak"}));
  CHECK(robots.names() == (std::vector<std::string>{"pak"}) && robots.focus() == "pak");  // 무엇이든 낸 App 은 App (구분 없음) — 첫 App 이 ★
  const auto pak = probe->sample_from("pak");
  CHECK(pak && pak->count == 2 && pak->bytes > 0);
  CHECK(pak && pak->json.find("\"linear\"") != std::string::npos);
  CHECK(probe->shown_robot() == std::optional<std::string>("pak"));  // 가장 최근
  robots.set_focus("");
  robot.publish("cmd_vel", twist(4));
  CHECK(pump_until(dispatcher, [&] { return probe->count() == 4; }));
  CHECK(probe->shown_robot() == std::optional<std::string>(""));
  robots.set_focus("pak");
  CHECK(probe->shown_robot() == std::optional<std::string>("pak"));
  robots.set_focus("pa23");
  CHECK(!probe->shown_robot());  // 보는 로봇이 안 보냈다
  probe->stop();
  robot.publish("cmd_vel", twist(5));
  std::this_thread::sleep_for(30ms);
  dispatcher.drain();
  CHECK(probe->count() == 4);
}

TEST(topic_probe_without_codec_does_not_subscribe) {
  srf_engine::Context context;
  QueueDispatcher dispatcher;
  Robots robots(context, dispatcher);
  auto probe = TopicProbe::open(context, dispatcher, robots, "weird", "nobody/Knows");
  CHECK(!probe->decodable() && !probe->has_json());
  CHECK(probe->robots().empty());
}

TEST(topics_model_subscribes_only_the_chosen_topic) {
  srf_engine::Context context;
  QueueDispatcher dispatcher;
  Robots robots(context, dispatcher);
  Store store(context, dispatcher, robots);
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  robot.publish("a", twist(1));
  robot.publish("b", twist(1));
  TopicsModel model(store);
  CHECK(model.catalog().entries().size() >= 2);
  const auto subscribers = [&](const std::string& name) {
    for (const auto& info : context.topics().topic_info()) {
      if (info.topic == name) return info.subscribers;
    }
    return std::size_t{0};
  };
  model.watch("nope");
  CHECK(model.probe() == nullptr);
  model.watch("a");
  CHECK(model.watching() == "a" && subscribers("a") == 1 && subscribers("b") == 0);
  model.watch("b");
  CHECK(model.watching() == "b" && subscribers("a") == 0 && subscribers("b") == 1);
  robot.publish("b", twist(2));
  CHECK(pump_until(dispatcher, [&] { return model.probe()->count() == 1; }));
  model.unwatch();
  CHECK(model.probe() == nullptr && subscribers("b") == 0);
}

TEST(topics_model_toggle_subscribes_and_reports_hz) {
  srf_engine::Context context;
  QueueDispatcher dispatcher;
  Robots robots(context, dispatcher);
  Store store(context, dispatcher, robots);
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  robot.publish("a", twist(1));
  robot.publish("b", twist(1));
  TopicsModel model(store);
  CHECK(!model.hz("a") && !model.subscribed("a"));  // 구독 안 한 토픽은 빈도를 모른다
  CHECK(!model.toggle_subscribed("nope"));
  CHECK(model.toggle_subscribed("a") && model.subscribed("a"));
  for (int i = 0; i < 5; ++i) {
    robot.publish("a", twist(1));
    std::this_thread::sleep_for(10ms);
  }
  CHECK(pump_until(dispatcher, [&] { return model.hz("a").value_or(0) > 0.0; }));
  store.topic<srf_engine::msgs::Twist>("b");  // Store 가 받는 토픽도 빈도가 있다 (0 이라도)
  CHECK(model.hz("b").has_value());
  CHECK(!model.toggle_subscribed("a") && !model.subscribed("a") && !model.hz("a"));
}
