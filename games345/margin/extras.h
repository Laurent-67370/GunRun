// SPDX-License-Identifier: GPL-3.0-only
// Display-only continuation. Match two adjacent strips in the current picture;
// never borrow animation from an earlier frame or consume a hardware slot.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "layer.h"

namespace fxedge {
struct Strip {
    int x, y, rows;
    const uint16_t *words;

    bool same(const Strip &strip) const {
        return rows && rows == strip.rows && !std::memcmp(words, strip.words, 4 * rows);
    }
};

struct Extra {
    int x, y, rows, priority;
    uint16_t words[64];
    uint32_t lines = ~0u;
    const uint8_t *made = nullptr;
    const uint8_t *own = nullptr;
    const uint32_t *inks = nullptr;
    uint8_t soft = 0;
}; // own: 16 colours of its own (big-endian words) instead of a palette;

// lines: which of the first 32 are drawn; made: 48 columns of its own pixels instead of tiles;
// inks: colours kept from before, the words' palettes count in them; soft: it is fading, so much of 255 is left
// Right then left, including the eight masked pixels on either side.
inline int slot(int x) {
    if (x >= 312 && x < 360) return x - 312;
    return x >= -40 && x < 8 ? 48 + x + 40 : -1;
}

inline thread_local int owner[2][96];
inline thread_local Extra extra[96];
inline thread_local int count;
inline thread_local uint32_t rgb[224][96];
inline thread_local int pri[224][96], live[224][96];
// A fading pixel (0: solid), and what lies under it
inline thread_local uint8_t soft[224][96];
inline thread_local uint32_t under[224][96];
inline thread_local int underPri[224][96];
// columns the game clipped at the edge, on the line being drawn
inline thread_local Extra pre[96];
inline thread_local int npre;

// Static multi-strip object anchored to a measured scenery layer. Require a
// current matching strip whenever any part intersects the original picture.
// Once fully outside, the verified world position carries it out of the margin.
template <class Word>
inline void fixed(const uint16_t *v, Word word, uint32_t address, int x, int y, int attr, int first, int end) {
    if (x < -120 || x >= 360 || first < 1 || end > 381 || first >= end) return;
    const int groups = word(address) >> 8;
    if (groups < 1 || groups > 8) return;
    Extra parts[12]{};
    int size = 0, priority = first, visible = 0, shift = 0;
    address += 2;
    for (int g = 0; g < groups; g++) {
        const int dx = int16_t(word(address)), dy = int16_t(word(address + 2));
        const int dims = word(address + 4), cols = dims >> 8, rows = dims & 255;
        if (!cols || !rows || rows > 8 || size + cols > 12) return;
        address += 6;
        for (int c = 0; c < cols; c++) {
            auto &part = parts[size++];
            part.x = x + dx + 16 * c;
            part.y = (y - dy) & 511;
            part.rows = rows;
            for (int k = 0; k < rows; k++, address += 2) {
                part.words[2 * k] = word(address);
                part.words[2 * k + 1] = attr;
            }
            if (part.x + 16 <= 8 || part.x >= 312) continue;
            // The foreground can shake ahead of its map. Resolve a common
            // vertical offset from the live object, not a previous picture.
            int found = 0, best = 17;
            for (int n = first; n < end; n++) {
                if ((v[0x8200 + n] & 127) != rows || (v[0x8000 + n] & 4095) != 4095) continue;
                if ((v[0x8400 + n] >> 7) != (part.x & 511)) continue;
                const int delta = ((256 - (v[0x8200 + n] >> 7) - part.y) & 511) - 256;
                if (std::abs(delta) > 16 || (visible && delta != shift) || std::abs(delta) > best) continue;
                if (std::memcmp(v + 64 * n, part.words, 4 * rows)) continue;
                found = n;
                best = std::abs(delta);
                shift = delta;
            }
            if (!found) return;
            priority = std::max(priority, found);
            visible++;
        }
    }
    if (count + size - visible > 96) return;
    for (int i = 0; i < size; i++) {
        auto &part = parts[i];
        if (part.x + 16 <= -40 || part.x >= 360 || (part.x + 16 > 8 && part.x < 312)) continue;
        part.priority = priority;
        part.y = (part.y + shift) & 511;
        extra[count++] = part;
    }
}

// Not used by any game at present
template <int First, int End, int Palette> inline void begin(const uint16_t *v) {
    static_assert(First > 0 && First < End && End <= 381 && Palette >= 0 && Palette < 256);
    count = 0;
    Strip s[End + 1]{};
    for (int n = First; n < End; n++) {
        const int t = v[0x8200 + n], h = t & 63, x = v[0x8400 + n] >> 7;
        if ((t & 64) || !h || h > 8 || x >= 312 || (v[0x8000 + n] & 4095) != 4095) continue;
        const auto *data = v + 64 * n;
        bool valid = true, ink = false;
        for (int j = 0; j < h; j++) {
            valid &= (data[2 * j + 1] & 0xff0c) == (Palette << 8);
            ink |= data[2 * j] != 0;
        }
        if (valid && ink) s[n] = {x, (-(t >> 7)) & 511, h, data};
    }
    for (int n = First; n < End; n++) {
        const auto &edge = s[n];
        if (edge.x < 296) continue;
        for (int step : {-1, 1}) {
            const auto &left = s[n - step];
            if (!left.rows || left.x + 16 != edge.x) continue;
            // Require agreement on the entire visible continuation, including
            // its length. Two copies can share a first strip but diverge later.
            int match = 0, length = 0;
            for (int m = First; m < End; m++) {
                const auto &mid = s[m];
                if (mid.x + 32 >= edge.x || !edge.same(mid) || !left.same(s[m - step])) continue;
                if (s[m - step].x + 16 != mid.x || ((s[m - step].y - mid.y - left.y + edge.y) & 511)) continue;
                int len = 0;
                for (int j = 1; j <= 3 && edge.x + 16 * j < 360; j++) {
                    const int id = m + j * step;
                    if (id < First || id >= End) break;
                    const auto &next = s[id];
                    if (!next.rows || next.x != mid.x + 16 * j || std::abs(((next.y - mid.y + 256) & 511) - 256) > 32)
                        break;
                    if (match && j <= length) {
                        const auto &prior = s[match + j * step];
                        if (!next.same(prior) || ((next.y - mid.y - prior.y + s[match].y) & 511)) {
                            len = -1;
                            break;
                        }
                    }
                    len = j;
                }
                if (!len || (match && len != length)) {
                    match = 0;
                    break;
                }
                match = m;
                length = len;
            }
            if (!match || count + length > 96) continue;
            for (int j = 1; j <= length; j++) {
                int id = match + j * step, x = edge.x + 16 * j;
                const auto &next = s[id];
                int dy = ((next.y - s[match].y + 256) & 511) - 256;
                auto &e = extra[count++];
                e.x = x;
                e.y = (edge.y + dy) & 511;
                e.rows = next.rows;
                e.priority = n;
                std::copy_n(next.words, 2 * e.rows, e.words);
            }
        }
    }
}

template <class Pixel, class Colour>
inline void line(int row, int scan, const uint8_t *sprites, uint32_t tiles, Pixel pixel, Colour colour) {
    std::copy_n(owner[scan & 1], 96, live[row]);
    std::fill_n(rgb[row], 96, 0u);
    std::fill_n(pri[row], 96, 0);
    std::fill_n(soft[row], 96, uint8_t(0));
    if (!count && !npre) return;
    if (!sprites) return;
    for (int i = 0; i < count + npre; i++) {
        const auto &e = i < count ? extra[i] : pre[i - count];
        int y = (scan - e.y) & 511;
        if (y >= 16 * e.rows || (y < 32 && !(e.lines >> y & 1))) continue;
        const auto *cell = e.words + 2 * (y >> 4);
        int attr = cell[1];
        uint32_t tile = cell[0] | ((attr & 0xf0) << 12);
        if (tile >= tiles) continue;
        for (int x = 0; x < (e.made ? 48 : 16) && e.x + x < 360; x++) {
            const int j = slot(e.x + x);
            if (j < 0) continue;
            const int ink = e.made
                ? e.made[48 * y + x]
                : pixel(sprites + 128 * tile, (attr & 1) ? 15 - x : x, (y & 15) ^ ((attr & 2) ? 15 : 0));
            if (ink && owner[scan & 1][j] < e.priority && pri[row][j] <= e.priority) {
                if (e.soft && !soft[row][j]) under[row][j] = rgb[row][j], underPri[row][j] = pri[row][j];
                soft[row][j] = e.soft;
                pri[row][j] = e.priority;
                rgb[row][j] = (e.inks ? e.inks[((attr >> 8) << 4) + ink]
                                      : colour(e.own ? 0x10000 | e.own[2 * ink] << 8 | e.own[2 * ink + 1]
                                                     : ((attr >> 8) << 4) + ink,
                                            e.x + x)) |
                    0xff000000u;
            }
        }
    }
}

// A picture exactly as wide as the old screen, made of twenty sprites side by side and standing still (the clouds
// over Mission 4's boss): its end columns go on turned round
inline void stillPicture(const uint16_t *v) {
    if (margin::fill.title || margin::fill.select) return;
    bool scene = false;
    for (const auto &layer : margin::fill.L) scene |= layer.ok;
    for (int n = 33; n + 20 <= 381; n++) {
        const int step = (v[0x8400 + n] >> 7) == 0 ? 16
            : (v[0x8400 + n] >> 7) == 304          ? -16
                                                   : 0,
                  pal = v[64 * n + 1] >> 8;
        if (!step) continue;
        bool ok = pal != 0;
        for (int i = 0; i < 20 && ok; i++) {
            const int q = n + i, t = v[0x8200 + q], h = t & 63;
            ok = !(t & 64) && h >= 1 && h <= 8 && (v[0x8000 + q] & 4095) == 4095 &&
                (v[0x8400 + q] >> 7) == (step > 0 ? 16 * i : 304 - 16 * i) && (t >> 7) == (v[0x8200 + n] >> 7) &&
                (v[64 * q + 1] >> 8) == pal;
        }
        for (int i = 0; i < margin::fill.n && ok; i++) {
            const int f = margin::fill.L[i].first;
            ok = n + 19 < f || n >= f + 32;
        }
        if (!ok) continue;
        if (!scene) break;
        for (int k = 0; k < 6 && count < 96; k++) {
            const int c = k < 3 ? k : 16 + k - 2, q = step > 0 ? n + c : n + 19 - c; // columns 0-2, 17-19
            Extra e{
                k < 3 ? -16 - 16 * c : 320 + 16 * (19 - c), (-(v[0x8200 + q] >> 7)) & 511, v[0x8200 + q] & 63, q, {}};
            for (int r = 0; r < e.rows; r++) {
                e.words[2 * r] = v[64 * q + 2 * r];
                e.words[2 * r + 1] = v[64 * q + 2 * r + 1] ^ 1;
            }
            extra[count++] = e;
        }
        n += 19;
    }
}
} // namespace fxedge
