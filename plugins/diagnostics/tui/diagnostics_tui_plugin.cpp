// diagnostics: 전체 상태(diagnostics_toplevel_state)와 항목 목록 (diagnostics_agg, 없으면 diagnostics 를 직접 모은 것).
// ↑↓ 또는 j/k 로 고르면 오른쪽에 그 항목의 값(노드면 발행·구독·서비스·액션·파라미터)이 나온다.
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include <algorithm>
#include <memory>

#include "diagnostics_view.hpp"
#include "srf_viz/tui/plugins.hpp"

namespace srf_viz::tui {

namespace {

ftxui::Color level_color(int level) {
  switch (level) {
    case 0:
      return ftxui::Color::Green;
    case 1:
      return ftxui::Color::Yellow;
    case 2:
      return ftxui::Color::Red;
    default:
      return ftxui::Color::GrayDark;
  }
}

class DiagnosticsTab final : public ftxui::ComponentBase {
 public:
  explicit DiagnosticsTab(TuiHost& host) : view_(std::make_unique<DiagnosticsView>(host.node())) {}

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
    return false;
  }

  ftxui::Element OnRender() override {
    using namespace ftxui;
    const DiagnosticsSnapshot snapshot = view_->snapshot();
    const int count = static_cast<int>(snapshot.rows.size());
    selected_ = count == 0 ? 0 : std::min(selected_, count - 1);

    Element header = text(" 전체 상태 대기 (diagnostic_aggregator 없음) ") | dim;
    if (snapshot.toplevel) {
      header = hbox({text(" 전체 "), text(std::string(diagnostic_level_name(snapshot.toplevel->level)) + " ") | bold |
                                          color(level_color(snapshot.toplevel->level))});
    }
    const std::string source = snapshot.aggregated ? "diagnostics_agg" : "diagnostics (직접 모음)";

    Elements rows;
    for (int i = 0; i < count; ++i) {
      const auto& row = snapshot.rows[static_cast<std::size_t>(i)];
      Element line = hbox({
          text(std::string(static_cast<std::size_t>(row.depth) * 2 + 1, ' ')),
          text(std::string(diagnostic_level_name(row.level))) | color(level_color(row.level)) | size(WIDTH, EQUAL, 6),
          text(row.name + " ") | (row.depth == 0 && snapshot.aggregated ? bold : nothing),
          text(row.message) | dim | flex,
      });
      if (i == selected_) line = line | inverted | focus;
      rows.push_back(line);
    }
    if (rows.empty()) rows.push_back(text(" diagnostics 가 아직 없다") | dim);

    Elements details;
    if (count > 0) {
      const auto& row = snapshot.rows[static_cast<std::size_t>(selected_)];
      details.push_back(text(" " + row.name) | bold);
      if (!row.hardware_id.empty()) details.push_back(text(" hardware_id: " + row.hardware_id) | dim);
      details.push_back(separator());
      for (const auto& value : row.values) {
        details.push_back(hbox({text(" " + value.key + " ") | color(Color::Cyan), text(value.value) | flex}));
      }
      if (row.values.empty()) details.push_back(text(" 값 없음") | dim);
    }

    return vbox({
        hbox({header, text("· " + source + " · ↑↓/jk 로 고르기") | dim}),
        separator(),
        hbox({
            vbox(std::move(rows)) | yframe | flex,
            separator(),
            vbox(std::move(details)) | yframe | size(WIDTH, GREATER_THAN, 40) | flex,
        }) | flex,
    });
  }

 private:
  std::unique_ptr<DiagnosticsView> view_;
  int selected_ = 0;
};

class DiagnosticsPlugin final : public TuiPlugin {
 public:
  DiagnosticsPlugin() : TuiPlugin({"diagnostics", "진단"}) {}
  void initialize(TuiHost& host) override { host.add_tab("진단", std::make_shared<DiagnosticsTab>(host)); }
};

}  // namespace

std::unique_ptr<ITuiPlugin> make_diagnostics_plugin() { return std::make_unique<DiagnosticsPlugin>(); }

}  // namespace srf_viz::tui
