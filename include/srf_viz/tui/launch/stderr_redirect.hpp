#pragma once
// stderr 를 파일로 돌리는 동안 (RAII): 엔진 콘솔 로그가 터미널 화면을 깨지 않게. 사라지면 되돌린다.
#include <string>

namespace srf_viz::tui {

class StderrRedirect {
 public:
  explicit StderrRedirect(std::string path);
  ~StderrRedirect();
  StderrRedirect(const StderrRedirect&) = delete;
  StderrRedirect& operator=(const StderrRedirect&) = delete;
  [[nodiscard]] const std::string& path() const { return path_; }

 private:
  std::string path_;
  int saved_ = -1;
};

}  // namespace srf_viz::tui
