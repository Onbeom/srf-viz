#pragma once
// 토픽 탭 (Menu): 오른쪽 = 토픽 목록 (번호 · Enter 로 고르기), 가운데 큰 보기 = 고른 토픽의 로봇별 빈도 · 크기 · 개수와 마지막 메시지 JSON.
// watch = 열자마자 고를 토픽 (왼쪽 Topics 묶음에서 Enter — 목록에 들어오면 고른다).
// 화면이 core::TopicsModel 을 가진다 — 화면을 닫으면 고른 토픽 구독도 끝난다. 목록이 바뀌면 항목을 다시 만든다 (Observer).
#include <string>

#include "srf_viz/core/connection.hpp"
#include "srf_viz/core/models/topics/topics_model.hpp"
#include "srf_viz/tui/menus/menu.hpp"

namespace srf_viz::core {
class Robots;
class Store;
}  // namespace srf_viz::core

namespace srf_viz::features {

class TopicsPage final : public tui::Menu {
 public:
  TopicsPage(core::Store& store, core::Robots& robots, std::string watch = {});
  [[nodiscard]] tui::Lines center_lines() override;
  void tick() override;

 private:
  void rebuild();
  [[nodiscard]] tui::Lines overview() const;
  [[nodiscard]] tui::Lines detail(const core::TopicProbe& probe) const;

  core::TopicsModel model_;
  core::Robots& robots_;
  std::string pending_watch_;
  bool dirty_ = true;
  core::Connection catalog_changed_;  // model_ 뒤에 — 먼저 끊긴다
};

}  // namespace srf_viz::features
