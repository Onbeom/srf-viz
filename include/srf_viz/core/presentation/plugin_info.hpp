#pragma once
// 플러그인 이름표: id (--plugins 에 쓰는 이름) · title (보이는 이름). 세 화면이 같은 값.
#include <string>

namespace srf_viz::core {

struct PluginInfo {
  std::string id;
  std::string title;
};

}  // namespace srf_viz::core
