#include "srf_viz/core/presentation/dialogs/line_editing.hpp"

namespace srf_viz::core {

void erase_last_glyph(std::string& text) {
  while (!text.empty()) {
    const auto c = static_cast<unsigned char>(text.back());
    text.pop_back();
    if ((c & 0xC0) != 0x80) break;
  }
}

bool edit_line(std::string& text, const Key& key) {
  if (key == "backspace") {
    erase_last_glyph(text);
  } else if (key == "ctrl+u") {
    text.clear();
  } else if (key.printable()) {
    text += key.text();
  } else {
    return false;
  }
  return true;
}

}  // namespace srf_viz::core
