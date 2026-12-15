# 진단 패널 (Qt · 터미널 · 웹). 각 화면의 소스를 srf-viz 코어 플러그인 묶음에 넣는다
# (srf_viz::qt_plugins · srf_viz::tui_plugins · srf_viz::web), 그래서 register_core_*_plugins 의 "diagnostics" 로 켠다.
# Qt · 터미널 패널이 같이 쓰는 모델: srf_viz::diagnostics (diagnostics_view.hpp)
add_library(srf_viz_diagnostics STATIC diagnostics_view.cpp diagnostics_view.hpp)
add_library(srf_viz::diagnostics ALIAS srf_viz_diagnostics)
target_include_directories(srf_viz_diagnostics PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}> $<INSTALL_INTERFACE:include/srf_viz/plugins/diagnostics>)
target_link_libraries(srf_viz_diagnostics PUBLIC srf_engine::srf_engine)
target_compile_options(srf_viz_diagnostics PRIVATE -Wall -Wextra -Wpedantic)
install(TARGETS srf_viz_diagnostics ARCHIVE DESTINATION lib)
install(FILES diagnostics_view.hpp DESTINATION include/srf_viz/plugins/diagnostics)

if(TARGET srf_viz_qt_plugins)
  target_sources(srf_viz_qt_plugins PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/qt/diagnostics_qt_plugin.cpp
                                            ${CMAKE_CURRENT_SOURCE_DIR}/qt/diagnostics_qt_plugin.hpp)
  target_include_directories(srf_viz_qt_plugins PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/qt>)
  target_link_libraries(srf_viz_qt_plugins PUBLIC srf_viz::diagnostics)
endif()

if(TARGET srf_viz_tui_plugins)
  target_sources(srf_viz_tui_plugins PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tui/diagnostics_tui_plugin.cpp)
  target_link_libraries(srf_viz_tui_plugins PUBLIC srf_viz::diagnostics)
endif()

if(TARGET srf_viz_web_core)
  target_sources(srf_viz_web_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/web/diagnostics_web_plugin.cpp)
  target_include_directories(srf_viz_web_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/web>)
  target_compile_definitions(srf_viz_web_core PRIVATE SRF_VIZ_DIAGNOSTICS_WWW="${CMAKE_CURRENT_SOURCE_DIR}/web/www")
  install(DIRECTORY web/www/ DESTINATION share/srf/viz-web)  # 설치본은 코어 www 와 한 폴더
endif()
