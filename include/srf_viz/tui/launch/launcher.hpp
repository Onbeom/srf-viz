#pragma once
// 터미널 viz 실행 (Facade): 옵션 → peer 네트워크 (로봇 여러 대) → 엔진 App → tui::App → 플러그인 설치 → 화면.
// 프로젝트 main 은 PluginRegistry 에 자기 플러그인을 더해 넘기기만 하면 된다.
#include <utility>

#include "srf_viz/tui/launch/launch_options.hpp"
#include "srf_viz/tui/plugin_registry.hpp"

namespace srf_viz::tui {

class Launcher {
 public:
  Launcher(LaunchOptions options, PluginRegistry registry) : options_(std::move(options)), registry_(std::move(registry)) {}
  // 화면이 닫힐 때까지. 0 = 정상
  int run();

 private:
  LaunchOptions options_;
  PluginRegistry registry_;
};

}  // namespace srf_viz::tui
