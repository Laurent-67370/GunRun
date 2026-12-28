// Score attack (training/attack/new/slug_attack.cpp, unchanged) draws through a "hud": here straight into 6's picture of the window
#pragma once
#include <cstdint>
#include <string>
namespace port {
class Hud {
public:
	uint32_t *pixels; int w, h;
	template <class F> void Layer(const std::string &, F draw, bool) { draw(pixels, w, h, 2.0f); }
};
}
