// apps: srf/apps 를 낸 App 마다 한 줄 + 그 아래 연결 (왕복 지연 · 속도 · 큐 · 버림 · 1 분 추이) — 웹 · Qt Apps 와 같다.
// ↑↓/jk 로 고르고 Enter 로 오른쪽에 srf/apps/<id> (토픽 · 구독 · 서비스, 겹침 !) 를 펼친다 (다시 Enter: 닫기, 펼친 동안 5 초마다 다시 받는다).
// 안 들리는 App 은 흐리게 멈춰 있다 60 초에 사라진다.
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <future>
#include <memory>

#include "apps_view.hpp"
#include "srf_viz/tui/plugins.hpp"

namespace srf_viz::tui {

namespace {

class AppsTab final : public ftxui::ComponentBase {
 public:
  explicit AppsTab(TuiHost& host) : view_(std::make_unique<AppsView>(host.node())) {}
  ~AppsTab() override {
    if (pending_.valid()) pending_.wait();  // 부르는 중이던 것이 끝나야 view_ 를 지운다
  }

  bool Focusable() const override { return true; }

  bool OnEvent(ftxui::Event event) override {
    if (event == ftxui::Event::ArrowDown || event == ftxui::Event::Character('j')) {
      ++selected_;
      return true;
    }
    if (event == ftxui::Event::ArrowUp || event == ftxui::Event::Character('k')) {
      selected_ = std::max(0, selected_ - 1);
      return true;
    }
    if (event == ftxui::Event::Return && !selected_id_.empty()) {
      open_ = open_ == selected_id_ ? std::string() : selected_id_;
      detail_ = {};
      fetched_ = {};
      return true;
    }
    return false;
  }

  ftxui::Element OnRender() override {
    using namespace ftxui;
    const auto now = std::chrono::steady_clock::now();
    if (pending_.valid() && pending_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) detail_ = pending_.get();
    if (!open_.empty() && !pending_.valid() && now - fetched_ > std::chrono::seconds(5)) {  // 펼친 동안 5 초마다
      fetched_ = now;
      pending_ = std::async(std::launch::async, [view = view_.get(), id = open_] { return view->detail(id); });
    }

    const auto cards = view_->snapshot();
    const int count = static_cast<int>(cards.size());
    selected_ = count == 0 ? 0 : std::min(selected_, count - 1);
    selected_id_ = count == 0 ? std::string() : cards[static_cast<std::size_t>(selected_)].id;
    int stale = 0;
    for (const auto& card : cards) stale += card.stale ? 1 : 0;

    Elements rows;
    for (int i = 0; i < count; ++i) {
      const auto& card = cards[static_cast<std::size_t>(i)];
      char heard[48];
      if (card.age_sec < 1.0) {
        std::snprintf(heard, sizeof(heard), "방금");
      } else {
        std::snprintf(heard, sizeof(heard), card.age_sec < 10.0 ? "%.1f초 전" : "%.0f초 전", card.age_sec);
      }
      std::string meta = card.listen ? "받음 :" + std::to_string(card.listen) : "받지 않음";
      for (std::size_t s = 0; s < card.servers.size(); ++s) meta += (s == 0 ? " · 붙는 곳 " : ", ") + card.servers[s];
      meta += card.token ? " · 토큰" : " · 토큰 없음";
      Element head = hbox({
          text(card.stale ? " ○ " : " ● ") | color(card.stale ? Color(Color::GrayDark) : Color(Color::Green)),
          text(app_label(card.app, card.id) + " ") | bold,
          text(heard) | color(card.stale ? Color(Color::Red) : Color(Color::GrayLight)),
          text("  " + meta) | dim,
      });
      if (card.id == open_) head = hbox({head, text("  ▶") | color(Color::Cyan)});
      if (i == selected_) head = head | inverted | focus;
      Elements block{head};
      for (const auto& link : card.links) {
        Element line = hbox({
            text(std::string("     ") + (link.dir == "out" ? "→ " : "← ") + app_label(link.app, link.id)) | size(WIDTH, GREATER_THAN, 44),
            text(" " + rtt_text(link.rtt_ms)) | size(WIDTH, EQUAL, 9) | color(link.rtt_ms >= 100.0 ? Color(Color::Red) : Color(Color::Default)),
            text(" " + spark(link.rtt_history)) | color(Color::Yellow) | size(WIDTH, EQUAL, 32),
            text(" ↑" + human_bytes(link.tx_rate) + "/s ↓" + human_bytes(link.rx_rate) + "/s") | size(WIDTH, EQUAL, 22),
            text(" 큐 " + std::to_string(link.queued) + " 버림 " + std::to_string(link.dropped)) |
                color(link.dropping ? Color(Color::Red) : Color(Color::Default)),
        });
        block.push_back(line | dim);
      }
      if (card.links.empty()) block.push_back(text("     연결 없음") | dim);
      Element element = vbox(std::move(block));
      if (card.stale) element = element | dim;  // 흐리게 멈춰 있다
      rows.push_back(element);
    }
    if (rows.empty()) rows.push_back(text(" srf/apps 를 아직 못 들었다 (2 초마다 온다 · 옛 srf-engine 은 내지 않는다)") | dim);

    std::string summary = " App " + std::to_string(count) + "개";
    if (stale) summary += " · 안 들림 " + std::to_string(stale);
    summary += " · ↑↓/jk 고르기 · Enter 토픽 · 서비스 펼치기";
    Element list = vbox(std::move(rows)) | yframe | flex;
    if (open_.empty()) return vbox({text(summary) | dim, separator(), list});

    Elements details;
    if (detail_.error.empty() && detail_.publishes.empty() && detail_.services.empty()) {
      details.push_back(text(" 불러오는 중…") | dim);
    } else if (!detail_.error.empty()) {
      details.push_back(text(" " + detail_.error) | color(Color::Red));
    } else {
      const auto section = [&](const std::string& title, const std::vector<std::string>& items,
                               const std::map<std::string, std::vector<std::string>>& shared) {
        details.push_back(text(" " + title + " (" + std::to_string(items.size()) + ")") | bold);
        for (const auto& name : items) {
          const auto found = shared.find(name);
          if (found == shared.end()) {
            details.push_back(text("  " + name));
          } else {
            std::string who;
            for (const auto& other : found->second) who += (who.empty() ? "" : ", ") + other;
            details.push_back(text("  ! " + name + " — " + who + " 도") | color(Color::Yellow));
          }
        }
      };
      section("내는 토픽", detail_.publishes, detail_.shared_topics);
      section("구독", detail_.subscribes, {});
      section("서비스", detail_.services, detail_.shared_services);
    }
    return vbox({
        text(summary) | dim,
        separator(),
        hbox({list, separator(), vbox(std::move(details)) | yframe | size(WIDTH, GREATER_THAN, 40) | flex}) | flex,
    });
  }

 private:
  std::unique_ptr<AppsView> view_;
  int selected_ = 0;
  std::string selected_id_;
  std::string open_;  // 펼친 App id
  AppDetail detail_;
  std::future<AppDetail> pending_;
  std::chrono::steady_clock::time_point fetched_{};
};

class AppsPlugin final : public TuiPlugin {
 public:
  AppsPlugin() : TuiPlugin({"apps", "Apps"}) {}
  void initialize(TuiHost& host) override { host.add_tab("Apps", std::make_shared<AppsTab>(host)); }
};

}  // namespace

std::unique_ptr<ITuiPlugin> make_apps_plugin() { return std::make_unique<AppsPlugin>(); }

}  // namespace srf_viz::tui
