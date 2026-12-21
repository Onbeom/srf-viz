#pragma once
// 기본 지도 겹침 묶음 (Builder): 점유 지도 · 레이저 스캔 · 로봇 · map/odom 원점을 MapScene 에 넣고 로봇을 따라갈 겹침으로 정한다.
// 화면 셋 (TUI · Qt · 웹) 이 같은 겹침을 쓴다. 경로 · costmap 같은 것은 그 라이브러리 플러그인 (srf-nav …) 이 더한다.
#include <string>
#include <utility>

namespace srf_viz::core {
class Frames;
class MapScene;
class Store;
}  // namespace srf_viz::core

namespace srf_viz::core {

struct MapLayerOptions {
  std::string map_topic = "map";
  std::string scan_topic = "scan";
  std::string robot_frame = "base_footprint";
  std::string odom_frame = "odom";
  std::string map_frame = "map";
};

class MapLayerSet {
 public:
  explicit MapLayerSet(MapLayerOptions options = {}) : options_(std::move(options)) {}
  void install(MapScene& scene, Store& store, const Frames& frames) const;
  [[nodiscard]] const MapLayerOptions& options() const { return options_; }

 private:
  MapLayerOptions options_;
};

}  // namespace srf_viz::core
