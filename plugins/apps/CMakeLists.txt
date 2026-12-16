# Apps 탭 (웹): 붙은 App 들의 트리 · 연결마다 왕복 지연 · 속도 — srf-engine 의 srf/apps 토픽 · srf/apps/<id> 서비스.
# 코어 웹 플러그인 묶음 (srf_viz::web) 에 넣는다, 그래서 register_web_plugins 의 "apps" 로 켠다.
if(TARGET srf_viz_web_core)
  target_sources(srf_viz_web_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/web/apps_web_plugin.cpp)
  target_include_directories(srf_viz_web_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/web>)
  target_compile_definitions(srf_viz_web_core PRIVATE SRF_VIZ_APPS_WWW="${CMAKE_CURRENT_SOURCE_DIR}/web/www")
  install(DIRECTORY web/www/ DESTINATION share/srf/viz-web)  # 설치본은 코어 www 와 한 폴더
endif()
