// SPDX-License-Identifier: GPL-3.0-only
// The flying boss of Mission 2 is drawn as two halves, nose and tail, and each half's art stops dead where the old
// picture's edge always hid it. In the margin it goes on for as long as that half is on the screen: the nose with its
// last columns turned round (its turrets' housings are round), the tail dot by dot along the slope of its seams. Read
// from the strips being shown, so it moves, flashes and burns with them. (There is no more of it in the cartridge.)
#pragma once
#include "../margin/scenes.h"

namespace ms5::hull {
// A block of columns whose tiles are numbered on, column by column: its first tile, columns, rows; which end is cut off
struct Block {
    uint16_t tile;
    uint8_t cols, rows;
    bool last;
};

constexpr Block blocks[] = {
    {0xbebf, 8, 16, true},
    {0xbce3, 8, 16, true},
    {0xc274, 8, 16, true}, // The nose: as it is, and two more states
    {0xbf44, 5, 16, false},
    {0xbc0c, 5, 16, false}, // The tail
    {0xb3c2, 4, 7, false},
    {0xb42e, 4, 9, false},
    {0xb456, 4, 9, false},
    {0xb47e, 4, 9, false},
    {0xb4a6, 4, 9, false},
    {0xb4ce, 4, 9, false}, // Its wings
    {0xb4f6, 4, 9, false},
    {0xb51f, 4, 9, false},
    {0xb549, 4, 9, false},
    {0xb574, 4, 9, false},
    {0xb59f, 4, 9, false},
    {0xb5ca, 4, 9, false},
    {0xb5f5, 4, 9, false},
    {0xb61a, 4, 9, false},
    {0xb63f, 4, 9, false},
    {0xb664, 4, 9, false},
    {0xb689, 4, 9, false},
    {0xb6ae, 4, 9, false},
    {0xb6d3, 4, 9, false},
    {0xb6f8, 4, 9, false},
    {0xb71d, 4, 9, false},
    {0xb742, 4, 9, false},
    {0xb767, 4, 9, false},
    {0xcf0d, 4, 9, false},
    {0xcf35, 4, 9, false},
    {0xcf5f, 4, 9, false},
    {0xcf87, 4, 9, false},
    // Its long flame, each picture's last column
    {0xc6a3, 1, 4, true},
    {0xc6ea, 1, 4, true},
    {0xc730, 1, 4, true},
    {0xc776, 1, 4, true},
    {0xc7bd, 1, 4, true},
    {0xc804, 1, 4, true},
    {0xc84b, 1, 4, true},
    {0xc892, 1, 4, true},
    {0xc8d9, 1, 4, true},
    {0xc920, 1, 4, true},
    {0xc967, 1, 4, true},
    {0xc9ae, 1, 4, true},
    {0xc9e8, 1, 3, true},
    {0xca21, 1, 2, true},
    {0xca59, 1, 3, true},
    {0xca91, 1, 2, true},
    {0xcac8, 1, 3, true},
    {0xcb02, 1, 3, true},
    {0xcb3b, 1, 3, true},
    {0xcb78, 1, 3, true},
    {0xcbb4, 1, 3, true},
    {0xcbf5, 1, 3, true},
    {0xcc37, 1, 4, true},
    {0xcc7c, 1, 4, true},
    {0xccbf, 1, 4, true},
    {0xcd04, 1, 4, true},
    {0xcd49, 1, 4, true},
    {0xcd8b, 1, 4, true},
    {0xcdd0, 1, 4, true},
    {0xce13, 1, 4, true},
    {0xce55, 1, 4, true},
    {0xce9a, 1, 3, true},
    {0xced9, 1, 3, true},
};

inline const Block *block(const uint16_t *v, int n, int &column) {
    const int t = v[64 * n], rows = v[0x8200 + n] & 127;
    if (t < 0xb3c2 || (v[64 * n + 1] & 0xf0) != 0x20) return nullptr;
    for (const auto &b : blocks)
        if (rows == b.rows && t >= b.tile && t < b.tile + b.cols * b.rows && (t - b.tile) % b.rows == 0) {
            column = (t - b.tile) / b.rows;
            return &b;
        }
    return nullptr;
}

// At its place in the fight a half ends a few dots inside the old picture, and the sky shows between it and the edge.
// By the user's decision these dots are filled too, in the full width only: the columns that go over that gap
constexpr int kGap = 8;
inline thread_local int gaps[12], gapCount;

// The tail beyond its cut end, one line of it: how far from the cut its dots come from. line: from the body's top, at
// the cut. Its side and what is above the hull have panels, 32 dots wide; the seams in between have a rivet every 8
// dots; its belly's next panel begins after a groove, slanting as its shades do; the rest keeps the shade it ends with
constexpr int inside(int line, int u) {
    if (line < 10 || (line >= 54 && line < 175)) return 31 - (u & 31);
    for (const int seam : {25, 43, 196})
        if (line >= seam - 3 && line <= seam + 3) return 7 - (u & 7);
    if (line >= 175 && u >= (line - 175) * 3 / 8) return std::max(0, 61 - u - (line - 175) * 3 / 8);
    return 0;
}

inline thread_local uint8_t tail[8][56]; // the margin's 48 dots and, before or after them, the gap's 8

inline void beyond(const margin::Screen &screen, const Block &b, int n, int cut, int y, int body, uint8_t *out) {
    const auto away = [&](int from) { return ((screen.line - from + 256) & 511) - 256; };
    const int line = away(body), slope = 23 * line - 2048; // of 512 dots down in 32 along
    const bool right = cut > 160;
    for (int i = 0; i < 56; i++) {
        const int x = right ? 304 + i : i - 40, u = right ? x - cut : cut - 1 - x;
        out[i] = 0;
        if (u < 0) continue;
        const int s = inside(line + (slope * u >> 14), u), from = away(y) + (slope * (u + s + 1) >> 14);
        if (from < 0 || from >= 16 * b.rows) continue;
        const uint16_t *cell = screen.v + 64 * n + 1;
        out[i] = uint8_t(screen.ink((b.tile + (s >> 4) * b.rows + (from >> 4)) | uint32_t(*cell & 0xf0) << 12, s & 15, from & 15));
    }
}

inline void show(const margin::Screen &screen, uint32_t sky) {
    // On every line: the game can still be writing its list of sprites when the picture begins
    static thread_local int others = 0;
    static thread_local bool here = false;
    if (screen.line == screen.first) others = fxedge::count, here = false;
    fxedge::count = others;
    gapCount = 0;
    if (screen.line == screen.first)
        for (int i = 0; i < margin::fill.n; i++) here |= margin::fill.L[i].ok && margin::fill.L[i].base == sky;
    if (!here) return;
    const Block *before = nullptr;
    int tails = 0, body = -1;
    for (int n = 65; n < 381; n++) {
        int c = 0;
        const Block *b = block(screen.v, n, c);
        const bool again = b && b == before;
        before = b;
        if (!b || again) continue;
        const uint16_t *w = screen.v + 64 * n;
        const bool turned = w[1] & 1;
        const int out = b->last != turned ? 16 : -16; // The way that leads off the cut end
        int x = screen.v[0x8400 + n] >> 7;
        if (x >= 400) x -= 512;
        x += out * (b->last ? b->cols - 1 - c : c);
        if (!b->last) {
            // The tail; its body comes first
            const int y = (512 - (screen.v[0x8200 + n] >> 7)) & 511, cut = out > 0 ? x + 16 : x;
            if (b->rows == 16 || body < 0) body = y;
            if (tails == 8 || fxedge::count == 96 || (out > 0 ? cut < 304 || cut >= 360 : cut > 16 || cut <= -40)) continue;
            uint8_t *dots = tail[tails++];
            beyond(screen, *b, n, cut, y, body, dots);
            auto &e = fxedge::extra[fxedge::count++];
            e = {out > 0 ? 312 : -40, screen.line & 511, 1, n, {w[0], w[1]}};
            e.made = out > 0 ? dots + 8 : dots;
            if (gapCount < 12) gaps[gapCount++] = fxedge::count - 1;
            continue;
        }
        for (int j = 1; j <= 4 && fxedge::count < 96; j++) {
            const int at = x + out * j;
            if (at <= -56 || at >= 360 || (at >= 8 && at <= 296)) continue; // (only what is beside the old picture shows)
            auto &e = fxedge::extra[fxedge::count++];
            e = {at, (512 - (screen.v[0x8200 + n] >> 7)) & 511, b->rows, n, {}};
            const int gap = out > 0 ? 312 - at : at + 8;
            if (j == 1 && gap > 0 && gap <= kGap && gapCount < 12) gaps[gapCount++] = fxedge::count - 1;
            int k = (j - 1) % (2 * b->cols);
            if (k >= b->cols) k = 2 * b->cols - 1 - k;
            for (int r = 0; r < b->rows; r++) {
                e.words[2 * r] = uint16_t(b->tile + (b->last ? b->cols - 1 - k : k) * b->rows + r);
                e.words[2 * r + 1] = w[1] ^ ((j - 1) / b->cols + 1 & 1);
            }
        }
    }
}
// A line of the old picture as it is shown (not the board's own): where nothing stands before the sky
template <class Pixel>
inline void fill(int line, const uint16_t *before, const uint8_t *sprites, Pixel pixel, uint16_t *out) {
    for (int i = 0; i < gapCount; i++) {
        const auto &e = fxedge::extra[gaps[i]];
        const int y = (line - e.y) & 511;
        if (y >= 16 * e.rows) continue;
        const uint16_t *cell = e.words + 2 * (y >> 4);
        const int attr = cell[1];
        const int from = !e.made ? std::max(8, e.x) : e.x > 0 ? 304 : 8;
        for (int x = from; x < (e.made ? from + 8 : std::min(312, e.x + 16)); x++)
            if (const int k = (attr & 1) ? 15 - x + e.x : x - e.x; !before[x])
                if (const int ink = e.made ? e.made[x - e.x]
                        : pixel(sprites + 128 * (cell[0] | (attr & 0xf0) << 12), k, (y & 15) ^ ((attr & 2) ? 15 : 0)))
                    out[x] = uint16_t((attr >> 8) << 4 | ink);
    }
}
} // namespace ms5::hull
