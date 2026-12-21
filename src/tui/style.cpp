#include "srf_viz/tui/style.hpp"

namespace srf_viz::tui {

using namespace ftxui;

Decorator tone_style(core::Tone tone) {
  switch (tone) {
    case core::Tone::Normal: return nothing;
    case core::Tone::Dim: return dim;
    case core::Tone::Good: return color(Color::Green);
    case core::Tone::Info: return color(Color::Cyan);
    case core::Tone::Warn: return color(Color::Yellow);
    case core::Tone::Error: return color(Color::Red) | bold;
    case core::Tone::Accent: return color(Color::Cyan) | bold;
  }
  return nothing;
}

Element render_line(const Line& line) {
  Element e = text(line.text) | tone_style(line.tone);
  return line.bold ? e | bold : e;
}

Color to_color(const core::Color& c) { return Color::RGB(c.r, c.g, c.b); }

}  // namespace srf_viz::tui
