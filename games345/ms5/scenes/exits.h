// SPDX-License-Identifier: GPL-3.0-only
// Where the screen FADES to black as the soldier goes into another area, and fades in again there, something stands in
// front of the margin past the way in (the rule; a cut to black is not covered, so Mission 1's ruins are not in
// the table: their corridors go on, ends.h). What stands there: a brick pillar of the ruins' own (map 26, columns 6 to
// 8) from the map's last column on, over characters, shots and debris, as the edge of the old picture did. Drawn only
// beside the old picture.
#pragma once
#include "colours.h"
#include <initializer_list>

namespace ms5::exits {
// The map (its number in the game's table), which of its ends are ways into another area
struct Exit {
    uint8_t map;
    bool left, right;
};

inline constexpr std::initializer_list<Exit> table = {
#include "exits.inc"
};
constexpr uint32_t kPillar = 0x351244; // map 26's cells
// Its rows, and those of the pillar between its ledge and the ceiling
constexpr int kTall = 16, kFrom = 4, kRows = 8;

// The number of the palette that map's cells name by its place (set 1A of the game's palette sets)
constexpr int number(int slot) { return 0x11c5 + slot - 0x80; }

struct Colours {
    int slot;
    uint8_t words[32];
};

inline thread_local Colours colours[6];

inline void show(const margin::Screen &screen) {
    if (!table.size()) return;
    const margin::Layer *street = nullptr;
    const int first = rw(screen.ram, margin::game.scroll[1] + margin::game.at.first) + 1;
    for (int i = 0; i < margin::fill.n; i++)
        if (margin::fill.L[i].ok && margin::fill.L[i].first == first) street = &margin::fill.L[i];
    if (!street) return;
    const Exit *exit = nullptr;
    const uint32_t maps = 0x100000 + pl(screen.prog, 0x300004);
    for (const auto &e : table)
        if (0x100004 + pl(screen.prog, maps + 4 * e.map) == street->base) exit = &e;
    if (!exit) return;
    const int light = fade(screen, pw(screen.prog, street->base + 4 * (street->h / 2) + 2) >> 8);
    int used = 0;
    auto palette = [&](int slot) {
        for (int i = 0; i < used; i++)
            if (colours[i].slot == slot) return colours[i].words;
        auto &c = colours[used < 5 ? used++ : 5];
        c.slot = slot;
        faded(screen.prog, number(slot), light, c.words);
        return c.words;
    };
    for (int side = 0; side < 2; side++) {
        if (!(side ? exit->right : exit->left)) continue;
        for (int k = 0; k < 3; k++) {
            const int x = street->X + (side ? 16 * street->w + 16 * k : -16 - 16 * k);
            if (x <= -56 || x >= 360 || (x >= 8 && x <= 296)) continue; // (only what is beside the old picture shows)
            const uint32_t column = kPillar + 4 * kTall * (6 + k);
            // From one palette to the next: a strip has one
            for (int r = 0; r < kRows;) {
                int n = 1;
                const uint32_t p = column + 4 * (kFrom + r);
                while (r + n < kRows && screen.prog[p + 4 * n + 2] == screen.prog[p + 2]) n++;
                for (int up = 0; up < 3 && fxedge::count < 96; up++) { // three times over: taller than the picture
                    auto &e = fxedge::extra[fxedge::count++];
                    e = {x, (((street->oy + 16 * kFrom) & 16 * kRows - 1) + 16 * (r + kRows * (up - 1))) & 511, n, 1000,
                        {}};
                    e.own = palette(screen.prog[p + 2]);
                    for (int i = 0; i < n; i++) {
                        e.words[2 * i] = pw(screen.prog, p + 4 * i);
                        e.words[2 * i + 1] = uint16_t((pw(screen.prog, p + 4 * i + 2) & 0xff) ^ !side);
                    }
                }
                r += n;
            }
        }
    }
}
} // namespace ms5::exits
