#include "srf_viz/core/presentation/menus/menu_cursor.hpp"

#include <algorithm>
#include <cstring>

namespace srf_viz::core {

std::size_t MenuCursor::index(std::size_t count) const { return count == 0 ? 0 : std::min(index_, count - 1); }

std::vector<std::string> MenuCursor::duplicates(const std::vector<std::string>& keys) {
  std::vector<std::string> out;
  for (std::size_t i = 0; i < keys.size(); ++i) {
    if (keys[i].empty() || std::find(out.begin(), out.end(), keys[i]) != out.end()) continue;
    if (std::find(keys.begin() + static_cast<std::ptrdiff_t>(i) + 1, keys.end(), keys[i]) != keys.end()) out.push_back(keys[i]);
  }
  return out;
}

void MenuCursor::pick(std::size_t index) {
  index_ = index;
  digits_.clear();
}

bool MenuCursor::on_key(const Key& key, const std::vector<std::string>& keys) {
  if (keys.empty()) return false;
  index_ = index(keys.size());
  if (key == "up" || key == "down") {
    index_ = (index_ + (key == "up" ? keys.size() - 1 : 1)) % keys.size();
    digits_.clear();
    return true;
  }
  if (key == "home" || key == "end") {
    index_ = key == "home" ? 0 : keys.size() - 1;
    return true;
  }
  if (key.is_digit()) return on_digit(key, keys);
  digits_.clear();
  if (key.printable() && key.name().size() == 1 && std::strchr(kNavigationKeys, key.name()[0]) == nullptr) {
    for (std::size_t i = 0; i < keys.size(); ++i) {
      if (keys[i] == key.name()) {
        index_ = i;
        return true;
      }
    }
  }
  return false;
}

bool MenuCursor::on_digit(const Key& key, const std::vector<std::string>& keys) {
  const auto now = now_();
  if (now - digits_at_ > kDigitGap) digits_.clear();
  digits_ += key.name();
  digits_at_ = now;
  std::size_t exact = keys.size();
  bool longer = false;  // 더 쳐서 갈 수 있는 키가 있나 (1 → 10)
  for (std::size_t i = 0; i < keys.size(); ++i) {
    const auto& k = keys[i];
    if (k == digits_ && exact == keys.size()) exact = i;
    if (k.size() > digits_.size() && k.compare(0, digits_.size(), digits_) == 0) longer = true;
  }
  if (exact != keys.size()) {
    index_ = exact;
    if (!longer) digits_.clear();
    return true;
  }
  digits_.clear();
  return false;
}

}  // namespace srf_viz::core
