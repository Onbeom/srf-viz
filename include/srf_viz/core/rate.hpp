#pragma once
// 토픽 수신 빈도: 최근 2 초 안의 수신 시각으로 Hz, 마지막 수신 뒤 지난 시간.
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>

namespace srf_viz::core {

class Rate {
 public:
  using Clock = std::chrono::steady_clock;
  static constexpr std::chrono::milliseconds kWindow{2000};
  static constexpr std::size_t kKeep = 400;

  void tick(Clock::time_point now = Clock::now()) {
    ++count_;
    times_.push_back(now);
    while (times_.size() > kKeep || (!times_.empty() && now - times_.front() > kWindow)) times_.pop_front();
  }

  [[nodiscard]] double hz(Clock::time_point now = Clock::now()) const {
    std::size_t first = 0;
    while (first < times_.size() && now - times_[first] > kWindow) ++first;
    const std::size_t n = times_.size() - first;
    if (n < 2) return 0.0;
    // 마지막 수신이 아니라 지금까지로 잰다: 몇 µs 안에 몰려 온 묶음 (로그 · 시작 때 latched) 이 수십만 Hz 로 보이지 않게
    const double span = std::chrono::duration<double>(std::max(now, times_.back()) - times_[first]).count();
    return span > 0.0 ? static_cast<double>(n - 1) / span : 0.0;
  }

  // 마지막 수신부터 [s]. 받은 적 없으면 nullopt
  [[nodiscard]] std::optional<double> age(Clock::time_point now = Clock::now()) const {
    if (times_.empty()) return std::nullopt;  // tick 은 늘 마지막 시각을 남기므로 비었으면 받은 적이 없다
    return std::chrono::duration<double>(now - times_.back()).count();
  }

  [[nodiscard]] std::uint64_t count() const { return count_; }

 private:
  std::deque<Clock::time_point> times_;
  std::uint64_t count_ = 0;
};

}  // namespace srf_viz::core
