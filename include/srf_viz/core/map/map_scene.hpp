#pragma once
// 지도 한 장: Viewport + 겹침들 (Composite) + 지금 도구 (Strategy) + 로봇 따라가기 + 십자선.
// 화면 (MapView) 은 이것을 자기 MapPainter 로 그리고 키 · 포인터를 넘길 뿐이다.
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "srf_viz/core/key.hpp"
#include "srf_viz/core/map/layer.hpp"
#include "srf_viz/core/map/map_tool.hpp"
#include "srf_viz/core/map/viewport.hpp"
#include "srf_viz/core/signal.hpp"

namespace srf_viz::core {

class MapScene {
 public:
  MapScene();

  [[nodiscard]] Viewport& viewport() { return viewport_; }
  [[nodiscard]] const Viewport& viewport() const { return viewport_; }

  // 더한 순서대로 그린다 (먼저 더한 것이 아래)
  template <class L, class... Args>
  L& add_layer(Args&&... args) {
    auto layer = std::make_unique<L>(std::forward<Args>(args)...);
    L& ref = *layer;
    add_layer(std::move(layer));
    return ref;
  }
  void add_layer(std::unique_ptr<Layer> layer);  // 같은 id 가 있으면 바꾼다
  bool remove_layer(const std::string& id);
  [[nodiscard]] Layer* layer(const std::string& id) const;
  [[nodiscard]] const std::vector<std::unique_ptr<Layer>>& layers() const { return layers_; }

  void set_tool(std::unique_ptr<MapTool> tool);
  void reset_tool() { set_tool(nullptr); }
  [[nodiscard]] MapTool& tool() const { return *tool_; }

  // 따라갈 겹침 (보통 로봇 FrameLayer)
  void set_anchor_layer(std::string id) { anchor_layer_ = std::move(id); }
  [[nodiscard]] bool following() const { return following_; }
  void set_following(bool on) { following_ = on; }
  [[nodiscard]] std::optional<Pose2> anchor() const;

  // 찍을 자리 = 화면 한가운데
  [[nodiscard]] Point2 cursor() const { return viewport_.center(); }
  // 키로 찍는 화면 (TUI) 은 십자선을 보인다. 포인터 화면 (Qt · Web) 은 끈다
  void set_crosshair(bool on) { crosshair_ = on; }
  [[nodiscard]] bool crosshair() const { return crosshair_; }

  // 키 하나: 도구가 먼저, 다음 기본 키 (↑↓←→ 이동 · + - 확대 · f 전체 · r 따라가기). 처리했으면 true
  bool on_key(const Key& key);
  bool on_pointer(const PointerEvent& event);
  // 그리기 전에 한 번: 따라가기 · 처음 지도가 오면 전체 보기 (손으로 옮기기 전까지 "map" 겹침이 오면 그것에 다시 맞춘다)
  void update();
  void draw(MapPainter& painter) const;

  [[nodiscard]] std::optional<Bounds> bounds() const;
  // 전체 보기: "map" 겹침 (점유 지도) 이 있으면 그것에, 없으면 보이는 겹침 전부에 맞춘다 (먼 costmap 에 끌려 작아지지 않게)
  void fit();
  [[nodiscard]] std::string hints() const;

  Signal<> tool_changed;

 private:
  Viewport viewport_;
  std::vector<std::unique_ptr<Layer>> layers_;
  std::unique_ptr<MapTool> tool_;
  std::string anchor_layer_;
  bool following_ = true;
  bool crosshair_ = true;
  bool fitted_ = false;      // 무엇에든 한 번 맞췄다
  bool fitted_map_ = false;  // "map" 에 맞췄거나 손으로 옮겼다 (그 뒤로는 저절로 맞추지 않는다)
};

}  // namespace srf_viz::core
