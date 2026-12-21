#include "srf_viz/tui/terminal.hpp"

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>

#include <atomic>
#include <chrono>
#include <thread>

#include "srf_viz/tui/app.hpp"

namespace srf_viz::tui {

using ftxui::Event;

core::Key key_from_event(const Event& e) {
  struct Named {
    const Event* event;
    const char* name;
  };
  static const Named kNamed[] = {
      {&Event::ArrowUp, "up"},       {&Event::ArrowDown, "down"}, {&Event::ArrowLeft, "left"},   {&Event::ArrowRight, "right"},
      {&Event::Return, "enter"},     {&Event::Escape, "esc"},     {&Event::Tab, "tab"},          {&Event::TabReverse, "shift+tab"},
      {&Event::Backspace, "backspace"}, {&Event::Delete, "delete"}, {&Event::PageUp, "pgup"},    {&Event::PageDown, "pgdn"},
      {&Event::Home, "home"},        {&Event::End, "end"},        {&Event::CtrlU, "ctrl+u"},
      {&Event::CtrlW, "ctrl+w"},     {&Event::CtrlT, "ctrl+t"},
  };
  for (const auto& n : kNamed) {
    if (e == *n.event) return core::Key(n.name);
  }
  if (e.is_character()) {
    const std::string c = e.character();
    return core::Key(c == " " ? std::string("space") : c);
  }
  return core::Key();
}

int InteractiveTerminal::run(App& app) {
  auto screen = ftxui::ScreenInteractive::Fullscreen();
  app.dispatcher().set_wake([&screen] { screen.PostEvent(Event::Custom); });

  auto root = ftxui::Renderer([&] {
    app.tick();
    return app.window().render(screen.dimx(), screen.dimy());
  });
  root |= ftxui::CatchEvent([&](const Event& e) {
    if (e == Event::Custom) return true;  // 다시 그리기만
    const core::Key key = key_from_event(e);
    if (key.empty()) return false;
    app.window().on_key(key);
    if (app.window().quit_requested()) screen.Exit();
    return true;
  });

  // 키가 없어도 0.1 s 마다 다시 그린다 (상태바 · 지도 · 처리 중 창)
  std::atomic<bool> running{true};
  std::thread ticker([&] {
    while (running) {
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
      screen.PostEvent(Event::Custom);
    }
  });
  screen.Loop(root);
  running = false;
  ticker.join();
  app.dispatcher().set_wake({});
  return 0;
}

}  // namespace srf_viz::tui
