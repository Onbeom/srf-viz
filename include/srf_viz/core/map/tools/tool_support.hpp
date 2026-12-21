#pragma once
// 방향을 고르는 도구들이 같이 쓰는 것: [ ] ±15° · { } ±1° 돌리기, 누른 자리 → 끈 자리 방향.
#include "srf_viz/core/key.hpp"
#include "srf_viz/core/map/geometry.hpp"

namespace srf_viz::core {

inline constexpr const char* kTurnHints = "[ ] 15° · { } 1°";

// 처리했으면 true
bool turn_by_key(const Key& key, double& yaw);
// from → to 방향 (거의 같은 자리면 fallback)
[[nodiscard]] double heading(Point2 from, Point2 to, double fallback);

}  // namespace srf_viz::core
