#pragma once
// 명령줄 → LaunchOptions (Parser). 잘못된 값은 이유와 함께 실패.
#include <optional>
#include <string>

#include "srf_viz/tui/launch/launch_options.hpp"

namespace srf_viz::tui {

class CommandLine {
 public:
  struct Result {
    LaunchOptions options;
    bool help = false;
    std::string error;  // 비면 성공
  };
  [[nodiscard]] static Result parse(int argc, const char* const* argv);
  [[nodiscard]] static std::string usage(const std::string& program);
};

}  // namespace srf_viz::tui
