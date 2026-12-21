#pragma once
// 이름으로 화면 만들기 (Registry + Factory Method). 화면마다 Page 타입이 달라 템플릿이다:
//   tui::Navigator = core::Navigator<tui::Page>.  window.navigate("map", Params().set("mode", "goal"))
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "srf_viz/core/params.hpp"

namespace srf_viz::core {

template <class Page>
class Navigator {
 public:
  using Factory = std::function<std::unique_ptr<Page>(const Params&)>;

  // 같은 이름이면 바꾼다 (앱이 플러그인 화면을 갈아끼울 수 있게)
  void route(const std::string& name, Factory factory) { routes_[name] = std::move(factory); }
  [[nodiscard]] bool has(const std::string& name) const { return routes_.count(name) != 0; }
  // 없는 이름이면 nullptr
  [[nodiscard]] std::unique_ptr<Page> make(const std::string& name, const Params& params = {}) const {
    const auto found = routes_.find(name);
    return found == routes_.end() ? nullptr : found->second(params);
  }
  [[nodiscard]] std::vector<std::string> names() const {
    std::vector<std::string> out;
    for (const auto& [name, factory] : routes_) out.push_back(name);
    return out;
  }

 private:
  std::map<std::string, Factory> routes_;
};

}  // namespace srf_viz::core
