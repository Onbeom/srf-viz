#include "srf_viz/core/models/apps/link_history.hpp"

namespace srf_viz::core {

void LinkHistory::record(const AppCard& card) {
  for (const auto& link : card.links) {
    if (link.dir != "out") continue;  // 연결마다 붙인 쪽 기록 하나만
    auto& list = samples_[card.id + "|" + link.id];
    list.push_back({link.rtt_ms, link.tx_rate + link.rx_rate, link.dropped});
    while (list.size() > kKeep) list.pop_front();
  }
}

void LinkHistory::fill(AppCard& card) const {
  for (auto& link : card.links) {
    const auto found = samples_.find(link.dir == "out" ? card.id + "|" + link.id : link.id + "|" + card.id);
    if (found == samples_.end() || found->second.empty()) continue;
    link.rtt_history.clear();
    link.rate_history.clear();
    for (const auto& s : found->second) {
      link.rtt_history.push_back(s.rtt);
      link.rate_history.push_back(s.rate);
    }
    link.dropping = found->second.back().dropped > found->second.front().dropped;
  }
}

void LinkHistory::forget(const std::string& id) {
  std::erase_if(samples_, [&](const auto& entry) {
    const auto& key = entry.first;
    const auto bar = key.find('|');
    return key.substr(0, bar) == id || key.substr(bar + 1) == id;
  });
}

}  // namespace srf_viz::core
