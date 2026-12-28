#pragma once
// SPDX-License-Identifier: GPL-3.0-only
// Mission 2's ice cave ends to the right in a bank of snow like the slide it begins with: the slide itself, turned
// round, its edge brought together line by line into 48 columns. Only the slide's tiles and that edge are kept here
// The pixels are the game's own.
#include <cstdint>

namespace bank {
constexpr int H = 288, W = 144;

struct Strip {
    int x, y, rows;
    uint16_t tile[17];
};

constexpr Strip strips[] = {
    {0, 0, 17,
        {0xe4c2, 0xe4c3, 0xe4c4, 0xe4c5, 0xe4c6, 0xe4c7, 0xe4c8, 0xe4c9, 0xe4ca, 0xe4cb, 0xe4cc, 0xe4cd, 0xe4ce, 0xe4cf,
            0xe4d0, 0xe4d1, 0xe4d2}},
    {16, 0, 17,
        {0xe4d3, 0xe4d4, 0xe4d5, 0xe4d6, 0xe4d7, 0xe4d8, 0xe4d9, 0xe4da, 0xe4db, 0xe4dc, 0xe4dd, 0xe4de, 0xe4df, 0xe4e0,
            0xe4e1, 0xe4e2, 0xe4e3}},
    {32, 16, 16,
        {0xe4e4, 0xe4e5, 0xe4e6, 0xe4e7, 0xe4e8, 0xe4e9, 0xe4ea, 0xe4eb, 0xe4ec, 0xe4ed, 0xe4ee, 0xe4ef, 0xe4f0, 0xe4f1,
            0x0, 0xe4f2}},
    {48, 32, 15,
        {0xe4f3, 0xe4f4, 0xe4f5, 0xe4f6, 0xe4f7, 0xe4f8, 0x0, 0xe4f9, 0xe4fa, 0xe4fb, 0xe4fc, 0xe4fd, 0xe4fe, 0x0,
            0xe4ff}},
    {64, 35, 12, {0xe500, 0x0, 0xe501, 0xe502, 0xe503, 0xe504, 0x0, 0xe505, 0xe506, 0xe507, 0xe508, 0xe509}},
    {80, 83, 9, {0xe50a, 0xe50b, 0xe50c, 0x0, 0x0, 0xe50d, 0xe50e, 0xe50f, 0xe510}},
    {96, 94, 8, {0xe511, 0xe512, 0x0, 0x0, 0x0, 0xe513, 0xe514, 0xe515}},
    {112, 96, 8, {0xe516, 0xe517, 0x0, 0x0, 0x0, 0x0, 0xe518, 0xe519}},
    {128, 105, 1, {0xe51a}},
    {128, 199, 1, {0xe51b}},
};
constexpr int edge[][2] = {{0, 24}, {24, 31}, {40, 46}, {56, 57}, {88, 72}, {104, 92}, {112, 60}, {122, 24}, {136, 31},
    {160, 63}, {184, 98}, {208, 126}, {216, 110}, {224, 70}, {236, 30}, {288, 22}};

// pixel(tile, x, y); line 0 is the screen's line -15
template <class Pixel> inline void make(uint8_t (&made)[H][48], Pixel pixel) {
    static thread_local uint8_t G[H][W];
    for (auto &r : G)
        for (auto &c : r) c = 0;
    for (const Strip &s : strips)
        for (int r = 0; r < s.rows; r++)
            if (s.tile[r])
                for (int y = 0; y < 16; y++)
                    for (int x = 0; x < 16; x++) {
                        const int c = pixel(0x30000u | s.tile[r], x, y), Y = s.y + 16 * r + y;
                        if (c && Y < H && s.x + x < W) G[Y][s.x + x] = uint8_t(c);
                    }
    for (int y = 0; y < H; y++) {
        int k = 0;
        while (y >= edge[k + 1][0]) k++;
        const int d = edge[k + 1][0] - edge[k][0], n = (edge[k + 1][1] - edge[k][1]) * (y - edge[k][0]);
        const int s = edge[k][1] + (n >= 0 ? n / d : -((d - 1 - n) / d)), t = 20 + (s - 20) * 26 / 108;
        for (int i = 0, gap = 0; i < 48; i++) {
            const int u = s - t + i;
            int c = u >= 0 && u < W ? G[y][u] : 0;
            gap = c ? 0 : gap + 1;
            if (i < t - 8) {
                if (!c) c = G[y][u > 9 ? u - 9 : 0];
                if (!c) c = G[y][5 + i % 12];
            } else if (gap > 3) {
                for (; i < 48; i++) made[y][47 - i] = 0;
                break;
            }
            made[y][47 - i] = uint8_t(c);
        }
    }
}
} // namespace bank
