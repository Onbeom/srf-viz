#pragma once
// 글 · 칸의 뜻 (세 화면이 각자 색으로 바꾼다).
namespace srf_viz::core {

enum class Tone {
  Normal,
  Dim,     // 덜 중요 · 비활성
  Good,    // 정상 · 성공
  Info,    // 알림
  Warn,    // 주의
  Error,   // 실패 · 위험
  Accent,  // 강조 (제목 · 고른 것)
};

}  // namespace srf_viz::core
