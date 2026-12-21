#pragma once
// 연결마다 최근 kKeep 번 (2 초 × 30 = 1 분) 의 rtt · 속도 · 버림 기록. 연결 하나는 붙인 쪽 ("out") 보고로만 기록하고
// 받은 쪽 ("in") 카드도 같은 기록을 보인다. 열쇠 = "붙인 App id|받은 App id".
#include <cstddef>
#include <deque>
#include <map>
#include <string>

#include "srf_viz/core/models/apps/app_card.hpp"

namespace srf_viz::core {

class LinkHistory {
 public:
  static constexpr std::size_t kKeep = 30;

  // 새 보고 하나 (보고마다 한 번)
  void record(const AppCard& card);
  // 카드의 링크들에 기록 · dropping 을 채운다
  void fill(AppCard& card) const;
  // 잊힌 App 이 낀 기록을 지운다
  void forget(const std::string& id);

 private:
  struct Sample {
    double rtt;
    double rate;
    long long dropped;
  };
  std::map<std::string, std::deque<Sample>> samples_;
};

}  // namespace srf_viz::core
