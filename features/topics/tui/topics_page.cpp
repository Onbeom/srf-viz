#include "features/topics/tui/topics_page.hpp"

#include <cstdio>
#include <string>

#include "srf_viz/core/models/topics/pretty_json.hpp"
#include "srf_viz/core/robots.hpp"
#include "srf_viz/core/store.hpp"
#include "srf_viz/tui/menus/action_item.hpp"
#include "srf_viz/tui/menus/info_item.hpp"

namespace srf_viz::features {

namespace {
constexpr std::size_t kJsonLines = 400;
constexpr double kFreshSec = 2.0;

std::string human_bytes(std::size_t bytes) {
  char text[32];
  if (bytes >= 1'000'000) std::snprintf(text, sizeof(text), "%.1f MB", static_cast<double>(bytes) / 1e6);
  else if (bytes >= 1'000) std::snprintf(text, sizeof(text), "%.1f KB", static_cast<double>(bytes) / 1e3);
  else std::snprintf(text, sizeof(text), "%zu B", bytes);
  return text;
}
}  // namespace

TopicsPage::TopicsPage(core::Store& store, core::Robots& robots, std::string watch)
    : Menu("토픽", Place::Main),
      model_(store),
      robots_(robots),
      pending_watch_(std::move(watch)),
      catalog_changed_(model_.catalog().changed.connect([this] { dirty_ = true; })) {
  rebuild();
}

void TopicsPage::tick() {
  model_.tick();
  if (dirty_) rebuild();
}

void TopicsPage::rebuild() {
  dirty_ = false;
  if (!pending_watch_.empty() && model_.catalog().find(pending_watch_) != nullptr) {
    model_.watch(pending_watch_);  // 왼쪽 Topics 에서 고른 토픽 (목록에 들어온 뒤에)
    pending_watch_.clear();
  }
  clear_items();
  const auto& entries = model_.catalog().entries();
  if (entries.empty()) {
    add<tui::InfoItem>("토픽이 없습니다");
    return;
  }
  const std::string watching = model_.watching();
  for (std::size_t i = 0; i < entries.size(); ++i) {
    const std::string name = entries[i].name;
    add<tui::ActionItem>(std::to_string(i + 1), [this, name] { return name + (model_.watching() == name ? " ●" : ""); },
                         [this, name] { model_.watch(name); });
    if (name == watching) menu().focus_index(i);  // 목록이 바뀌어도 고른 줄에 머문다
  }
}

tui::Lines TopicsPage::center_lines() {
  const core::TopicProbe* probe = model_.probe();
  return probe == nullptr ? overview() : detail(*probe);
}

tui::Lines TopicsPage::overview() const {
  const auto& entries = model_.catalog().entries();
  if (entries.empty()) return {{"토픽이 없습니다 — 로봇에 연결됐는지 확인", core::Tone::Dim}};
  tui::Lines lines = {{"토픽 " + std::to_string(entries.size()) + "개 — 번호 · Enter 로 고르면 그 토픽 하나만 구독합니다", core::Tone::Accent, true},
                      {""}};
  for (const auto& entry : entries) {
    lines.push_back({entry.name + "  " + (entry.type.empty() ? "?" : entry.type) + (entry.remote ? "  · 원격" : "")});
  }
  return lines;
}

tui::Lines TopicsPage::detail(const core::TopicProbe& probe) const {
  tui::Lines lines = {{probe.name(), core::Tone::Accent, true}, {probe.type().empty() ? "형식 모름" : probe.type(), core::Tone::Dim}, {""}};
  if (!probe.error().empty()) {
    lines.push_back({"구독 실패: " + probe.error(), core::Tone::Error});
    return lines;
  }
  if (!probe.decodable()) {
    lines.push_back({"이 형식은 코덱이 없어 받을 수 없습니다 (register_topic_type 으로 등록)", core::Tone::Warn});
    return lines;
  }
  const auto robots = probe.robots();
  if (robots.empty()) {
    lines.push_back({"메시지를 기다리는 중…", core::Tone::Dim});
    return lines;
  }
  const auto shown = probe.shown_robot();
  for (const auto& robot : robots) {
    const auto sample = probe.sample_from(robot);
    if (!sample) continue;
    char stats[96];
    std::snprintf(stats, sizeof(stats), "  %.1f Hz · %s · %llu개", sample->hz, human_bytes(sample->bytes).c_str(),
                  static_cast<unsigned long long>(sample->count));
    const bool fresh = sample->age && *sample->age < kFreshSec;
    lines.push_back({std::string(shown == robot ? "● " : "○ ") + robots_.label(robot) + stats, fresh ? core::Tone::Good : core::Tone::Dim,
                     shown == robot});
  }
  lines.push_back({""});
  if (!probe.has_json()) {
    lines.push_back({"(이 형식은 JSON 변환이 없습니다 — 빈도 · 크기만)", core::Tone::Dim});
    return lines;
  }
  if (!shown) {
    lines.push_back({"보는 로봇 " + robots_.label(robots_.focus()) + " 은 이 토픽을 아직 보내지 않았습니다", core::Tone::Warn});
    return lines;
  }
  const auto sample = probe.sample_from(*shown);
  lines.push_back({"― " + robots_.label(*shown) + " 의 마지막 메시지 ―", core::Tone::Dim});
  for (auto& row : core::PrettyJson::lines(sample ? sample->json : std::string(), kJsonLines)) lines.push_back({std::move(row)});
  return lines;
}

}  // namespace srf_viz::features
