// What stands over the picture while playing: FPS counter, input lag readout, input display, hit boxes. Drawn by the other games' own code
// (launcher/src/port/hud.h), 672 lines tall as theirs, and laid over the window at its size
#pragma once
#include <cstdint>
#include <string>
#include <vector>
void over6begin(int windowW, int windowH, int opacity);	// each picture shown, first
void over6text(float x, float y, int align, const std::string &words, uint32_t colour = 0xffffffffu);
void over6inputs(unsigned bits);	// up 1, down 2, left 4, right 8, then the five buttons
void over6line(const std::string &words);
void over6mark(float x0, float y0, float x1, float y1, uint32_t fill, uint32_t edge);	// in parts of the window
const std::vector<uint32_t> *over6pixels(int &w, int &h, bool &changed);	// red in the low byte, alpha high, first row at the top; null: nothing there
