#include "features/apps/tui/app_item.hpp"

#include "srf_viz/core/models/apps/apps_format.hpp"
#include "srf_viz/core/params.hpp"
#include "srf_viz/core/presentation/ui_port.hpp"
#include "srf_viz/core/robots.hpp"
#include "srf_viz/tui/window.hpp"

namespace srf_viz::features {

using core::AppsFormat;

namespace {
constexpr double kSlowRttMs = 100.0;
}

std::string app_row(const core::AppCard& card, bool target) {
  return std::string(card.stale ? "○ " : "● ") + card.label() + " · " + AppsFormat::age(card.age_sec) + (target ? " ◀ 대상" : "");
}

void open_app(const core::AppCard& card, core::Robots& robots, tui::Window& window, core::UiPort& ui) {
  const auto detail = [&window, id = card.id, label = card.label()] {
    window.navigate("apps.detail", core::Params().set("id", id).set("label", label));
  };
  ui.select(card.label(), {"★ 기준으로 (대상에도 넣는다)", "지도에서 보기 (★ 기준 + 지도)", "토픽 · 서비스 (상세)"},
            [&robots, &window, &ui, detail, name = card.app, label = card.label()](std::optional<std::size_t> picked) {
              if (!picked) return;
              if (*picked == 2) return detail();
              robots.set_focus(name);
              ui.toast("★ 기준: " + label);
              if (*picked == 1) {
                window.home();
                window.navigate("map");
              }
            });
}

ftxui::Element AppItem::render(const tui::RenderContext& context) {
  ftxui::Element e = MenuItem::render(context);
  return card_.stale && !context.selected ? e | ftxui::dim : e;
}

tui::Lines AppItem::card_lines() const {
  const auto& c = card_;
  std::string meta = c.listen > 0 ? "받음 :" + std::to_string(c.listen) : std::string("받지 않음");
  if (!c.servers.empty()) {
    meta += " · 붙는 곳";
    for (const auto& s : c.servers) meta += " " + s;
  }
  meta += c.token ? " · 토큰" : " · 토큰 없음";
  meta += " · v" + std::to_string(c.protocol);
  tui::Lines lines = {{c.label() + (target_ ? "  ◀ 대상" : ""), core::Tone::Accent, true},
                      {meta},
                      {"마지막 수신 " + AppsFormat::age(c.age_sec) + (c.stale ? " — 안 들림" : ""), c.stale ? core::Tone::Error : core::Tone::Dim},
                      {""},
                      {"연결 (" + std::to_string(c.links.size()) + ")", core::Tone::Normal, true}};
  if (c.links.empty()) lines.push_back({"  연결 없음", core::Tone::Dim});
  for (const auto& l : c.links) {
    std::string row = std::string(l.dir == "out" ? "  → " : "  ← ") + core::app_label(l.app, l.id) + "  " + AppsFormat::rtt(l.rtt_ms);
    const std::string rtt_spark = AppsFormat::spark(l.rtt_history);
    if (!rtt_spark.empty()) row += " " + rtt_spark;
    row += "  ↑" + AppsFormat::bytes(l.tx_rate) + "/s ↓" + AppsFormat::bytes(l.rx_rate) + "/s";
    const std::string rate_spark = AppsFormat::spark(l.rate_history);
    if (!rate_spark.empty()) row += " " + rate_spark;
    row += "  큐 " + std::to_string(l.queued) + " (" + AppsFormat::bytes(l.queued_bytes) + ")  버림 " + std::to_string(l.dropped);
    const bool bad = l.rtt_ms >= kSlowRttMs || l.dropping;
    lines.push_back({row, c.stale ? core::Tone::Dim : bad ? core::Tone::Error : core::Tone::Normal});
  }
  lines.push_back({""});
  lines.push_back({"Enter = ★ 기준으로 · 지도에서 보기 · 토픽 · 서비스 (다른 App 과 겹치면 !)", core::Tone::Dim});
  return lines;
}

}  // namespace srf_viz::features
