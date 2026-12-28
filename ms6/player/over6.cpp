#include "over6.h"
#include "hud.h"
namespace { port::Hud hud; }
void over6begin(int ww, int wh, int opacity) {
	const int h = 672, w = std::max(64, (int)((long long)ww * h / std::max(1, wh)));
	hud.Begin(w, h); hud.Opacity(port::OverlayOpacityOf(opacity));
}
void over6text(float x, float y, int align, const std::string &words, uint32_t colour) { hud.Text(x, y, align, words, colour); }
void over6line(const std::string &words) { hud.Line(words.c_str()); }
void over6mark(float x0, float y0, float x1, float y1, uint32_t fill, uint32_t edge) { hud.Mark((int)(x0 * hud.width), (int)(y0 * hud.height), (int)(x1 * hud.width), (int)(y1 * hud.height), fill, edge); }
void over6inputs(unsigned bits) {
	hud.Inputs(bits & 0xff);
	hud.Custom("5:" + std::to_string(bits >> 8 & 1), [on = (bits >> 8 & 1) != 0](uint32_t *px, int w, int h, float) {	// (one button more than theirs: beside the four, the same squares)
		const int cell = 20, gap = 4, x0 = 14 + 3 * (cell + gap) + 8 + 4 * (cell + gap), y0 = h - 12 - 3 * (cell + gap) + cell + gap;
		const auto box = [&](int x, int y, int bw, int bh, uint32_t c) { for (int j = std::max(0, y); j < y + bh && j < h; j++) for (int i = std::max(0, x); i < x + bw && i < w; i++) px[(size_t)j * w + i] = c; };
		box(x0 - 2, y0 - cell - gap - 6, cell + 8, 3 * (cell + gap) + 9, 0x90000000u); box(x0, y0, cell, cell, on ? 0xff60ff60u : 0xa0404040u);
		recomp::text::Canvas{px, w, h}.Text((float)x0 + 5, (float)y0 - cell + 2, 2, 0, {220, 220, 220, 255}, "5");
	});
}
const std::vector<uint32_t> *over6pixels(int &w, int &h, bool &changed) { changed = hud.Changed(); w = hud.width; h = hud.height; return hud.Any() ? &hud.pixels : nullptr; }
