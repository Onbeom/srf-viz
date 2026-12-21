#pragma once
// 지도 도구 (State/Strategy): 지금 지도에서 키 · 포인터가 무엇을 하는가. MapScene 이 하나를 든다.
// 키 쪽 (TUI) 은 화면 한가운데 십자선을, 포인터 쪽 (Qt · Web) 은 누른 자리를 쓴다 — 같은 도구가 둘 다 받는다.
#include <string>

#include "srf_viz/core/key.hpp"
#include "srf_viz/core/map/geometry.hpp"
#include "srf_viz/core/map/map_painter.hpp"

namespace srf_viz::core {

class MapScene;

struct PointerEvent {
  enum class Kind { Press, Move, Release };
  Kind kind = Kind::Press;
  Point2 world;
  int button = 1;  // 1 왼쪽 · 2 가운데 · 3 오른쪽
  bool shift = false;
};

class MapTool {
 public:
  virtual ~MapTool() = default;
  [[nodiscard]] virtual std::string title() const = 0;
  // 하단 키 안내 (지도 기본 키 뒤에 붙는다)
  [[nodiscard]] virtual std::string hints() const { return {}; }
  // 처리했으면 true. 처리 못 한 키는 MapScene 이 기본 키 (이동 · 확대) 로 본다
  virtual bool on_key(const Key& key, MapScene& scene) {
    (void)key;
    (void)scene;
    return false;
  }
  virtual bool on_pointer(const PointerEvent& event, MapScene& scene) {
    (void)event;
    (void)scene;
    return false;
  }
  // 도구 겹침 (찍을 방향선 · 그리는 중인 다각형 …)
  virtual void draw(MapPainter& painter, const MapScene& scene) const {
    (void)painter;
    (void)scene;
  }
  // 도구가 끝났나 (찍기 한 번으로 끝나는 도구) — MapScene 이 기본 도구로 돌아간다
  [[nodiscard]] virtual bool finished() const { return false; }
};

}  // namespace srf_viz::core
