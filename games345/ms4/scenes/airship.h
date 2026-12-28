// SPDX-License-Identifier: GPL-3.0-only
// Mission 1's airship when it is hit. The hull is built of several objects, and only those the old picture shows are
// told to flash at the right moment: a piece wholly past the edge stays grey, or goes red one step late. Beside the
// picture each piece therefore takes the state of the nearest hull column on screen: its flash palette, or the piece's
// own again.
#pragma once
#include "../margin/scenes.h"
#include <cstring>

namespace ms4::airship {
constexpr int kTiles = 0x8b80, kEnd = 0x9c10; // The hull's tiles (sprite bank 3), in columns of 6 to 12

struct Shown {
    int x, y, pal;
    bool lit;
};

inline thread_local Shown shown[96];
inline thread_local int count;
inline thread_local uint8_t own[kEnd - kTiles]; // The palette each column was last seen in while not flashing
inline thread_local uint64_t last;              // The last frame a piece of it was past the edge

inline bool hull(int tile, int attr, int rows) {
    return tile >= kTiles && tile < kEnd && (attr & 0xf0) == 0x30 && rows >= 6 && rows <= 16;
}

// The flash palettes are mostly pure reds, brightest to darkest
inline bool lit(const uint16_t *pal, int p) {
    int reds = 0;
    for (int i = 1; i < 16; i++) reds += (pal[16 * p + i] & 0xb0ff) == 0 && (pal[16 * p + i] & 0xf00) >= 0x400;
    return reds >= 5;
}

// At rest its hull is twenty columns side by side, exactly as wide as the old picture, and is taken for a still picture
// whose ends go on turned round (margin/extras.h). They lay over the hull's own next columns every other two frames, in
// the colours of the frame before: the sides flickered, and flashed too late. Its own columns are all there: no copies.
inline void ownOnly() {
    int kept = 0;
    for (int i = 0; i < fxedge::count; i++)
        if (!hull(fxedge::extra[i].words[0], fxedge::extra[i].words[1], fxedge::extra[i].rows))
            fxedge::extra[kept++] = fxedge::extra[i];
    fxedge::count = kept;
}

inline void recolour(const margin::Screen &screen, fxedge::Extra *extra, int n) {
    bool any = false;
    for (int i = 0; i < n; i++) any |= hull(extra[i].words[0], extra[i].words[1], extra[i].rows);
    if (!any) return;
    // A state was loaded, or it is here anew
    if (screen.frame < last || screen.frame > last + 8) std::memset(own, 0, sizeof own);
    last = screen.frame;
    // On every line: in the thick of it the game hands over a new list partway down the picture
    count = 0;
    for (int k = margin::game.firstObject; k < 381 && count < 96; k++) {
        const int t = screen.v[0x8200 + k], attr = screen.v[64 * k + 1],
                  x = (((screen.v[0x8400 + k] >> 7) + 128) & 511) - 128;
        if ((t & 64) || !hull(screen.v[64 * k], attr, t & 63) || x < -8 || x >= 312) continue;
        const bool on = lit(screen.pal, attr >> 8);
        shown[count++] = {x, -(t >> 7) & 511, attr >> 8, on};
        if (!on) own[screen.v[64 * k] - kTiles] = uint8_t(attr >> 8);
    }
    if (!count) return;
    for (int i = 0; i < n; i++) {
        auto &c = extra[i];
        if (!hull(c.words[0], c.words[1], c.rows)) continue;
        const Shown *near = nullptr;
        for (int k = 0; k < count; k++) {
            const auto &q = shown[k];
            if (std::abs(((q.y - c.y + 256) & 511) - 256) <= 16 &&
                (!near || std::abs(q.x - c.x) < std::abs(near->x - c.x)))
                near = &q;
        }
        if (!near || std::abs(near->x - c.x) > 80) continue;
        const bool on = lit(screen.pal, c.words[1] >> 8);
        auto &mine = own[c.words[0] - kTiles];
        if (!on) mine = uint8_t(c.words[1] >> 8);
        if (on == near->lit) continue;
        const int pal = near->lit ? near->pal : mine ? mine : near->pal;
        for (int r = 0; r < c.rows; r++) c.words[2 * r + 1] = uint16_t(pal << 8 | (c.words[2 * r + 1] & 255));
    }
}
} // namespace ms4::airship
