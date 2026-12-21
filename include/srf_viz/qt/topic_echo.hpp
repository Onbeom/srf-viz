#pragma once

#include <cstddef>
#include <limits>
#include <optional>
#include <string>

namespace srf_viz::qt {

// 토픽 창 "마지막 메시지" 글 (웹 topicEchoText 와 같은 규칙): json = topic codec 의 to_json 결과 (없으면 아직 못 받음).
// 2칸 들여쓰기, 키 순서 그대로. limit 이 있으면 (화면) 배열은 앞 32 개 + "… 모두 N 개", 소수는 유효숫자 6, limit 자 넘으면 자른다.
// String 토픽 하나뿐인 {"data": "<JSON>"} 은 안의 JSON 을 풀어 보인다. 풀 수 없는 글은 그대로.
inline constexpr std::size_t kEchoNoLimit = std::numeric_limits<std::size_t>::max();
[[nodiscard]] std::string echo_text(const std::optional<std::string>& json, bool decodable = true,
                                    std::size_t limit = 40000);

}  // namespace srf_viz::qt
