#pragma once
// 화면을 열 때 넘기는 값들 (navigate("map", Params().set("mode", "goal").set("on_pose", fn))). 콜백도 넣을 수 있다.
#include <any>
#include <map>
#include <string>
#include <utility>

namespace srf_viz::core {

class Params {
 public:
  template <class T>
  Params& set(const std::string& key, T value) & {
    values_[key] = std::move(value);
    return *this;
  }
  template <class T>
  Params&& set(const std::string& key, T value) && {
    values_[key] = std::move(value);
    return std::move(*this);
  }
  Params& set(const std::string& key, const char* value) & { return set(key, std::string(value)); }
  Params&& set(const std::string& key, const char* value) && { return std::move(*this).set(key, std::string(value)); }

  [[nodiscard]] bool has(const std::string& key) const { return values_.count(key) != 0; }

  // 없거나 타입이 다르면 nullptr
  template <class T>
  [[nodiscard]] const T* find(const std::string& key) const {
    const auto found = values_.find(key);
    return found == values_.end() ? nullptr : std::any_cast<T>(&found->second);
  }
  template <class T>
  [[nodiscard]] T get(const std::string& key, T fallback = T{}) const {
    const T* value = find<T>(key);
    return value != nullptr ? *value : std::move(fallback);
  }

 private:
  std::map<std::string, std::any> values_;
};

}  // namespace srf_viz::core
