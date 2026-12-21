# Apps (붙은 App · 왕복 지연 · 속도 · 토픽/서비스 겹침): core 모델 + 화면별 부분. 최상위 CMakeLists 가 include 한다 (목록에 더하기만).
list(APPEND SRF_VIZ_CORE_FEATURE_SOURCES
  src/core/models/apps/app_card.cpp
  src/core/models/apps/link_history.cpp
  src/core/models/apps/app_detail.cpp
  src/core/models/apps/apps_format.cpp
  src/core/models/apps/apps_model.cpp)
list(APPEND SRF_VIZ_CORE_FEATURE_TESTS tests/core/test_apps.cpp)
list(APPEND SRF_VIZ_TUI_FEATURE_SOURCES
  features/apps/tui/app_item.cpp
  features/apps/tui/apps_page.cpp
  features/apps/tui/app_detail_page.cpp
  features/apps/tui/apps_plugin.cpp
  features/apps/tui/apps_section.cpp)
list(APPEND SRF_VIZ_TUI_FEATURE_TESTS tests/tui/test_apps.cpp)
