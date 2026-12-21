#pragma once
// 토픽 화면의 모델 (Facade): 목록 (TopicCatalog) + 고른 토픽 하나만 구독 (TopicProbe). 고르기를 바꾸면 앞 구독은 끊는다
// (모든 토픽을 구독하지 않는다 — 카메라 · 지도 같은 큰 토픽이 링크를 채우지 않게). 모델이 사라지면 구독도 끝난다 (RAII).
#include <map>
#include <memory>
#include <optional>
#include <string>

#include "srf_viz/core/connection.hpp"
#include "srf_viz/core/models/topics/topic_catalog.hpp"
#include "srf_viz/core/models/topics/topic_probe.hpp"
#include "srf_viz/core/signal.hpp"

namespace srf_viz::core {

class Store;

class TopicsModel {
 public:
  explicit TopicsModel(Store& store);
  ~TopicsModel();
  TopicsModel(const TopicsModel&) = delete;
  TopicsModel& operator=(const TopicsModel&) = delete;

  [[nodiscard]] TopicCatalog& catalog() { return catalog_; }
  [[nodiscard]] const TopicCatalog& catalog() const { return catalog_; }
  // 화면 스레드에서 자주 (목록 다시 보기)
  void tick() { catalog_.tick(); }

  // 목록에 있는 토픽 하나를 고른다 (없는 이름이면 아무것도 안 함)
  void watch(const std::string& name);
  void unwatch();
  [[nodiscard]] std::string watching() const { return probe_ ? probe_->name() : std::string(); }
  [[nodiscard]] const TopicProbe* probe() const { return probe_.get(); }

  // 빈도를 보려고 켠 토픽 (왼쪽 목록 Space · 웹의 체크) — 모델이 사는 동안 기억. 켜졌으면 true
  bool toggle_subscribed(const std::string& name);
  [[nodiscard]] bool subscribed(const std::string& name) const { return subscribed_.count(name) != 0; }
  // 받는 빈도 [Hz] — 구독 중인 토픽 (켠 것 · 고른 것 · Store 가 받는 것) 만, 아니면 nullopt (모두 구독하지 않는다)
  [[nodiscard]] std::optional<double> hz(const std::string& name) const;

  // 고른 토픽이 바뀜 · 고른 토픽에 새 값 (몰아서)
  Signal<> changed;

 private:
  Store& store_;
  TopicCatalog catalog_;
  std::shared_ptr<TopicProbe> probe_;
  Connection probe_changed_;
  std::map<std::string, std::shared_ptr<TopicProbe>> subscribed_;
};

}  // namespace srf_viz::core
