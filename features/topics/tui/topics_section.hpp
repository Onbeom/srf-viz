#pragma once
// 왼쪽 칸 "Topics" 묶음 (웹 viz 의 Topics 패널): 토픽마다 한 줄 "● scan 10Hz · LaserScan". Enter = 그 토픽 내용 (경로 "topics", name),
// Space = 빈도를 보려고 구독 켜고 끄기 (● 켬). 빈도는 구독 중인 것만, 아니면 "-" — core::TopicsModel.
#include "srf_viz/core/models/topics/topics_model.hpp"
#include "srf_viz/tui/panels/section.hpp"

namespace srf_viz::tui {
class Window;
}

namespace srf_viz::features {

class TopicsSection final : public tui::Section {
 public:
  TopicsSection(core::Store& store, tui::Window& window) : Section("topics", "Topics"), model_(store), window_(window) {}
  [[nodiscard]] tui::Lines rows() override;
  void activate(std::size_t row) override;
  bool toggle(std::size_t row) override;
  void tick() override;

 private:
  core::TopicsModel model_;
  tui::Window& window_;
  bool first_tick_ = true;
};

}  // namespace srf_viz::features
