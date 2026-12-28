#include "wait6.h"
#include <algorithm>
#include <string>
#ifdef _WIN32
#include <windows.h>
#else
#include "hud.h"
#endif
namespace {
std::vector<uint32_t> pixels;
void fill(int w, int h, int x, int y, int fw, int fh, uint32_t c) { for (int j = std::max(0, y); j < std::min(h, y + fh); j++) for (int i = std::max(0, x); i < std::min(w, x + fw); i++) pixels[(size_t)j * w + i] = c; }
#ifdef _WIN32
void line(int w, int h, int y, int size, bool bold, uint32_t c, const std::string &words) {	// (GDI: into a strip of its own, then across)
	const int tall = std::min(size * 2, h - y); if (tall < 1) return;
	BITMAPINFO info{}; info.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -tall, 1, 32, BI_RGB, 0, 0, 0, 0, 0}; void *bits = nullptr;
	const HDC dc = CreateCompatibleDC(nullptr); const HBITMAP map = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (map) {
		const HGDIOBJ oldMap = SelectObject(dc, map); const HFONT font = CreateFontW(-size, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI"); const HGDIOBJ oldFont = SelectObject(dc, font);
		RECT area{0, 0, w, tall}; const HBRUSH back = CreateSolidBrush(pixels[(size_t)y * w] & 0xffffff); FillRect(dc, &area, back); DeleteObject(back);
		SetBkMode(dc, TRANSPARENT); SetTextColor(dc, c & 0xffffff); DrawTextA(dc, words.c_str(), -1, &area, DT_CENTER | DT_TOP | DT_SINGLELINE); GdiFlush();
		const uint32_t *from = (const uint32_t *)bits; for (size_t i = 0; i < (size_t)w * tall; i++) { const uint32_t p = from[i]; pixels[(size_t)y * w + i] = 0xff000000u | (p & 0xff) << 16 | (p & 0xff00) | (p >> 16 & 0xff); }
		SelectObject(dc, oldFont); DeleteObject(font); SelectObject(dc, oldMap); DeleteObject(map);
	}
	DeleteDC(dc);
}
#else
void line(int w, int h, int y, int size, bool, uint32_t c, const std::string &words) {	// (the menu's letters, 7 dots high)
	const int s = std::max(1, size / 12); const recomp::text::Canvas canvas{pixels.data(), w, h};
	const float wide = recomp::text::TextWidth(words.c_str(), (float)s);
	canvas.Text((float)(int)((w - wide) / 2), (float)y, (float)s, 0, {(uint8_t)c, (uint8_t)(c >> 8), (uint8_t)(c >> 16), 255}, words.c_str());
}
#endif
}
const std::vector<uint32_t> &wait6pixels(int w, int h, int percent, bool first, bool &changed) {
	static int was[4]; const int now[4] = {w, h, percent, first}; changed = pixels.empty() || !std::equal(now, now + 4, was); if (!changed) return pixels;
	std::copy(now, now + 4, was); pixels.assign((size_t)w * h, 0xff111918u);
	const int unit = std::max(1, std::min(w / 40, h / 22)), y = h / 2 - 5 * unit, bar = 24 * unit, x = (w - bar) / 2;
	line(w, h, y, unit * 5 / 3, true, 0xff2eb8ffu, first ? "Getting Metal Slug 6 ready" : "Loading");
	if (first) line(w, h, y + 3 * unit, unit * 9 / 10, false, 0xffd8eaecu, "This only happens the first time. The game starts by itself when it's done.");
	fill(w, h, x, y + 6 * unit, bar, unit, 0xff2c413eu); fill(w, h, x, y + 6 * unit, bar * percent / 100, unit, 0xff2eb8ffu);
	line(w, h, y + 7 * unit + unit / 2, unit * 9 / 10, false, 0xff91aaaau, std::to_string(percent) + "%");
	return pixels;
}
