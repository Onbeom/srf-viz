# 드론 Teleop (웹 패널): 일반 teleop (plugins/teleop) 의 패널에 옆 · 위아래를 더한다 — 바퀴 로봇은 "teleop", 나는 로봇은 "teleop_drone" 을 고른다.
# shortcut: 웹만 있다 (Qt · 터미널 뷰어에는 없다), 그 뷰어로 드론을 몰 일이 생기면 qt/ · tui/ 를 더한다.
if(TARGET srf_viz_web_core)
  target_sources(srf_viz_web_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/web/teleop_drone_web_plugin.cpp)
  target_include_directories(srf_viz_web_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/web>)
  target_compile_definitions(srf_viz_web_core PRIVATE SRF_VIZ_TELEOP_DRONE_WWW="${CMAKE_CURRENT_SOURCE_DIR}/web/www")
  install(DIRECTORY web/www/ DESTINATION share/srf/viz-web)  # 설치본은 코어 www 와 한 폴더
endif()
