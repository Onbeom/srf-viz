#pragma once
// 토픽 메시지를 하나도 놓치지 않고 모아 두는 우편함 (Mailbox). 구독 스레드가 넣고 화면 스레드가 drain() 으로 꺼낸다.
// TopicSlot 의 changed 는 몰아서 한 번이라 latest() 만 보면 사이에 온 메시지를 놓친다 — 진단 (노드마다 따로 낸다) · 로그처럼 다 봐야 할 때.
//   inbox_(store.topic<msgs::DiagnosticArray>("diagnostics")), changed_(inbox_.slot().changed.connect([this] { for (auto& l : inbox_.drain()) ...; }))
#include <cstddef>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "srf_viz/core/connection.hpp"
#include "srf_viz/core/topic_slot.hpp"

namespace srf_viz::core {

template <class T>
class TopicInbox {
 public:
  struct Letter {
    std::string origin;  // 보낸 App ("" = 이 App 안)
    std::shared_ptr<const T> message;
  };
  // 화면이 오래 꺼내지 않아도 끝없이 쌓이지 않게 — 넘치면 오래된 것부터 버린다
  static constexpr std::size_t kCapacity = 2000;

  // capacity: 넘치면 오래된 것부터 버린다 (기본 kCapacity)
  explicit TopicInbox(TopicSlot<T>& slot, std::size_t capacity = kCapacity) : slot_(slot), state_(std::make_shared<State>()) {
    tap_ = slot.tap([state = state_, capacity](const std::string& origin, const std::shared_ptr<const T>& message) {
      std::lock_guard<std::mutex> lock(state->mutex);
      state->letters.push_back({origin, message});
      if (state->letters.size() > capacity) {
        state->letters.pop_front();
        ++state->dropped;
      }
    });
  }
  TopicInbox(const TopicInbox&) = delete;
  TopicInbox& operator=(const TopicInbox&) = delete;

  // 화면 스레드에서. 온 순서대로
  [[nodiscard]] std::vector<Letter> drain() {
    std::lock_guard<std::mutex> lock(state_->mutex);
    std::vector<Letter> out(std::make_move_iterator(state_->letters.begin()), std::make_move_iterator(state_->letters.end()));
    state_->letters.clear();
    return out;
  }
  [[nodiscard]] std::size_t dropped() const {
    std::lock_guard<std::mutex> lock(state_->mutex);
    return state_->dropped;
  }
  // 새 편지가 오면 changed (몰아서 한 번)
  [[nodiscard]] TopicSlot<T>& slot() { return slot_; }

 private:
  struct State {
    std::mutex mutex;
    std::deque<Letter> letters;  // mutex
    std::size_t dropped = 0;     // mutex
  };
  TopicSlot<T>& slot_;
  std::shared_ptr<State> state_;
  Connection tap_;  // 마지막에 — 먼저 끊긴다
};

}  // namespace srf_viz::core
