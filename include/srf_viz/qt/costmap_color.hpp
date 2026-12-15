#pragma once

#include <QColor>

namespace srf_viz::qt {

// RViz Map display의 "costmap" color scheme.
//   0       : free (투명 — 아래 지도가 보이게)
//   1..98   : inflation, blue(낮음) -> red(높음)
//   99      : inscribed obstacle (cyan)
//   100     : lethal obstacle (purple)
//   -1      : unknown (blueish greenish gray)
QColor costmap_color(int value);

}  // namespace srf_viz::qt
