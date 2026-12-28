// SPDX-License-Identifier: GPL-3.0-only
// Reading the game: words of its program and work RAM, a map's place, and the sprite strips of a ring.
#pragma once
#include "layer.h"
#include "../../margin/select.h"

namespace margin::detail {
inline uint16_t pw(const std::vector<uint8_t> &program, uint32_t a) {
    return a + 1 < program.size() ? uint16_t(program[a] << 8 | program[a + 1]) : 0;
}

inline uint32_t pl(const std::vector<uint8_t> &program, uint32_t a) {
    return uint32_t(pw(program, a)) << 16 | pw(program, a + 2);
}

inline uint16_t rw(const uint8_t *ram, uint32_t a) {
    a &= 0xFFFF;
    return uint16_t(ram[a] << 8 | ram[(a + 1) & 0xFFFF]);
}

inline uint32_t rl(const uint8_t *ram, uint32_t a) { return uint32_t(rw(ram, a)) << 16 | rw(ram, a + 2); }

// A descriptor's map: its columns and rows
inline int mapw(const std::vector<uint8_t> &program, uint32_t d) { return pw(program, d + game.size); }

inline int maph(const std::vector<uint8_t> &program, uint32_t d) { return pw(program, d + game.size + 2); }

// A descriptor's first long: the map's place (its high word picks the entry of the game's bank table)
inline uint32_t resolve(const std::vector<uint8_t> &program, uint32_t d) {
    if constexpr (game.mapTable != 0) {
        const uint32_t bank = game.bank(0), table = bank + pl(program, game.mapTable) - 0x200000;
        return bank + pl(program, table + 4 * (d >> 16)) - 0x200000 + 4;
    }
    const uint32_t e = game.bankTable + 8 * (d >> 16);
    const uint16_t select = pw(program, e);
    const uint32_t ptr = pl(program, e + 2);
    if (ptr < 0x200000) return ptr + (d & 0xFFFF);
    return game.bank(select) + ptr - 0x200000 + (d & 0xFFFF);
}

// Where maps carry their own size it must be the descriptor's: a small number alone is weak evidence of a map
inline bool sized(const std::vector<uint8_t> &program, uint32_t base, int w, int h) {
    if constexpr (game.mapTable != 0) return pw(program, base - 4) == w && pw(program, base - 2) == h;
    return true;
}

struct Strip {
    int n, x, y, rows;
};

// A height of 33 is all 32 rows, wrapping round the screen: the tall maps
inline int strips(const uint16_t *v, int first, Strip *out) {
    int c = 0, x = 0, y = 0, rows = 0;
    for (int n = first; n < first + 32 && n < 381; n++) {
        const uint16_t t = v[0x8200 + n];
        if (t & 0x40)
            x = (x + 16) & 0x1FF;
        else {
            y = (0x200 - (t >> 7)) & 0x1FF;
            rows = t & 0x3F;
            x = v[0x8400 + n] >> 7;
        }
        if (rows && rows <= 33 && (v[0x8000 + n] & 0xFFF) == 0xFFF)
            out[c++] = {n, ((x + 128) & 511) - 128, y, std::min(rows, 32)};
    }
    return c;
}

inline int s16(uint16_t v) { return int16_t(v); }

// The row of a map h rows tall that a line shows; maps over 32 rows need the origin itself, not mod 512
inline int rowat(int line, int oy, int h) {
    if (h <= 32) return ((line - oy) & 511) >> 4;
    return line < oy ? h : (line - oy) >> 4;
}
} // namespace margin::detail
