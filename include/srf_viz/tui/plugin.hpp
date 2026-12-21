#pragma once
// TUI 플러그인: install(App&) 에서 메뉴 · 상태 칸 · 경로 · 지도 겹침을 더한다. App 만 안다 (Window 내부 X).
#include "srf_viz/core/presentation/plugin_info.hpp"

namespace srf_viz::tui {

class App;

using PluginInfo = core::PluginInfo;

class Plugin {
 public:
  virtual ~Plugin() = default;
  [[nodiscard]] virtual PluginInfo info() const = 0;
  virtual void install(App& app) = 0;
  // App 이 닫힐 때 (install 의 반대) — 기본은 할 일 없음
  virtual void uninstall() {}
};

}  // namespace srf_viz::tui
