// SPDX-License-Identifier: GPL-3.0-only
// The cave mouth at the end of Mission 4's water is an object, and its rock stops where the old picture's edge comes to
// rest. In the margin that rock goes on, its own last columns turned round. (There is no more of it in the cartridge.)
#pragma once
#include "../margin/scenes.h"

namespace ms5::mouth {
// The rock's cells in the program, five columns of sixteen, for each of the eight pictures the light on it goes through
constexpr uint32_t rock[] = {0x5beba2, 0x5bed20, 0x5bee9e, 0x5bf01c, 0x5bf19a, 0x5bf318, 0x5bf496, 0x5bf614};

inline void show(const margin::Screen &screen, uint32_t sea) {
    using margin::detail::pw;
    // On every line: the game can still be writing its list of sprites when the picture begins
    static thread_local int others = 0;
    static thread_local bool here = false;
    if (screen.line == screen.first) {
        here = false;
        for (int i = 0; i < margin::fill.n; i++) here |= margin::fill.L[i].ok && margin::fill.L[i].base == sea;
        others = fxedge::count;
    }
    if (!here) return;
    fxedge::count = others;
    for (int n = 33; n < 253; n++) { // 33-64 too: this part has no ring there
        const uint16_t *v = screen.v + 64 * n;
        if ((screen.v[0x8200 + n] & 127) != 16 || (v[1] & 0xf0) != 0x40 || v[0] < 0x980 || v[0] >= 0xc20) continue;
        for (const uint32_t p : rock)
            for (int c = 0; c < 5; c++) {
                const uint32_t q = p + 64u * c;
                if (pw(screen.prog, q + 2) != v[0] || pw(screen.prog, q + 6) != v[2]) continue;
                int x = screen.v[0x8400 + n] >> 7;
                if (x >= 400) x -= 512;
                x += 16 * (5 - c); // The first place past the rock
                for (int j = 0; j < 4 && fxedge::count < 96; j++, x += 16) {
                    if (x <= 304 || x >= 360) continue;
                    auto &e = fxedge::extra[fxedge::count++];
                    e = {x, (512 - (screen.v[0x8200 + n] >> 7)) & 511, 16, n, {}};
                    for (int r = 0; r < 16; r++) {
                        const uint32_t at = p + 64u * (4 - j) + 4u * r;
                        e.words[2 * r] = pw(screen.prog, at + 2);
                        e.words[2 * r + 1] = uint16_t(((v[1] & 0xff00) | pw(screen.prog, at)) ^ 1);
                    }
                }
                return; // One is enough: the others are the same rock
            }
    }
}
} // namespace ms5::mouth
