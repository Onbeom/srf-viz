// Qt 뷰어 순수 논리 시험: 토픽 창 글 (echo_text) · VizModel 토픽 구독 끄기 / 켜기 · 가운데 보기 탭 닫기 / "+ ▾" 다시 열기 (offscreen).
#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QSettings>
#include <QTabBar>
#include <QTabWidget>
#include <QToolButton>

#include <chrono>
#include <cstdlib>
#include <string>
#include <thread>
#include <tuple>

#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/net/origin.hpp"
#include "srf_engine/node.hpp"
#include "srf_viz/qt/topic_echo.hpp"
#include "srf_viz/qt/viz_model.hpp"
#include "srf_viz/qt/viz_window.hpp"
#include "apps_view.hpp"
#include "support/check.hpp"

using srf_viz::qt::echo_text;
using srf_viz::qt::kEchoNoLimit;

TEST(echo_missing_and_undecodable) {
  CHECK(echo_text(std::nullopt).find("아직 받은 메시지 없음") != std::string::npos);
  CHECK(echo_text(std::string("{}"), false).find("풀지 못한다") != std::string::npos);
}

TEST(echo_indents_and_keeps_key_order) {
  CHECK(echo_text(std::string(R"({"b":1,"a":[true,null],"c":{}})")) ==
        "{\n  \"b\": 1,\n  \"a\": [\n    true,\n    null\n  ],\n  \"c\": {}\n}");
}

TEST(echo_shortens_floats_and_long_arrays_on_screen_only) {
  std::string array = "[";
  for (int i = 0; i < 40; ++i) array += (i ? "," : "") + std::to_string(i);
  array += "]";
  const std::string json = R"({"x":0.123456789,"v":)" + array + "}";
  const std::string screen = echo_text(json);
  CHECK(screen.find("0.123457") != std::string::npos);
  CHECK(screen.find("\"… 모두 40 개\"") != std::string::npos);
  CHECK(screen.find("\n    32") == std::string::npos);  // 33 번째부터는 안 보인다
  const std::string copy = echo_text(json, true, kEchoNoLimit);
  CHECK(copy.find("0.123456789") != std::string::npos);
  CHECK(copy.find("39") != std::string::npos);
  CHECK(copy.find("모두") == std::string::npos);
}

TEST(echo_unwraps_string_json_and_cuts_long_text) {
  const std::string text = echo_text(std::string(R"({"data":"{\"mode\":\"slam\",\"n\":2}"})"));
  CHECK(text == "{\n  \"data\": {\n    \"mode\": \"slam\",\n    \"n\": 2\n  }\n}");
  CHECK(echo_text(std::string(R"({"data":"not json"})")) == "{\n  \"data\": \"not json\"\n}");
  const std::string cut = echo_text(std::string(R"({"data":"0123456789"})"), true, 8);
  CHECK(cut.rfind("{\n  \"dat", 0) == 0);
  CHECK(cut.find("자 중 앞부분") != std::string::npos);
}

namespace {
template <class Pred>
bool wait_for(Pred pred) {
  for (int i = 0; i < 200; ++i) {
    if (pred()) return true;
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  return pred();
}
std::uint64_t count_of(const srf_viz::qt::VizModel& model, const std::string& topic) {
  for (const auto& row : model.topic_rows()) {
    if (row.topic == topic) return row.count;
  }
  return 0;
}
}  // namespace

TEST(model_muted_core_topic_drops_messages) {
  srf_engine::Context context;
  srf_viz::qt::VizModel model(context);
  srf_engine::Node node(context, "pub");
  const auto send = [&](const char* text) {
    srf_engine::msgs::String message;
    message.data = text;
    node.publish("goal_status", message, srf_engine::QOS_LATCHED);
  };
  send("a");
  CHECK(wait_for([&] { return model.goal_status() && model.goal_status()->data == "a"; }));
  model.set_topic_subscribed("goal_status", false);
  bool off = false;
  for (const auto& row : model.topic_rows()) off = off || (row.topic == "goal_status" && !row.subscribed);
  CHECK(off);
  const auto before = count_of(model, "goal_status");
  send("b");
  std::this_thread::sleep_for(std::chrono::milliseconds(60));
  CHECK(model.goal_status()->data == "a");
  CHECK(count_of(model, "goal_status") == before);
  model.set_topic_subscribed("goal_status", true);
  send("c");
  CHECK(wait_for([&] { return model.goal_status()->data == "c"; }));
  node.shutdown();
}

TEST(model_keeps_last_values_per_robot_and_restores_on_focus) {
  srf_engine::Context context;
  srf_viz::qt::VizModel model(context);
  srf_engine::Node node(context, "pub");
  srf_engine::net::detail::remember_app(101, "a");
  srf_engine::net::detail::remember_app(102, "b");
  const auto send = [&](std::uint64_t from, double x) {  // 그 로봇이 피어로 보낸 것처럼 (receiving_origin)
    srf_engine::net::detail::receiving_origin() = from;
    srf_engine::msgs::Path plan;
    plan.header.frame_id = "map";
    plan.poses.resize(1);
    plan.poses[0].pose.position.x = x;
    node.publish("plan", plan, srf_engine::QOS_LATCHED);
    srf_engine::msgs::TFMessage tf;
    for (const auto& [parent, child, tx] : {std::tuple{"map", "odom", 1.0}, {"odom", "base_footprint", x}}) {
      srf_engine::msgs::TransformStamped stamped;
      stamped.header.frame_id = parent;
      stamped.child_frame_id = child;
      stamped.transform.translation.x = tx;
      stamped.transform.rotation.w = 1.0;
      tf.transforms.push_back(stamped);
    }
    node.publish("tf", tf, srf_engine::QOS_TF);
    srf_engine::net::detail::receiving_origin() = 0;
  };
  model.set_focus_robot("a");
  model.set_targeted("b", true);  // 그리는 것은 헤더 대상 (★ a + b)
  send(101, 2.0);
  send(102, 5.0);
  CHECK(wait_for([&] { return model.robot_snapshots().size() == 2 && model.plan(); }));
  CHECK(model.plan()->poses[0].pose.position.x == 2.0);  // 보는 로봇 것만
  model.set_focus_robot("b");  // latched 경로를 다시 기다리지 않고 b 의 마지막 값으로
  CHECK(model.plan() && model.plan()->poses[0].pose.position.x == 5.0);
  bool chained = false;
  for (const auto& robot : model.robot_snapshots()) {
    if (robot.name == "b") chained = robot.base && robot.base->translation.x == 6.0 && robot.plan;  // map→odom 1 + odom→base 5
  }
  CHECK(chained);
  node.shutdown();
}

// 모든 목록의 꼴 "이름(id6)" (보낸 App 의 id 를 메시지에서 안다) · Apps 탭 모델: 다시 켠 App 의 옛 id 는 새 id 에 합친다
TEST(model_app_label_and_apps_view_merges_restarted_app) {
  srf_engine::Context context;
  srf_viz::qt::VizModel model(context);
  srf_engine::Node node(context, "pub");
  srf_engine::net::detail::remember_app(0x00f7d6c3aaaaaaaaULL, "pak");
  CHECK(model.app_label("pak") == "pak");  // 아직 아무것도 못 들었다
  srf_engine::net::detail::receiving_origin() = 0x00f7d6c3aaaaaaaaULL;
  node.publish("tf", srf_engine::msgs::TFMessage{}, srf_engine::QOS_TF);
  srf_engine::net::detail::receiving_origin() = 0;
  CHECK(wait_for([&] { return model.app_label("pak") == "pak(00f7d6)"; }));
  CHECK(srf_viz::app_label("probe", "") == "probe" && srf_viz::app_label("viz", "0123456789abcdef") == "viz(012345)");

  srf_viz::AppsView view(node);
  const auto report = [&](const std::string& app, const std::string& id) {
    node.publish("srf/apps", srf_engine::msgs::String{R"({"app":")" + app + R"(","id":")" + id + R"(","links":[]})"});
  };
  report("pak", "aaaaaaaaaaaaaaaa");
  report("probe", "bbbbbbbbbbbbbbbb");
  CHECK(wait_for([&] { return view.snapshot().size() == 2; }));
  const auto old_heard = std::chrono::steady_clock::now();
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  const auto new_heard = std::chrono::steady_clock::now();
  report("pak", "cccccccccccccccc");  // pak 을 다시 켰다
  CHECK(wait_for([&] { return view.snapshot().size() == 3; }));
  const auto at = new_heard + std::chrono::milliseconds(4990);  // 새 pak 은 아직 들리고 옛 것은 멈췄다
  CHECK(at - old_heard > std::chrono::seconds(5));
  const auto cards = view.snapshot(at);
  CHECK(cards.size() == 2 && cards[0].id == "cccccccccccccccc" && cards[1].app == "probe" && cards[1].stale);
  node.shutdown();
}

TEST(window_view_tabs_close_and_reopen) {
  setenv("XDG_CONFIG_HOME", "/tmp/srf_viz_qt_tests_config", 1);  // 사용자 QSettings (~/.config/srf/viz.conf) 를 건드리지 않게
  setenv("QT_QPA_PLATFORM", "offscreen", 0);
  QSettings("srf", "viz").remove("closed_views");
  int argc = 1;
  char name[] = "srf_viz_qt_tests";
  char* argv[] = {name};
  QApplication app(argc, argv);
  const auto menu_titles = [](QToolButton* add) {
    emit add->menu()->aboutToShow();
    QStringList out;
    for (auto* action : add->menu()->actions()) out << (action->isEnabled() ? action->text() : "-");
    return out;
  };
  {
    srf_engine::Context context;
    srf_viz::qt::VizWindow window(context);
    auto* tabs = window.findChild<QTabWidget*>("view-panel");
    auto* add = window.findChild<QToolButton*>("viewAdd");
    CHECK(tabs != nullptr && add != nullptr);
    window.add_tab(new QWidget(), "Apps");  // 플러그인 탭도 × (가운데 보기는 모두 닫을 수 있다)
    CHECK(tabs->count() == 3 && tabs->tabText(0) == "3D" && tabs->tabText(1) == "Map");
    CHECK(tabs->tabBar()->tabButton(1, QTabBar::RightSide) != nullptr && tabs->tabBar()->tabButton(2, QTabBar::RightSide) != nullptr);
    CHECK(menu_titles(add) == QStringList({"-"}));  // 모두 열려 있다
    emit tabs->tabCloseRequested(0);  // 3D 닫기 → "+ ▾" 에 · 기억
    CHECK(tabs->count() == 2 && tabs->tabText(0) == "Map");
    CHECK(QSettings("srf", "viz").value("closed_views").toStringList() == QStringList({"3D"}));
    CHECK(menu_titles(add) == QStringList({"3D"}));
    add->menu()->actions().front()->trigger();  // 다시 열면 제자리 (맨 앞) 에, 보인다
    CHECK(tabs->count() == 3 && tabs->tabText(0) == "3D" && tabs->currentIndex() == 0);
    CHECK(tabs->tabBar()->tabButton(0, QTabBar::RightSide) != nullptr);
    CHECK(QSettings("srf", "viz").value("closed_views").toStringList().isEmpty());
    emit tabs->tabCloseRequested(1);  // Map 닫은 채 끝낸다
  }
  {
    srf_engine::Context context;  // 다음 실행 (노드 이름이 겹치지 않게 새 Context)
    srf_viz::qt::VizWindow window(context);  // 다음 실행: Map 은 닫힌 채 시작
    auto* tabs = window.findChild<QTabWidget*>("view-panel");
    CHECK(tabs->count() == 1 && tabs->tabText(0) == "3D");
    CHECK(menu_titles(window.findChild<QToolButton*>("viewAdd")) == QStringList({"Map"}));
  }
  QSettings("srf", "viz").remove("closed_views");
}
