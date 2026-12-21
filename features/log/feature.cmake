# 로그 보기: rosout 최근 1000 줄 · 수준 거르기 · 로봇별 출처 · 상태바 경고 칸. core 모델 + 화면별 부분.
list(APPEND SRF_VIZ_CORE_FEATURE_SOURCES
  src/core/models/log/log_buffer.cpp
  src/core/models/log/log_filter.cpp
  src/core/models/log/log_model.cpp)
list(APPEND SRF_VIZ_CORE_FEATURE_TESTS tests/core/test_log.cpp)
list(APPEND SRF_VIZ_TUI_FEATURE_SOURCES
  features/log/tui/log_page.cpp
  features/log/tui/log_alert_state.cpp
  features/log/tui/log_plugin.cpp)
list(APPEND SRF_VIZ_TUI_FEATURE_TESTS tests/tui/test_log.cpp)
