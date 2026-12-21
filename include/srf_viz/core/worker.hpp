#pragma once
// 막히는 일 (서비스 호출 · 파일) 을 도는 작업 스레드 묶음. 떼어 둔 스레드는 없다: 소멸자가 도는 일을 기다리고,
// 아직 시작 못 한 일은 버린다 (그 일의 Task 는 "취소됨" 으로 끝난다 — Task 쪽이 처리).
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace srf_viz::core {

class Worker {
 public:
  explicit Worker(std::size_t threads = 2);
  ~Worker();
  Worker(const Worker&) = delete;
  Worker& operator=(const Worker&) = delete;

  // false = 이미 멈추는 중 (일을 받지 않았다)
  bool submit(std::function<void()> job);
  [[nodiscard]] std::size_t pending() const;

 private:
  void loop();

  mutable std::mutex mutex_;
  std::condition_variable wake_;
  std::deque<std::function<void()>> jobs_;
  bool stopping_ = false;
  std::vector<std::thread> threads_;
};

}  // namespace srf_viz::core
