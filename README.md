# srf-viz — SRF viewers

Three viewers for [SRF](https://github.com/dooboostore-robotics/srf#readme) robots: a **Qt** desktop viewer (3D and 2D map), a **terminal** viewer that works over SSH, and a **web** viewer served on `:8080` to any browser. All three attach to a robot (or the simulator) over srf's [PeerNetwork](https://github.com/dooboostore-robotics/srf-engine/blob/main/docs/peer-network.md) and draw only what the robot publishes — TF, URDF, maps, costmaps, scans, paths, logs — and every panel or tab is a plugin.

![Simulator (left, ground truth) and Qt viewer (right, topics published by the robot)](docs/images/vnc.png)

## Qt viewer

Desktop viewer (Qt6 Widgets): TF, URDF meshes, map/costmap, scans, paths, logs, plugin panels (`teleop`, `resources`; `slam` and `navigation` from [srf-nav](https://github.com/dooboostore-robotics/srf-nav#viewer-plugins), `manipulator` from [srf-manipulation](https://github.com/dooboostore-robotics/srf-manipulation#viewer-plugin)), remote mode.

```bash
./build/qt/srf_viz_app --server 127.0.0.1:9000     # attach to a robot; --plugins a,b,… · --tab 3d|map|moveit
```

| Input | Action |
|---|---|
| `W/A/S/D` or arrow keys | Drive (publishes `cmd_vel`) |
| `Q` / `Z` | Drive speed ×1.25 / ÷1.25 |
| `F` / `L` | Follow robot / show lidar |
| Drag · wheel | Rotate · pan · zoom |

Panels: [docs/qt-plugins.md](docs/qt-plugins.md).

## Web viewer

```bash
./build/simulator/srf_simulator --server 9000 &   # srf-simulator (or any robot) accepting peer connections on 9000
./build/web/srf_viz_web --robot 127.0.0.1:9000 --port 8080
# browser: http://localhost:8080/
```

![Web viewer: map/scan/plugin panels](docs/images/web.png)

A small C++ gateway (no Qt) serves the page and relays topics, commands and JSON RPC over WebSocket; every panel is a JS plugin (`www/plugins/*.js`) with a C++ side, `srf::viz_web::VizWebPlugin`, whose `configure()` adds the topics, RPCs and static folder the panel needs — the same shape as the Qt and terminal plugins. Details: [docs/web.md](docs/web.md#the-c-side--vizwebplugin).

## Terminal viewer (works over SSH)

```bash
./build/tui/srf_viz_tui --robot 127.0.0.1:9000      # 1–9 tabs · arrows/mouse · q to quit
```

Every tab is a plugin: `topics` (topic list → rate, size and content of the selected topic), `teleop` (drive with w/a/s/d), `log` (rosout, filter with d/i/w/e). It is drawn with [FTXUI](https://github.com/ArthurSonzogni/FTXUI); if FTXUI 6+ is not installed, it is fetched at build time. To write a plugin, see [docs/tui.md](docs/tui.md).

## Build on its own

One command line — srf-engine is taken from a checkout next to this repo (`-DSRF_ENGINE_DIR=…`) or, when there is none, fetched from GitHub on the first configure (`-DSRF_ENGINE_GIT_TAG=main`). FTXUI (terminal viewer) is fetched too; Qt6 is optional (the Qt viewer is skipped without it).

```bash
brew install qt            # macOS — or: sudo apt install qt6-base-dev   (optional, for the Qt viewer)
git clone https://github.com/dooboostore-robotics/srf-viz.git && cd srf-viz
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo && cmake --build build -j && ctest --test-dir build --output-on-failure
```

| Option | Default | Builds |
|---|---|---|
| `SRF_BUILD_VIZ` | ON | Qt viewer → `build/qt/srf_viz_app` (skipped with a message if Qt6 is not found) |
| `SRF_BUILD_VIZ_WEB` | ON | Web viewer → `build/web/srf_viz_web` |
| `SRF_BUILD_VIZ_TUI` | ON | Terminal viewer → `build/tui/srf_viz_tui` |

Inside srf's whole-stack workspace build (srf-viz next to srf), the same binaries land under `build/viz/` — e.g. `build/viz/web/srf_viz_web`. The simulator in the web example above comes from [srf-simulator](https://github.com/dooboostore-robotics/srf-simulator#readme).

## Project plugins

A project keeps its own viewer app — its `main` plus its own plugins — in its own folder, and points srf-viz at it; the `CMakeLists.txt` in that folder is added to the build and links the core targets.

| Viewer | CMake variable | Link |
|---|---|---|
| Qt | `SRF_VIZ_PROJECT_DIR` | `srf::viz`, `srf::viz_plugins` |
| Web | `SRF_VIZ_WEB_PROJECT_DIR` | `srf::viz_web` |
| Terminal | `SRF_VIZ_TUI_PROJECT_DIR` | `srf::viz_tui`, `srf::viz_tui_plugins` |

```bash
cmake -S srf-viz -B build -DSRF_VIZ_WEB_PROJECT_DIR=/path/to/my-ws/viz/web
```

Examples: [docs/web.md › Building a project gateway](docs/web.md#building-a-project-gateway) · [docs/tui.md › Adding to a project app](docs/tui.md#adding-to-a-project-app).

## Robot meshes

The Qt viewer draws URDF meshes given as `package://<package>/<path>`. It looks for them under the folders in the `SRF_MESH_PATH` environment variable (`:`-separated, like ROS's package path), as `<root>/<path>` or `<root>/<package>/<path>`; meshes it can't find are drawn with the URDF collision shapes. Apps set it to their robot description folders (e.g. `default-ws/paths.sh`).

## Layout

```
include/srf/viz/        Qt viewer public headers (srf::viz, srf::viz_plugins)
include/srf/viz_web/    web viewer gateway headers (srf::viz_web)
include/srf/viz_tui/    terminal viewer headers (srf::viz_tui, srf::viz_tui_plugins)
src/qt/  src/web/  src/tui/      implementation; built-in panels/tabs in src/qt/plugins/, src/tui/plugins/
apps/qt/  apps/web/  apps/tui/   the stand-alone viewer executables (main.cpp)
www/                    web viewer page: index.html, app.js (host API), style.css, plugins/*.js, vendor/
tests/                  unit tests
docs/                   qt-plugins.md · web.md · tui.md · images/
```

## Documentation

| Document | Contents |
|---|---|
| [Web viewer](docs/web.md) | Usage · screen · core plugins · WebSocket frames · JSON RPC · JS plugins and the host API · project gateways |
| [Qt viewer plugins](docs/qt-plugins.md) | Core panels · plugin registry · writing a panel |
| [Terminal viewer (TUI)](docs/tui.md) | Core tabs · writing a plugin · project apps |

## License

[MIT](LICENSE)
