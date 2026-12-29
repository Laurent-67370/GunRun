#pragma once
// SPDX-License-Identifier: GPL-3.0-only
// Mission 1's boss: the game hands the bridge out in pieces of 32 pixels, and beside the old picture the last one's
// picture goes on turned round (shared.cpp). For the players' feet its ground does too: nothing is made sooner and the
// ground in the game's memory stays as it is.
#include "../../margin/leavers.h"
#include <initializer_list>

namespace bridge {
inline uint32_t word(const uint8_t *ram, uint32_t at) { return uint32_t(ram[at & 0xffff] << 8 | ram[(at + 1) & 0xffff]); }
inline uint32_t cell(const uint8_t *ram, int column, int row) {
    return word(ram, 0xc1a0 + (column & 63) * 128 + (~row & 63) * 2);
}
// The row of a column's planks, or -1
inline int planks(const uint8_t *ram, int column) {
    for (int row = 0; row < 64; row++)
        if (cell(ram, column, row) & 0x4000) return row;
    return -1;
}
// In this scene, x (a place in the level) right of the old picture
inline bool beside(const uint8_t *ram, int x) {
    return leavers::on && (word(ram, 0xc14e) << 16 | word(ram, 0xc150)) == 0x2e088 && x + int16_t(word(ram, 0xc134)) >= 320;
}
// A soldier, or what one rides
inline bool player(const uint8_t *ram, uint32_t who) {
    return who == 0x4fc || who == 0x5ac || (who && (who == word(ram, 0xec14) || who == word(ram, 0xec40)));
}

// The game has looked a cell of the ground up (18204: a0 the scroll, d0 and d1 the place, d7 the cell)
template <class Cpu> inline void look(Cpu &c) {
    const int x = int16_t(c.d[0]), column = x >> 3;
    if ((c.a[0] & 0xffffff) != 0x10c120 || !beside(c.ram, x) || !player(c.ram, c.a[6] & 0xffff)) return;
    int last = column;
    while (last > column - 4 && planks(c.ram, last) < 0) last--;
    if (last == column || planks(c.ram, last) < 0) return;
    uint32_t v = cell(c.ram, 2 * last + 1 - column, int16_t(c.d[1]) >> 3);
    if ((v & 0xf0) == 0xf0) v ^= 1; // F0 F4 F8 FC go up, F1 F5 F9 FD down
    c.d[7] = (c.d[7] & 0xffff0000u) | v;
    c.Logic(v, 1);
}

// Once a picture: the next piece has come, and goes up where the turned one was level or went down. Who stands there is
// put onto it (up to six pixels), else he would fall through.
inline void step(uint8_t *ram) {
    for (const uint32_t who : {0x4fcu, 0x5acu, word(ram, 0xec14), word(ram, 0xec40)}) {
        const int x = int16_t(word(ram, who + 0x28)), y = int16_t(word(ram, who + 0x2c)), row = planks(ram, x >> 3);
        if (!player(ram, who) || !beside(ram, x) || row < 0 || int16_t(word(ram, who + 0x34)) < -2) continue;
        const uint32_t v = cell(ram, x >> 3, row);
        const int half = (x & 7) >> 2, up = (v & 0xf0) == 0xf0 ? ((v & 12) >> 1) + (v & 1 ? 1 - half : half) : 8,
                  top = 8 * row + up;
        if (top > y && top <= y + 8) ram[(who + 0x2c) & 0xffff] = uint8_t(top >> 8), ram[(who + 0x2d) & 0xffff] = uint8_t(top);
    }
}
} // namespace bridge
