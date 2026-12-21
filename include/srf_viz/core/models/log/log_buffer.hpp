#pragma once
// 최근 로그 capacity 줄 (꽉 차면 오래된 줄부터 버리는 고리 버퍼). 화면 스레드에서만 쓴다.
#include <cstddef>
#include <deque>

#include "srf_viz/core/models/log/log_entry.hpp"

namespace srf_viz::core {

class LogBuffer {
 public:
  explicit LogBuffer(std::size_t capacity) : capacity_(capacity) {}

  void push(LogEntry entry);
  void clear() { entries_.clear(); }
  // 오래된 것부터
  [[nodiscard]] const std::deque<LogEntry>& entries() const { return entries_; }
  [[nodiscard]] std::size_t capacity() const { return capacity_; }

 private:
  std::size_t capacity_;
  std::deque<LogEntry> entries_;
};

}  // namespace srf_viz::core
