#pragma once
// rosout 한 줄과 그 줄을 보낸 로봇 (App 이름, "" = 이 App). 로그 모델 · 거르기 · 화면이 같이 쓰는 값.
#include <string>

#include "srf_engine/msgs.hpp"

namespace srf_viz::core {

struct LogEntry {
  srf_engine::msgs::Log log;
  std::string origin;
};

}  // namespace srf_viz::core
