// The screen while the game gets ready: the one Metal Slug XX shows (launcher/slug/xxwait.h), same words, places and colours
#pragma once
#include <cstdint>
#include <vector>
const std::vector<uint32_t> &wait6pixels(int w, int h, int percent, bool first, bool &changed);	// as over6pixels, the whole window
