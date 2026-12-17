# Teleop (Qt 도크 · 터미널 탭 · 웹 패널): 키보드 · 버튼으로 cmd_vel_teleop (Twist) 을 낸다.
# 각 화면의 소스를 srf-viz 코어 플러그인 묶음에 넣는다, 그래서 register_*_plugins 의 "teleop" 으로 켠다.

if(TARGET srf_viz_qt_plugins)
  target_sources(srf_viz_qt_plugins PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/qt/teleop_qt_plugin.cpp
                                            ${CMAKE_CURRENT_SOURCE_DIR}/qt/teleop_qt_plugin.hpp)
  target_include_directories(srf_viz_qt_plugins PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/qt>)
endif()

if(TARGET srf_viz_tui_plugins)
  target_sources(srf_viz_tui_plugins PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tui/teleop_tui_plugin.cpp)
endif()

if(TARGET srf_viz_web_core)
  target_sources(srf_viz_web_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/web/teleop_web_plugin.cpp)
  target_include_directories(srf_viz_web_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/web>)
  target_compile_definitions(srf_viz_web_core PRIVATE SRF_VIZ_TELEOP_WWW="${CMAKE_CURRENT_SOURCE_DIR}/web/www")
  install(DIRECTORY web/www/ DESTINATION share/srf/viz-web)  # 설치본은 코어 www 와 한 폴더
endif()
