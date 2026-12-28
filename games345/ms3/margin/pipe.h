#pragma once
// SPDX-License-Identifier: GPL-3.0-only
// Mission 3's undersea pipe: the rock it is set in stops at the old picture's edge and the ROM has no more of it. 48
// more columns from its own last 30, set twice and more, each time lowered a little, joined along the least visible
// cut. Only the cuts are kept here (from one of the pipe's eight pictures); the pixels are the
// game's own.
#include <cstdint>

namespace pipe {
constexpr int down[3] = {7, 0, 7};
constexpr const char *cut[3] = {
    // lines 16 to 239
    "676543212234565654322334567665544543221212345676543233232223456654321100011100123345456777656777777654321210001100"
    "12101211012343454544321110001000100111234567765432101000100001233445544543321001234556667654345667654433321000",
    "656765456543210121223434334554345445556655445676666565654321001223321100011000012334567677766543210000012232101221"
    "01000001000122121012100122211000100123344321010001000012334455554333221112345566676543456676544333210123332100",
    "676543212234565654322334567665544543221212345676543233232223456654321100011100123345456777656777777654321210001100"
    "12101211012343454544321110001000100111234567765432101000100001233445544543321001234556667654345667654433321000",
};

// source: the 64 columns of the picture's last four strips; made begins at its column 56
inline void make(const uint8_t (&source)[256][64], uint8_t (&made)[256][48]) {
    for (int y = 0; y < 256; y++)
        for (int i = 0; i < 48; i++) {
            const int line = y < 16 ? 0 : y > 239 ? 223 : y - 16;
            int k = 2;
            while (k >= 0 && i < 22 * k + cut[k][line] - '0') k--;
            const int from = k < 0 ? y : y - down[k];
            made[y][i] = source[from < 0 ? 0 : from][k < 0 ? 56 + i : 34 + i - 22 * k];
        }
}
} // namespace pipe
