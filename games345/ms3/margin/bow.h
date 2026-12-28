#pragma once
// The R724 carried on past the screen edge (mission 1), made at run time from the hull's own map and sprites (no pixels
// are kept here). Map cells 102-104; 0 = the map, 1 = nothing, else 0x8000 | palette index. Cells 103-104 are cell 102
// mirrored, then as it is; the upper part falls half a pixel a pixel.
#include <cstdint>

namespace ms3rom::bow {
inline thread_local uint16_t hull[208][48], tower[288][48];
inline thread_local bool ready = false;

// word(address): the program's word. pixel(tile, x, y): a tile's colour number. false: the data is not there.
template <class Word, class Pixel> bool make(Word word, Pixel pixel, uint32_t tiles) {
    struct Part {
        uint32_t map;
        int h, oy, split, ground;
        uint16_t (*out)[48];
    };

    const Part parts[2] = {{0x420000, 13, 48, 120, 176, hull}, {0x290000, 18, 480, 100, 140, tower}};
    for (const Part &part : parts) {
        uint16_t img[18 * 16][16] = {}; // map column 102, as palette indices
        int filled = 0;
        for (int r = 0; r < part.h; r++) {
            const uint32_t at = part.map + 4u * (102 * part.h + r);
            const uint16_t t = word(at), a = word(at + 2);
            const uint32_t tile = t | uint32_t(a & 0xF0) << 12;
            if (!t) continue;
            if (tile >= tiles) return false;
            for (int y = 0; y < 16; y++)
                for (int x = 0; x < 16; x++) {
                    const int v = pixel(tile, a & 1 ? 15 - x : x, a & 2 ? 15 - y : y);
                    if (v) img[16 * r + y][x] = uint16_t((a >> 8) << 4 | v), filled++;
                }
        }
        if (!filled) return false;
        for (int r = 0; r < 16 * part.h; r++) {
            const int y = ((part.oy + r) & 511) - 16;
            if (y >= part.ground) continue;
            for (int d = 0; d < 32; d++) {
                const int rr = y < part.split ? r - (d + 1) / 2 : r;
                const int v = rr >= 0 && rr < 16 * part.h ? img[rr][d < 16 ? 15 - d : d - 16] : 0;
                part.out[r][16 + d] = uint16_t(v ? 0x8000 | v : 1);
            }
        }
    }
    return true;
}
} // namespace ms3rom::bow
