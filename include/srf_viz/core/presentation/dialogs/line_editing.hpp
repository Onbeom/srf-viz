#pragma once
// 한 줄 글 고치기 규칙 (입력창 · 폼의 글 칸이 같이 쓴다): Backspace = UTF-8 한 글자 지우기 · Ctrl+U = 비우기 · 글자 키 = 붙이기.
#include <string>

#include "srf_viz/core/key.hpp"

namespace srf_viz::core {

// UTF-8 한 글자 (이어지는 바이트까지) 를 끝에서 지운다
void erase_last_glyph(std::string& text);
// 글 고치기 키면 text 를 고치고 true, 아니면 그대로 false
bool edit_line(std::string& text, const Key& key);

}  // namespace srf_viz::core
