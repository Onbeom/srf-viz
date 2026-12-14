# Qt viewer plugins

Core Viz panels are not hardcoded into `VizWindow`. You pick and attach only the plugins you need.

Implemented:

- `teleop` — drive direction pad + speed + W/A/S/D forwarding while the dock has focus
- `resources` — bars for the device's CPU (per core), RAM, swap, GPU and VRAM, temperatures, and this process's CPU and RSS (the `Resources` entry in `diagnostics` = the `resource_monitor` node). On by default. Parsing uses the core's `srf_engine::nodes::parse_resources()`, shared with the TUI

Panels that need a library's types live with that library and are added through the same registry: `slam` (map list load/save/delete/unload, SLAM start/stop) and `navigation` (2D Pose Estimate, goals, preview/go/cancel) come from [srf-nav](https://github.com/dooboostore-robotics/srf-nav#viewer-plugins) (`srf_nav::viz::register_qt_plugins`), `manipulator` (joint sliders, gripper, Torque/STOW/HOME/E-STOP/Reset) from [srf-manipulation](https://github.com/dooboostore-robotics/srf-manipulation#viewer-plugin) (`srf_manipulation::viz::register_qt_plugin`). Project-specific panels (arm motion planning, learned controllers, etc.) are added by the project the same way.

Usage:

```cpp
srf_viz::qt::VizPluginRegistry registry;
srf_viz::qt::register_core_plugins(registry, {"teleop", "resources"});
registry.add("my_plugin", [] { return std::make_unique<MyPlugin>(); });

srf_viz::qt::VizOptions options;
bool help = false;
std::string error;
srf_viz::qt::parse_viz_options(argc, argv, defaults, options, help, error);

srf_viz::qt::Viz viz(std::move(options), std::move(registry));
return viz.run();
```

`VizWindow` builds **only the base UI**: fixed frame, Follow, Reset, Displays, Topics, TF and the like.
SLAM/map, goals, teleop and arm panels are all plugins.
`Viz` owns the Context, window, plugin loading, timers, screenshots and shutdown;
`main.cpp` only passes external parameters through `VizOptions`.
