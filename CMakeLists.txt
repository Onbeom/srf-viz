cmake_minimum_required(VERSION 3.25)
project(srf_viz VERSION 0.0.1 LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
  include(CTest)
endif()

# srf engine: from the parent project, or a srf-engine checkout (default: next to srf-viz).
if(NOT TARGET srf_engine::srf_engine)
  set(SRF_ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../srf-engine" CACHE PATH "srf-engine checkout (fetched from GitHub when missing)")
  set(SRF_ENGINE_GIT_TAG "main" CACHE STRING "srf-engine branch or tag to fetch when there is no checkout")
  set(_srf_viz_tests ${SRF_BUILD_TESTS})
  set(SRF_BUILD_TESTS OFF)  # the engine's own tests belong to srf-engine
  set(SRF_BUILD_BENCH OFF)
  if(EXISTS "${SRF_ENGINE_DIR}/CMakeLists.txt")
    add_subdirectory(${SRF_ENGINE_DIR} srf_engine)
  else()  # not next to this repo: fetch it once on the first configure
    include(FetchContent)
    FetchContent_Declare(srf_engine GIT_REPOSITORY https://github.com/dooboostore-robotics/srf-engine.git GIT_TAG ${SRF_ENGINE_GIT_TAG} GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(srf_engine)
  endif()
  set(SRF_BUILD_TESTS ${_srf_viz_tests})
endif()

# srf_tf::srf_tf (TF buffer, listener, broadcasters): from the parent project, or a srf-tf checkout next to this repo.
if(NOT TARGET srf_tf::srf_tf)
  set(SRF_TF_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../srf-tf" CACHE PATH "srf-tf checkout (fetched from GitHub when missing)")
  if(EXISTS "${SRF_TF_DIR}/CMakeLists.txt")
    add_subdirectory(${SRF_TF_DIR} srf_tf_build)
  else()
    include(FetchContent)
    FetchContent_Declare(srf_tf GIT_REPOSITORY https://github.com/dooboostore-robotics/srf-tf.git GIT_TAG main GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(srf_tf)
  endif()
endif()

option(SRF_BUILD_VIZ "Build the Qt viewer (needs Qt6)" ON)
option(SRF_BUILD_VIZ_WEB "Build the web viewer gateway" ON)
option(SRF_BUILD_VIZ_TUI "Build the terminal viewer (FTXUI)" ON)
option(SRF_BUILD_TESTS "Build srf-viz tests" ${PROJECT_IS_TOP_LEVEL})

set(SRF_VIZ_INCLUDE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)

# ---------------------------------------------------------------------------
# Qt viewer (srf_viz::qt + built-in panels srf_viz::qt_plugins + srf_viz_app)
if(SRF_BUILD_VIZ)
  find_package(Qt6 6.4 QUIET COMPONENTS Core Gui Widgets)
  if(NOT Qt6_FOUND)
    message(STATUS "srf-viz: Qt6 not found — skipping the Qt viewer (install qt6-base-dev)")
  else()
    # Homebrew Qt 6.9's macOS config still links the removed AGL.framework; Qt itself does not use it.
    if(APPLE AND TARGET WrapOpenGL::WrapOpenGL)
      get_target_property(_srf_wrap_opengl_libs WrapOpenGL::WrapOpenGL INTERFACE_LINK_LIBRARIES)
      if(_srf_wrap_opengl_libs)
        list(FILTER _srf_wrap_opengl_libs EXCLUDE REGEX "AGL")
        set_target_properties(WrapOpenGL::WrapOpenGL PROPERTIES INTERFACE_LINK_LIBRARIES "${_srf_wrap_opengl_libs}")
      endif()
    endif()

    add_library(srf_viz_qt STATIC
      src/qt/viz_model.cpp
      src/qt/viz_window.cpp
      src/qt/viz.cpp
      src/qt/viz_cli.cpp
      src/qt/map_view.cpp
      src/qt/scene_view.cpp
      src/qt/key_bindings.cpp
      src/qt/costmap_color.cpp
      src/qt/viz_plugin.cpp
      include/srf_viz/qt/viz_model.hpp
      include/srf_viz/qt/viz_window.hpp
      include/srf_viz/qt/viz.hpp
      include/srf_viz/qt/viz_cli.hpp
      include/srf_viz/qt/map_view.hpp
      include/srf_viz/qt/scene_view.hpp
      include/srf_viz/qt/key_bindings.hpp
      include/srf_viz/qt/costmap_color.hpp
      include/srf_viz/qt/viz_plugin.hpp)
    add_library(srf_viz::qt ALIAS srf_viz_qt)
    set_target_properties(srf_viz_qt PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON)
    target_include_directories(srf_viz_qt PUBLIC ${SRF_VIZ_INCLUDE})
    target_link_libraries(srf_viz_qt PUBLIC srf_engine::srf_engine srf_tf::srf_tf Qt6::Core Qt6::Gui Qt6::Widgets)
    target_compile_options(srf_viz_qt PRIVATE -Wall -Wextra -Wpedantic)

    # Built-in panels, split out of VizWindow as plugins.
    add_library(srf_viz_qt_plugins STATIC
      src/qt/plugins/teleop_plugin.cpp
      src/qt/plugins/registry.cpp
      include/srf_viz/qt/plugins/registry.hpp
      include/srf_viz/qt/plugins/teleop_plugin.hpp)
    add_library(srf_viz::qt_plugins ALIAS srf_viz_qt_plugins)
    set_target_properties(srf_viz_qt_plugins PROPERTIES AUTOMOC ON)
    target_include_directories(srf_viz_qt_plugins PUBLIC ${SRF_VIZ_INCLUDE})
    target_link_libraries(srf_viz_qt_plugins PUBLIC srf_viz::qt)
    target_compile_options(srf_viz_qt_plugins PRIVATE -Wall -Wextra -Wpedantic)

    # Stand-alone viewer: an empty grid with the built-in panels, to try the viewer itself.
    add_executable(srf_viz_app src/qt/main.cpp)
    set_target_properties(srf_viz_app PROPERTIES AUTOMOC ON RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/qt")
    target_link_libraries(srf_viz_app PRIVATE srf_viz::qt srf_viz::qt_plugins)

    # Project viewer plugins / app (e.g. default-ws/viz/qt): the project brings its own main.
    set(SRF_VIZ_PROJECT_DIR "" CACHE PATH "Optional project-specific Qt viewer plugin/app directory")
    if(SRF_VIZ_PROJECT_DIR)
      add_subdirectory(${SRF_VIZ_PROJECT_DIR} ${CMAKE_CURRENT_BINARY_DIR}/qt/project)
    endif()
    install(TARGETS srf_viz_qt srf_viz_qt_plugins ARCHIVE DESTINATION lib)
  endif()
endif()

# ---------------------------------------------------------------------------
# Web viewer gateway (srf_viz::web + srf_viz_web) — serves www/ and relays topics over WebSocket.
if(SRF_BUILD_VIZ_WEB)
  find_package(Threads REQUIRED)
  add_library(srf_viz_web_core STATIC
    src/web/viz_web.cpp
    src/web/viz_web_cli.cpp
    src/web/viz_web_plugins.cpp
    src/web/context_link.cpp
    src/web/http_server.cpp
    src/web/web_rpc.cpp
    src/web/websocket.cpp)
  add_library(srf_viz::web ALIAS srf_viz_web_core)
  target_include_directories(srf_viz_web_core PUBLIC ${SRF_VIZ_INCLUDE})
  target_link_libraries(srf_viz_web_core PUBLIC Threads::Threads srf_engine::srf_engine)
  target_compile_definitions(srf_viz_web_core PUBLIC SRF_VIZ_WEB_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/www")
  target_compile_options(srf_viz_web_core PRIVATE -Wall -Wextra -Wpedantic)

  # Core web viewer: the gateway with the built-in panels only.
  add_executable(srf_viz_web src/web/main.cpp)
  target_link_libraries(srf_viz_web PRIVATE srf_viz::web)
  target_compile_options(srf_viz_web PRIVATE -Wall -Wextra -Wpedantic)
  set_target_properties(srf_viz_web PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/web")

  if(SRF_BUILD_TESTS)
    add_executable(srf_viz_web_tests tests/test_web.cpp)
    target_link_libraries(srf_viz_web_tests PRIVATE srf_viz::web)
    add_test(NAME srf_viz_web_tests COMMAND srf_viz_web_tests)
  endif()

  # Project web viewer app (e.g. recycling-ws/viz/web): the project brings its own main and JS.
  set(SRF_VIZ_WEB_PROJECT_DIR "" CACHE PATH "Optional project-specific web viewer plugin/app directory")
  if(SRF_VIZ_WEB_PROJECT_DIR)
    add_subdirectory(${SRF_VIZ_WEB_PROJECT_DIR} ${CMAKE_CURRENT_BINARY_DIR}/web/project)
  endif()
  install(TARGETS srf_viz_web_core ARCHIVE DESTINATION lib)
  install(DIRECTORY www/ DESTINATION share/srf/viz-web)
endif()

# ---------------------------------------------------------------------------
# Terminal viewer (FTXUI 6+: an installed one first, else a pinned version is fetched)
if(SRF_BUILD_VIZ_TUI)
  find_package(ftxui 6 CONFIG QUIET)  # 6+ for OnRender() (Ubuntu 26.04 apt ships 5.0, so it gets fetched)
  if(NOT ftxui_FOUND)
    include(FetchContent)
    FetchContent_Declare(ftxui
      GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
      GIT_TAG v6.1.9
      GIT_SHALLOW TRUE)
    set(FTXUI_BUILD_EXAMPLES OFF CACHE INTERNAL "")
    set(FTXUI_BUILD_DOCS OFF CACHE INTERNAL "")
    set(FTXUI_ENABLE_INSTALL OFF CACHE INTERNAL "")
    FetchContent_MakeAvailable(ftxui)
    message(STATUS "srf-viz: FTXUI v6.1.9 (fetched)")
  endif()

  add_library(srf_viz_tui_core STATIC src/tui/viz_tui.cpp src/tui/tui_plugin.cpp)
  add_library(srf_viz::tui ALIAS srf_viz_tui_core)
  target_include_directories(srf_viz_tui_core PUBLIC ${SRF_VIZ_INCLUDE})
  target_link_libraries(srf_viz_tui_core PUBLIC srf_engine::srf_engine ftxui::component ftxui::dom ftxui::screen)
  target_compile_options(srf_viz_tui_core PRIVATE -Wall -Wextra -Wpedantic)

  # Built-in tabs (topics, teleop, log)
  add_library(srf_viz_tui_plugins STATIC
    src/tui/plugins/topics_plugin.cpp
    src/tui/plugins/teleop_plugin.cpp
    src/tui/plugins/log_plugin.cpp
    src/tui/plugins/registry.cpp)
  add_library(srf_viz::tui_plugins ALIAS srf_viz_tui_plugins)
  target_link_libraries(srf_viz_tui_plugins PUBLIC srf_viz::tui)
  target_compile_options(srf_viz_tui_plugins PRIVATE -Wall -Wextra -Wpedantic)

  add_executable(srf_viz_tui src/tui/main.cpp)
  set_target_properties(srf_viz_tui PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/tui")
  target_link_libraries(srf_viz_tui PRIVATE srf_viz::tui_plugins)

  if(SRF_BUILD_TESTS)
    add_executable(srf_viz_tui_tests tests/test_tui.cpp)
    target_link_libraries(srf_viz_tui_tests PRIVATE srf_viz::tui_plugins)
    add_test(NAME srf_viz_tui_tests COMMAND srf_viz_tui_tests)
  endif()

  # Project terminal viewer tabs / app (e.g. default-ws/viz/tui): the project brings its own main.
  set(SRF_VIZ_TUI_PROJECT_DIR "" CACHE PATH "Optional project-specific terminal viewer plugin/app directory")
  if(SRF_VIZ_TUI_PROJECT_DIR)
    add_subdirectory(${SRF_VIZ_TUI_PROJECT_DIR} ${CMAKE_CURRENT_BINARY_DIR}/tui/project)
  endif()
  install(TARGETS srf_viz_tui_core srf_viz_tui_plugins ARCHIVE DESTINATION lib)
endif()

# ---------------------------------------------------------------------------
# Plugins with a panel in every viewer: plugins/<name>/{qt,tui,web}, added to the core plugin libraries above.
add_subdirectory(plugins/diagnostics)
add_subdirectory(plugins/apps)

install(DIRECTORY include/ DESTINATION include)
