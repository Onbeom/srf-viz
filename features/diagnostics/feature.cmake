# 진단: core 모델 (로봇별 diagnostics · agg · toplevel) + 화면별 부분. 최상위 CMakeLists 가 include 한다 (목록에 더하기만).
list(APPEND SRF_VIZ_CORE_FEATURE_SOURCES
  src/core/models/diagnostics/raw_diagnostics.cpp
  src/core/models/diagnostics/aggregated_diagnostics.cpp
  src/core/models/diagnostics/robot_diagnostics.cpp
  src/core/models/diagnostics/diagnostics_model.cpp)
list(APPEND SRF_VIZ_CORE_FEATURE_TESTS tests/core/test_diagnostics.cpp)
list(APPEND SRF_VIZ_TUI_FEATURE_SOURCES
  features/diagnostics/tui/diagnostic_item.cpp
  features/diagnostics/tui/diagnostics_page.cpp
  features/diagnostics/tui/diag_state.cpp
  features/diagnostics/tui/diagnostics_plugin.cpp)
list(APPEND SRF_VIZ_TUI_FEATURE_TESTS tests/tui/test_diagnostics.cpp)
