# 드론 Teleop (웹 패널): 일반 teleop 과 같은 패널 (옆 U/O · 위아래 I/K 는 이제 기본 teleop 에도 있다) 에 속도 한계만 1.0 m/s 로 올린다.
# Qt · 터미널 뷰어는 기본 teleop 하나로 드론도 몬다 (바퀴 로봇은 twist 의 linear.y · z 를 무시한다).
if(TARGET srf_viz_web_core)
  target_sources(srf_viz_web_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/web/teleop_drone_web_plugin.cpp)
  target_include_directories(srf_viz_web_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/web>)
  target_compile_definitions(srf_viz_web_core PRIVATE SRF_VIZ_TELEOP_DRONE_WWW="${CMAKE_CURRENT_SOURCE_DIR}/web/www")
  install(DIRECTORY web/www/ DESTINATION share/srf/viz-web)  # 설치본은 코어 www 와 한 폴더
endif()
