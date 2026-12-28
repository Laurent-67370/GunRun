// Score attack (slug_attack.cpp) draws through a "hud": here straight into the menu's picture
#pragma once
#include <cstdint>
#include <string>
namespace port {
class Hud {
 public:
  uint32_t* pixels;
  int w, h;
  template <class F> void Layer(const std::string&, F draw, bool) { draw(pixels, w, h, 2.0f); }
};
}  // namespace port
