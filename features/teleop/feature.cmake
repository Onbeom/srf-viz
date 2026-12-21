# 텔레옵 (바퀴 · 드론): core 모델 + 화면별 부분. 최상위 CMakeLists 가 include 한다 (목록에 더하기만).
list(APPEND SRF_VIZ_CORE_FEATURE_SOURCES
  src/core/models/teleop/ground_profile.cpp
  src/core/models/teleop/drone_profile.cpp
  src/core/models/teleop/teleop_model.cpp
  src/core/models/teleop/teleop_sender.cpp
  src/core/models/teleop/teleop_channel.cpp
  src/core/models/teleop/teleop_dialog_model.cpp)
list(APPEND SRF_VIZ_CORE_FEATURE_TESTS tests/core/test_teleop.cpp)
list(APPEND SRF_VIZ_TUI_FEATURE_SOURCES
  features/teleop/tui/teleop_dialog.cpp
  features/teleop/tui/teleop_plugin.cpp)
list(APPEND SRF_VIZ_TUI_FEATURE_TESTS tests/tui/test_teleop.cpp)
