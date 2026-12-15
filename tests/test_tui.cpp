// TUI 코어 검사: JSON 들여쓰기, 플러그인 등록 순서, 인자 해석.
#include <cassert>
#include <cstdio>

#include <chrono>
#include <thread>

#include "srf_engine/context.hpp"
#include "diagnostics_view.hpp"
#include "srf_viz/tui/plugins.hpp"
#include "srf_viz/tui/viz_tui.hpp"

using namespace srf_viz::tui;

namespace {

// assert 는 Release(NDEBUG)에서 꺼지므로 진단 모델은 직접 확인한다
int diagnostics_view_failures() {
  int failures = 0;
  const auto expect = [&](bool ok, const char* what) {
    if (!ok) {
      std::printf("FAIL diagnostics_view: %s\n", what);
      ++failures;
    }
  };
  srf_engine::Context context;
  srf_engine::Node viewer(context, "viewer", {{"node_diagnostics_period", 0.0}});
  srf_viz::DiagnosticsView view(viewer);
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});

  srf_engine::msgs::DiagnosticArray raw;
  raw.status.push_back({1, "opencr: board", "battery low", "opencr", {{"voltage", "10.9"}}});
  raw.status.push_back({0, "node/talker", "publisher 1", "app", {}});
  robot.publish("diagnostics", raw);
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  auto snapshot = view.snapshot();
  expect(!snapshot.aggregated, "no aggregator -> raw");
  expect(snapshot.rows.size() == 2, "two raw rows");
  expect(!snapshot.toplevel, "no toplevel without aggregator");
  if (snapshot.rows.size() == 2) {
    expect(snapshot.rows[0].name == "node/talker" && snapshot.rows[1].name == "opencr: board", "raw rows sorted by name");
    expect(snapshot.rows[1].level == 1 && snapshot.rows[1].values.size() == 1, "raw row keeps level and values");
  }

  srf_engine::msgs::DiagnosticArray aggregated;
  aggregated.status.push_back({0, "/Nodes", "OK", "", {}});
  aggregated.status.push_back({0, "/Nodes/node/talker", "", "", {}});
  aggregated.status.push_back({1, "/Other", "Warning", "", {}});
  aggregated.status.push_back({1, "/Other/opencr: board", "battery low", "", {}});
  robot.publish("diagnostics_agg", aggregated);
  robot.publish("diagnostics_toplevel_state", srf_engine::msgs::DiagnosticStatus{1, "toplevel_state", "Warning", "", {}});
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  snapshot = view.snapshot();
  expect(snapshot.aggregated, "aggregator result is used");
  expect(snapshot.toplevel && snapshot.toplevel->level == 1, "toplevel level");
  expect(snapshot.rows.size() == 4, "four aggregated rows");
  if (snapshot.rows.size() == 4) {
    expect(snapshot.rows[0].depth == 0 && snapshot.rows[0].name == "Nodes", "group row");
    expect(snapshot.rows[1].depth == 1 && snapshot.rows[1].name == "node/talker", "child row without group prefix");
    expect(snapshot.rows[3].depth == 1 && snapshot.rows[3].name == "opencr: board", "second group child");
  }
  return failures;
}

}  // namespace

int main() {
  if (diagnostics_view_failures() != 0) return 1;
  const auto lines = pretty_json(R"({"a":1,"b":{"c":[1,2,3],"d":"x,]{"},"e":[{"f":2}],"g":{}})", 100);
  const std::vector<std::string> expected = {
      "{", "  \"a\": 1,", "  \"b\": {", "    \"c\": [1, 2, 3],", "    \"d\": \"x,]{\"", "  },",
      "  \"e\": [", "    {", "      \"f\": 2", "    }", "  ],", "  \"g\": {", "  }", "}"};
  if (lines != expected) {
    for (const auto& line : lines) std::printf("|%s|\n", line.c_str());
  }
  assert(lines == expected);
  assert(pretty_json(R"({"a":1,"b":2,"c":3})", 2).size() == 2);  // 줄 수 제한

  TuiPluginRegistry registry;
  register_tui_plugins(registry);
  assert((registry.ids() == std::vector<std::string>{"topics", "teleop", "log", "diagnostics"}));
  assert(registry.create("teleop")->info().id == "teleop");
  assert(registry.create("nope") == nullptr);

  VizTuiOptions options;
  bool help = false;
  std::string error;
  const char* argv[] = {"srf_viz_tui", "--robot", "10.0.0.5:9100", "--plugins", "log,topics", "--token", "t"};
  assert(parse_viz_tui_options(7, const_cast<char**>(argv), options, help, error));
  assert(options.robot_host == "10.0.0.5" && options.robot_port == 9100 && options.token == "t");
  assert((options.plugins == std::vector<std::string>{"log", "topics"}));
  const char* bad[] = {"srf_viz_tui", "--robot", "h:99999"};
  assert(!parse_viz_tui_options(3, const_cast<char**>(bad), options, help, error));

  std::printf("all tests passed (viz_tui)\n");
  return 0;
}
