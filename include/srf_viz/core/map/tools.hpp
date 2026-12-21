#pragma once
// 기본 지도 도구 모음. 쓰임마다 화면을 새로 만들지 않고, 도구 + 콜백으로 한 지도를 여러 쓰임에 쓴다:
//   scene.set_tool(std::make_unique<PoseTool>("목표", palette::kGoal, [&](Pose2 p) { nav.send_goal(p); }));
// 클래스마다 map/tools/<이름>.hpp 에 하나씩.
#include "srf_viz/core/map/tools/view_tool.hpp"
#include "srf_viz/core/map/tools/pose_tool.hpp"
#include "srf_viz/core/map/tools/waypoint_tool.hpp"
#include "srf_viz/core/map/tools/point_tool.hpp"
#include "srf_viz/core/map/tools/polygon_tool.hpp"
#include "srf_viz/core/map/tools/brush_tool.hpp"
