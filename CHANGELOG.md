# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). No version has been released yet.

## [Unreleased]

### Changed

- Headers, namespaces and CMake targets renamed under `srf_viz`: Qt `srf_viz/qt/...`, `srf_viz::qt`, targets `srf_viz::qt` and `srf_viz::qt_plugins`; web `srf_viz/web/...`, `srf_viz::web`, target `srf_viz::web`; terminal `srf_viz/tui/...`, `srf_viz::tui`, targets `srf_viz::tui` and `srf_viz::tui_plugins` (were `srf/viz*`, `srf::viz*`). Engine types are `srf_engine::` (ROS-style: repo name = include folder = namespace = CMake target). Wire, topic, service and action names are unchanged.
- One-step build: srf-engine is fetched from GitHub when it is not next to the repo (`SRF_ENGINE_GIT_TAG`, default `main`); README quick start in one command line.

### Added

- Viewers split out of the srf repository as their own repository; they build against srf-engine found next to srf-viz or through `-DSRF_ENGINE_DIR`.
- Qt viewer (`srf::viz`, Qt 6): 3D scene and 2D map views with plugins for teleop and resources.
- Web viewer (`srf::viz_web`, `srf_viz_web`): HTTP/WebSocket gateway to a running robot with browser panels for markers, scheduler, diagnostics, resources (including a web terminal) and teleop.
- Terminal viewer (`srf::viz_tui`, `srf_viz_tui`, FTXUI): topics, teleop, log and resources plugins.
- Hooks for project-specific viewer apps (`SRF_VIZ_WEB_PROJECT_DIR`, `SRF_VIZ_TUI_PROJECT_DIR`).
- Tests for the terminal viewer plugins (`srf_viz_tui_tests`).
- Web viewer plugins are C++ classes like the Qt and terminal ones: `IVizWebPlugin` / `VizWebPlugin` with `configure(VizWebHost&)` (`add_topic`, `rpc`, `add_www`, `context`), a factory registry (`VizWebPluginRegistry::add(id, factory)`; `add(name, title, module)` stays as the JS-only helper), and static files served from several folders (app overlay → plugin folders → core www). Tests: `srf_viz_web_tests`.

### Removed

- Navigation and arm types are no longer known to the viewers. The Qt `slam` and `navigation` panels, the web `slam`, `navigation` and `mapeditor` panels (with their JS modules) and the gateway's `nav/*` and `map/*` RPCs moved to [srf-nav](https://github.com/dooboostore-robotics/srf-nav)'s viewer plugins (`srf::nav_viz_qt`, `srf::nav_viz_web`; same ids, RPC names and parameters); the Qt `manipulator` panel moved to [srf-manipulation](https://github.com/dooboostore-robotics/srf-manipulation) (`srf::manipulation_viz_qt`). `VizModel` lost its nav2 action helpers (`navigate_to_pose`, `compute_path_to_pose`, `navigate_through_poses`, `compute_path_through_poses`, `cancel_navigation`); the navigation plugin owns those clients now.
