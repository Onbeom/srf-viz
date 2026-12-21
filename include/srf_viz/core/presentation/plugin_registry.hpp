#pragma once
// 이름 → 플러그인 만들기 (Abstract Factory 의 등록부). 앱 main 이 고른 이름만 설치한다. 더한 순서 = 메인 메뉴 순서.
// 플러그인 타입만 화면마다 다르다 (tui::PluginRegistry = PluginRegistry<tui::Plugin>).
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace srf_viz::core {

template <class Plugin>
class PluginRegistry {
 public:
  using Factory = std::function<std::unique_ptr<Plugin>()>;

  // by_default = 실행할 때 --plugins 를 안 주면 켠다 (드론 텔레옵처럼 고를 때만 켜는 것은 false)
  void add(const std::string& id, Factory factory, bool by_default = true) {
    if (factories_.find(id) == factories_.end()) order_.push_back(id);
    factories_[id] = std::move(factory);
    by_default_[id] = by_default;
  }
  [[nodiscard]] bool has(const std::string& id) const { return factories_.count(id) != 0; }
  [[nodiscard]] std::vector<std::string> default_ids() const {
    std::vector<std::string> out;
    for (const auto& id : order_) {
      if (by_default_.at(id)) out.push_back(id);
    }
    return out;
  }
  [[nodiscard]] std::unique_ptr<Plugin> create(const std::string& id) const {
    const auto found = factories_.find(id);
    return found == factories_.end() ? nullptr : found->second();
  }
  [[nodiscard]] const std::vector<std::string>& ids() const { return order_; }

 private:
  std::map<std::string, Factory> factories_;
  std::vector<std::string> order_;
  std::map<std::string, bool> by_default_;
};

}  // namespace srf_viz::core
