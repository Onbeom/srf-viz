#include "srf_viz/core/models/log/log_buffer.hpp"

#include <utility>

namespace srf_viz::core {

void LogBuffer::push(LogEntry entry) {
  if (capacity_ == 0) return;
  entries_.push_back(std::move(entry));
  while (entries_.size() > capacity_) entries_.pop_front();
}

}  // namespace srf_viz::core
