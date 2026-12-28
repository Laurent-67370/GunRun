// SPDX-License-Identifier: GPL-3.0-only
// Still pictures one screen wide have nothing more to their sides: they go on turned round (lock.h, backdrop). Here:
// what stands with one and has to go on in the same way. Called once a frame when the other layers are found.
#pragma once
#include "scenes.h"

namespace margin::detail {
inline void stillBeside(
    const uint8_t *ram, const std::vector<uint8_t> &prog, const uint16_t *v, Fill &fill, int &count) {
    constexpr auto &at = game.at;
    // A few columns of foreground standing with a backdrop one screen wide (the pillar over M4's way up): they stop
    // where it stops, and go on turned round as it does. Their own map says which they are.
    for (const uint32_t obj : game.scroll) {
        const uint32_t d = rl(ram, obj + at.map);
        const int first = rw(ram, obj + at.first) + 1, C = s16(rw(ram, obj + at.column));
        if (count >= kL || d < 0x400 || d >= 0x100000 || (d & 1) || first < 1 || first > 349) continue;
        const uint32_t m = pl(prog, d);
        const int w = mapw(prog, d), h = maph(prog, d);
        if (!m || (m >> 16) >= game.banks || w < 1 || w > 8 || h < 1 || h > 32 || C < 0 || C + w > 20 ||
            (C > 3 && C + w < 17))
            continue;
        bool beside = false, taken = false;
        for (int i = 0; i < count; i++) {
            taken |= fill.L[i].first == first;
            for (const uint32_t o : game.scroll)
                beside |= fill.L[i].mirror && fill.L[i].first == rw(ram, o + at.first) + 1 && o != obj &&
                    rw(ram, o + at.x) == rw(ram, obj + at.x) && rw(ram, o + at.y) == rw(ram, obj + at.y) &&
                    first > fill.L[i].first;
        }
        const uint32_t base = resolve(prog, m);
        if (!beside || taken || s16(rw(ram, obj + at.x)) || base + 4u * w * h > prog.size() || !sized(prog, base, w, h))
            continue;
        Strip st[32];
        const int ns = strips(v, first, st);
        int oy = -1, same = 0, all = 0;
        for (int go = 0; go < 2; go++)
            for (int i = 0; i < ns; i++) {
                const int c = (st[i].x >> 4) - C;
                if ((st[i].x & 15) || c < 0 || c >= w) continue;
                for (int k = 0; k < st[i].rows && k < 32; k++) {
                    const int line = (st[i].y + 16 * k) & 511, q = st[i].n * 64 + 2 * k;
                    if (!v[q]) continue;
                    for (int r = 0; r < h && !go && oy < 0; r++)
                        if (v[q] == pw(prog, base + 4u * (uint32_t(c) * h + r))) oy = (line - 16 * r) & 511;
                    if (!go) continue;
                    const int r = ((line - oy) & 511) >> 4;
                    all++;
                    same += r < h && v[q] == pw(prog, base + 4u * (uint32_t(c) * h + r));
                }
            }
        if (all < 3 || same * 10 < all * 9) continue;
        auto &layer = fill.L[count++];
        layer.key = 0;
        layer.base = base;
        layer.first = first;
        layer.w = 20;
        layer.h = h;
        layer.X = 0;
        layer.oy = 0;
        layer.ok = true;
        layer.terrain = true;
        layer.mirror = true;
        layer.missed = 0;
        for (int j = 0; j < 8; j++) {
            const int c = (j < 4 ? j : j + 12) - C;
            layer.mrows[j] = h;
            layer.my[j] = oy;
            for (int k = 0; k < 32; k++) {
                const uint32_t p = base + 4u * (uint32_t(c) * h + k);
                const bool in = c >= 0 && c < w && k < h;
                layer.mt[j][k] = in ? pw(prog, p) : 0;
                layer.ma[j][k] = in ? pw(prog, p + 2) : 0;
            }
        }
    }
}

inline void stillSkies(const uint16_t *v, Fill &fill, int &count) {
    // The skies of Mission 5's ending are still pictures one screen wide. Only the strip of cloud in front has a map
    // (20 columns, two or three rows); every ring that stands as it does goes on turned round, that one too.
    bool still = false;
    for (int i = 0; i < count; i++)
        still |= fill.L[i].w == 20 && fill.L[i].h < 8 && fill.L[i].X == 0 && fill.L[i].first != 1;
    if (still)
        for (const int first : game.stillRings) {
            int taken = -1;
            bool other = false;
            for (int i = 0; i < count; i++)
                if (std::abs(fill.L[i].first - first) < 20) {
                    if (fill.L[i].first == first && fill.L[i].w == 20 && fill.L[i].h < 8)
                        taken = i;
                    else
                        other = true;
                }
            if (other || (taken < 0 && count >= kL)) continue;
            bool whole = true;
            int ink = 0;
            for (int i = 0; i < 20 && whole; i++) {
                const int b = v[0x8200 + first + i];
                whole = !(b & 64) && (b & 63) >= 32 && (v[0x8400 + first + i] >> 7) == 16 * i &&
                    (b >> 7) == (v[0x8200 + first] >> 7);
                for (int k = 0; k < 32 && whole; k++) ink += v[(first + i) * 64 + 2 * k] != 0;
            }
            if (!whole || !ink) continue;
            auto &layer = fill.L[taken < 0 ? count++ : taken];
            layer.key = 0;
            layer.base = 0;
            layer.first = first;
            layer.w = 20;
            layer.h = 32;
            layer.X = 0;
            layer.oy = 0;
            layer.ok = true;
            layer.terrain = true;
            layer.mirror = true;
            layer.repeat = layer.loop = false;
            layer.missed = 0;
            for (int c = 0; c < 8; c++) {
                const int q = first + (c < 4 ? c : c + 12);
                layer.mrows[c] = 32;
                layer.my[c] = (512 - (v[0x8200 + q] >> 7)) & 511;
                for (int k = 0; k < 32; k++) {
                    layer.mt[c][k] = v[q * 64 + 2 * k];
                    layer.ma[c][k] = v[q * 64 + 2 * k + 1];
                }
            }
        }
}
} // namespace margin::detail
