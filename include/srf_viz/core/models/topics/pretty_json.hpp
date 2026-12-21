#pragma once
// 한 줄 JSON 을 사람이 읽는 줄들로 (2 칸 들여쓰기 · 숫자 · 글만 든 짧은 배열은 한 줄). 세 화면의 토픽 내용 보기가 같이 쓴다.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace srf_viz::core {

class PrettyJson {
 public:
  static constexpr std::size_t kInlineArray = 240;  // 한 줄 배열이 이보다 길면 자르고 "…]"

  // max_lines 줄까지만 (큰 메시지에서도 가볍게)
  [[nodiscard]] static std::vector<std::string> lines(std::string_view json, std::size_t max_lines = 400);

 private:
  explicit PrettyJson(std::size_t max_lines) : max_lines_(max_lines) {}
  void run(std::string_view json);
  void newline();
  // open 의 따옴표와 짝인 닫는 따옴표 자리 (이스케이프를 건너뛴다)
  [[nodiscard]] static std::size_t string_end(std::string_view json, std::size_t open);
  // open 의 '[' 안에 '{' · '[' 가 없으면 짝 ']' 자리, 있으면 npos
  [[nodiscard]] static std::size_t flat_array_end(std::string_view json, std::size_t open);
  [[nodiscard]] static std::string inline_array(std::string_view items);

  std::size_t max_lines_;
  std::vector<std::string> out_;
  std::string line_;
  int depth_ = 0;
};

}  // namespace srf_viz::core
