// SPDX-License-Identifier: GPL-3.0-only
// Extended: the turning drawing behind MISSION ALL OVER (display only).
// It is a box of two faces, each a picture 18 columns wide standing out from the corner they share: a short column,
// then 17 of 13 tiles, all shrunk alike as the face turns. The game leaves out columns past its own screen edge; their
// tiles are in the picture (two in the ROM, the same drawing seen from either side), and their places follow from the
// others'.
#pragma once
#include "rom.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace margin::spin {
constexpr int kM = 56, kCols = 18; // The margin and the 8 pixels the old picture hides
// {cols, rows} header 0108, 8 tiles, x, 110d, 17 x 13 tiles
constexpr uint32_t kFace[2] = {game.box.face[0], game.box.face[1]};
inline thread_local bool on = false;
inline thread_local uint16_t pens[224][2 * kM]; // colour index, 0 = nothing; x -48..7, then 312..367
inline thread_local uint32_t rgb[224][2 * kM];

inline int slot(int x) { return x >= 8 - kM && x < 8 ? x + kM - 8 : x >= 312 && x < 312 + kM ? kM + x - 312 : -1; }

// ink(tile, x, y): a tile's colour number. wide(z, i): is pixel i of a tile kept at width z. Once a frame.
template <class Ink, class Wide> void prepare(const uint16_t *v, const std::vector<uint8_t> &prog, Ink ink, Wide wide) {
    on = false;
    auto word = [&](uint32_t a) { return a + 1 < prog.size() ? int(prog[a] << 8 | prog[a + 1]) : -1; };
    auto tile = [&](int f, int c, int r) { return word(kFace[f] + (c ? 24 + 2 * (13 * (c - 1) + r) : 2 + 2 * r)); };
    auto column = [&](int n, int f, int c) {
        for (int r = 0; r < (c ? 13 : 8); r++)
            if (v[n * 64 + 2 * r] != tile(f, c, r)) return false;
        return true;
    };
    if (!kFace[0] || word(kFace[0]) != 0x0108 || word(kFace[1]) != 0x0108) return;
    // Two banks of sprites take turns: slots 1 up, and 380 down
    bool clear = false;
    // column c of face f, x of its left edge and its width in pixels
    auto draw = [&](int f, int c, int x, int size, int top, uint16_t attr) {
        if (size < 1) return;
        size = std::min(size, 16);
        int ox = x;
        for (int i = 0; i < 16; i++) {
            if (!wide(size - 1, i)) continue;
            const int j = slot(ox++);
            if (j < 0) continue;
            for (int y = 0; y < (c ? 208 : 128); y++) {
                const int line = ((top + y) & 511) - 16;
                if (line < 0 || line >= 224) continue;
                const int t = tile(f, c, y >> 4);
                const int p = t > 0 ? ink(unsigned(t) | (attr & 0xF0u) << 12, attr & 1 ? 15 - i : i, y & 15) : 0;
                if (p) {
                    pens[line][j] = uint16_t((attr >> 8) << 4 | p);
                    on = true;
                }
            }
        }
    };
    if (game.box.ends) {
        // Any run of a face's columns, wherever in the face it starts; the rest of the face stands on both sides of it
        auto rows = [&](int n) { return v[0x8200 + n] & 127; };
        for (int way = 1; way >= -1; way -= 2)
            for (int n = way > 0 ? 1 : 380; way > 0 ? n < 40 : n >= 340;) {
                int f = -1, ac = 0, ax = 0, zc = -1, zx = 0, m = n, last = n;
                bool corner = false;
                for (; m > 0 && m < 381 && (rows(m) == 13 || (rows(m) == 8 && zc < 0)); m += way) {
                    if (rows(m) == 8) {
                        if (v[m * 64] != game.box.tile || !column(m, 0, 0)) break;
                        corner = true;
                        zc = 0;
                        continue;
                    }
                    int face = -1, c = 0;
                    for (int g = 0; g < 2 && !c; g++)
                        if (f < 0 || f == g)
                            for (int k = std::max(zc, 0) + 1; k < kCols; k++)
                                if (column(m, g, k)) {
                                    face = g;
                                    c = k;
                                    break;
                                }
                    if (!c) break;
                    const int x = (((v[0x8400 + m] >> 7) + 64) & 511) - 64;
                    f = face;
                    zc = c;
                    zx = x;
                    last = m;
                    if (!ac) {
                        ac = c;
                        ax = x;
                    }
                }
                n = m == n ? n + way : m;
                if (f < 0 || zc - ac < 3) continue;
                if (!clear) {
                    std::memset(pens, 0, sizeof pens);
                    clear = true;
                }
                const int span = zx - ax, cols = zc - ac;
                const uint16_t attr = v[last * 64 + 1];
                const int top = (512 - (v[0x8200 + last] >> 7)) & 511;
                auto place = [&](int c) {
                    const int k = span * (c - ac) * 2;
                    return ax + (k >= 0 ? (k + cols) / (2 * cols) : -((cols - k) / (2 * cols)));
                };
                for (int c = corner ? 1 : 0; c < kCols; c++)
                    if (c < ac || c > zc)
                        draw(f, c, place(c), span > 0 ? place(c + 1) - place(c) : place(c - 1) - place(c), top, attr);
            }
        return;
    }
    for (int n = 1; n <= 380; n++) {
        if (n == 40) n = 340;
        if ((v[0x8200 + n] & 127) != 8 || v[n * 64] != game.box.tile) continue;
        // One face: from its short column to the last the game put up
        if (!column(n, 0, 0)) continue;
        if (!clear) {
            std::memset(pens, 0, sizeof pens);
            clear = true;
        }
        const int way = n < 40 ? 1 : -1;

        struct At {
            int c, x;
        } a{}, z{};

        int f = -1, m = n + way, slotz = n;
        for (; m > 0 && m < 381 && (v[0x8200 + m] & 127) == 13; m += way) {
            int face = f, c = 0;
            for (int g = 0; g < 2 && !c; g++)
                if (f < 0 || f == g)
                    for (int k = z.c + 1; k < kCols; k++)
                        if (column(m, g, k)) {
                            face = g;
                            c = k;
                            break;
                        }
            if (!c) break;
            f = face;
            const int x = (((v[0x8400 + m] >> 7) + 64) & 511) - 64;
            if (!a.c) a = {c, x};
            z = {c, x};
            slotz = m;
        }
        if (f < 0 || z.c - a.c < 3 || z.c >= kCols - 1) continue;
        const int span = z.x - a.x, cols = z.c - a.c;
        const uint16_t attr = v[slotz * 64 + 1];
        const int top = (512 - (v[0x8200 + slotz] >> 7)) & 511;
        // Its width goes on as it is: columns k steps out stand span * k / cols further. Rightwards a column ends where
        // the next begins, leftwards where the one before does.
        auto place = [&](int c) {
            const int d = span * (c - a.c) * 2 + (span < 0 ? -cols : cols);
            return a.x + d / (2 * cols);
        };
        const int slip = z.x - place(z.c);
        for (int c = z.c + 1; c < kCols; c++) {
            const int x = place(c) + slip;
            int size = span > 0 ? place(c + 1) - place(c) : place(c - 1) - place(c);
            if (size < 1) continue;
            size = std::min(size, 16);
            int ox = x;
            for (int i = 0; i < 16; i++) {
                if (!wide(size - 1, i)) continue;
                const int j = slot(ox++);
                if (j < 0) continue;
                for (int y = 0; y < 208; y++) {
                    const int line = ((top + y) & 511) - 16;
                    if (line < 0 || line >= 224) continue;
                    const int t = tile(f, c, y >> 4);
                    const int p = t > 0 ? ink(unsigned(t) | (attr & 0xF0u) << 12, attr & 1 ? 15 - i : i, y & 15) : 0;
                    if (p) {
                        pens[line][j] = uint16_t((attr >> 8) << 4 | p);
                        on = true;
                    }
                }
            }
        }
    }
}
} // namespace margin::spin
