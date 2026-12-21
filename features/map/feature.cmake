# 지도 보기: 기본 겹침 묶음 (core) + 지도 화면. 최상위 CMakeLists 가 include 한다.
list(APPEND SRF_VIZ_CORE_FEATURE_SOURCES src/core/models/map/map_layer_set.cpp)
list(APPEND SRF_VIZ_TUI_FEATURE_SOURCES
  features/map/tui/displays_section.cpp
  features/map/tui/map_page.cpp
  features/map/tui/map_plugin.cpp)
list(APPEND SRF_VIZ_TUI_FEATURE_TESTS tests/tui/test_map.cpp)
