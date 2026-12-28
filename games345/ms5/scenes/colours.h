// SPDX-License-Identifier: GPL-3.0-only
// Colours straight from the cartridge, as far faded as the scene is.
#pragma once
#include "../margin/scenes.h"

namespace ms5 {
using margin::detail::pw;
using margin::detail::pl;
using margin::detail::rw;
using margin::detail::rl;
// Palette number n: sixteen numbers of colours, and the colours
constexpr uint32_t kColours = 0x200004, kShades = 0x200008;

inline uint16_t shade(const std::vector<uint8_t> &program, int n, int i) {
    return pw(program,
        uint32_t(
            int(pl(program, kShades)) + int16_t(uint16_t(2 * pw(program, pl(program, kColours) + 32u * n + 2 * i)))));
}

inline int bright(uint16_t c) { return (c >> 8 & 15) + (c >> 4 & 15) + (c & 15); }

// How far a scene is faded, 0 (black) to 256, as seen in one of its palettes: its colours now against the cartridge's
inline int fade(const margin::Screen &screen, int slot) {
    const int n = rw(screen.ram, 0x4d92 + 16 * slot + 12);
    if (!screen.pal) return 256;
    if (n >= 0x2000) return 0;
    int now = 0, full = 0;
    for (int i = 1; i < 16; i++) now += bright(screen.pal[16 * slot + i]), full += bright(shade(screen.prog, n, i));
    return full ? std::min(256, (256 * now + full / 2) / full) : 256;
}

// Palette n that far faded, as big-endian words
inline void faded(const std::vector<uint8_t> &program, int n, int light, uint8_t *out) {
    for (int i = 0; i < 16; i++) {
        uint16_t c = shade(program, n, i);
        if (light < 256)
            c = uint16_t((c >> 8 & 15) * light / 256 << 8 | (c >> 4 & 15) * light / 256 << 4 | (c & 15) * light / 256);
        out[2 * i] = uint8_t(c >> 8);
        out[2 * i + 1] = uint8_t(c);
    }
}
} // namespace ms5
