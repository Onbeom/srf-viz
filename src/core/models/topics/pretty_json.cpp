#include "srf_viz/core/models/topics/pretty_json.hpp"

#include <algorithm>

namespace srf_viz::core {

std::vector<std::string> PrettyJson::lines(std::string_view json, std::size_t max_lines) {
  PrettyJson writer(max_lines);
  writer.run(json);
  return std::move(writer.out_);
}

std::size_t PrettyJson::string_end(std::string_view json, std::size_t open) {
  std::size_t k = open + 1;
  while (k < json.size() && json[k] != '"') k += json[k] == '\\' ? 2 : 1;
  return std::min(k, json.size() - 1);
}

std::size_t PrettyJson::flat_array_end(std::string_view json, std::size_t open) {
  for (std::size_t k = open + 1; k < json.size(); ++k) {
    if (json[k] == '"') k = string_end(json, k);
    else if (json[k] == '{' || json[k] == '[') return std::string_view::npos;
    else if (json[k] == ']') return k;
  }
  return std::string_view::npos;
}

std::string PrettyJson::inline_array(std::string_view items) {
  std::string out;
  for (std::size_t k = 0; k < items.size(); ++k) {
    if (items[k] == '"') {
      const std::size_t end = string_end(items, k);
      out.append(items.substr(k, end - k + 1));
      k = end;
    } else if (items[k] == ',') {
      out += ", ";
    } else if (items[k] != ' ' && items[k] != '\n') {
      out += items[k];
    }
  }
  if (out.size() > kInlineArray) out = out.substr(0, kInlineArray) + "…]";
  return out;
}

void PrettyJson::newline() {
  if (line_.find_first_not_of(' ') != std::string::npos && out_.size() < max_lines_) out_.push_back(line_);
  line_.assign(static_cast<std::size_t>(std::max(depth_, 0)) * 2, ' ');
}

void PrettyJson::run(std::string_view json) {
  for (std::size_t i = 0; i < json.size() && out_.size() < max_lines_; ++i) {
    const char c = json[i];
    switch (c) {
      case '"': {
        const std::size_t end = string_end(json, i);
        line_.append(json.substr(i, end - i + 1));
        i = end;
        break;
      }
      case '{':
      case '[': {
        const char close = c == '{' ? '}' : ']';
        if (i + 1 < json.size() && json[i + 1] == close) {  // 빈 것은 한 줄로
          line_ += c;
          line_ += close;
          ++i;
          break;
        }
        if (c == '[') {
          if (const std::size_t end = flat_array_end(json, i); end != std::string_view::npos) {
            line_ += inline_array(json.substr(i, end - i + 1));
            i = end;
            break;
          }
        }
        line_ += c;
        ++depth_;
        newline();
        break;
      }
      case '}':
      case ']':
        --depth_;
        newline();
        line_ += c;
        break;
      case ',':
        line_ += c;
        newline();
        break;
      case ':':
        line_ += ": ";
        break;
      case ' ':
      case '\n':
      case '\r':
      case '\t':
        break;
      default:
        line_ += c;
    }
  }
  newline();
}

}  // namespace srf_viz::core
