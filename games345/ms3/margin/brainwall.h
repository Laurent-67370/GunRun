#pragma once
// The M5 brain room: its front cables past map column 29, for 40 pixels (palette indices, 0 = nothing), made at run
// time from the room's own cable (no pixels are kept here). The numbers below are the lengths, steps and rows that fit
// best.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace brainwall {
inline thread_local uint16_t front[272][40];
inline thread_local bool ready = false;

// word(address): the program's word. pixel(tile, x, y): a tile's colour number. false: the data is not there.
template <class Word, class Pixel> bool make(Word word, Pixel pixel, uint32_t tiles) {
    constexpr uint32_t kMap = 0x2295d8;
    constexpr int W = 480, H = 272, EXT = 40, DARK = 0x1c9;
    constexpr int TOP = 72, LEN = 45;        // The rows where the whole cable shows; its repeat
    constexpr int PERIOD = 6, DROP = 2;      // The brown tube: repeat and fall
    constexpr int FS = 19, FQ = 4, FY = 214; // The floor's cables: step, rise, first row
    // columns 474..479
    constexpr int tubeRows[PERIOD][2] = {{171, 185}, {172, 186}, {173, 187}, {173, 187}, {174, 188}, {174, 189}};
    std::vector<std::array<uint16_t, W + EXT>> S(H); // The room's own columns 0..29, and the floor carried on
    for (int c = 0; c < 30; c++)
        for (int r = 0; r < 17; r++) {
            const uint32_t at = kMap + 4u * (c * 17 + r);
            const uint16_t t = word(at), a = word(at + 2);
            const uint32_t tile = t | uint32_t(a & 0xF0) << 12;
            const bool solid = (a & 0xF0) == 0x60;
            if (t && !solid && tile >= tiles) return false;
            for (int y = 0; y < 16; y++)
                for (int x = 0; x < 16; x++) {
                    const int k = !t ? 0 : solid ? 0xf : pixel(tile, a & 1 ? 15 - x : x, a & 2 ? 15 - y : y);
                    S[16 * r + y][16 * c + x] = uint16_t(k ? (a >> 8) << 4 | k : 0);
                }
        }
    int E[152] = {}; // The main cable's left edge, row by row
    for (int y = 36; y < 152; y++) {
        int x = 400;
        while (x < W && !S[y][x]) x++;
        if (x == W) return false;
        E[y] = x;
    }
    auto M = [&](int y) -> double { // That edge, smoothed, then its curve carried up
        y = std::min(y, 148);
        if (y >= 44) {
            int sum = 0, n = 0;
            for (int q = std::max(44, y - 3); q <= std::min(151, y + 3); q++) sum += E[q], n++;
            return double(sum) / n;
        }
        return 478 + (44 - y) * .17 - double((44 - y) * (44 - y)) * .0012;
    };
    auto rib = [&](int v, int k) -> int {
        const int y = TOP + ((v % LEN) + LEN) % LEN, x = E[y] + k;
        const int c = x >= 0 && x < W ? S[y][x] : DARK;
        return c ? c : DARK;
    };
    auto dim = [](int c, int n) -> int { // n steps darker along the cables' own ramp
        constexpr int ramp[8] = {0x1cb, 0x1c3, 0x1c4, 0x1c5, 0x1c6, 0x1c7, 0x1c8, 0x1c9};
        // The nearest of the ramp
        if (c == 0x1cd)
            c = 0x1c4;
        else if (c == 0x1ce || c == 0x1cf)
            c = 0x1c5;
        int i = 0;
        while (i < 7 && ramp[i] != c) i++;
        return ramp[std::min(7, i + n)];
    };
    for (int y = 0; y < H; y++)
        for (int x = 0; x < EXT; x++) front[y][x] = W + x >= M(y) + 3 || y > 44 ? DARK : 0;
    // The cables, back to front: {behind the main one by, never nearer than, phase, shade}
    constexpr int cables[6][4] = {
        {49, 514, 9, 2}, {37, 503, 21, 1}, {29, 495, 5, 2}, {20, 486, 14, 1}, {11, 0, 26, 0}, {0, 0, 33, 0}};
    for (int i = 0; i < 6; i++)
        for (int y = 0; y < 232; y++) {
            const int off = cables[i][0], stop = cables[i][1], ph = cables[i][2], n = cables[i][3];
            const double path = stop ? std::max(M(std::min(y, 150)) + off, double(stop))
                : off                ? M(std::min(y, 125)) + off
                                     : M(y);
            const int x0 = int(std::nearbyint(path));
            for (int k = -1; k < 8; k++) {
                const int x = x0 + k - W;
                if (x >= 0 && x < EXT) front[y][x] = uint16_t(k == -1 || k == 7 ? DARK : dim(rib(y - TOP + ph, k), n));
            }
        }
    for (int y = 188; y < H; y++)
        for (int x = 0; x < EXT; x++) // under the brown tube they are in its shadow
            if (front[y][x] != DARK) front[y][x] = uint16_t(dim(front[y][x], 1 + (y > 198) + (y > 208)));
    for (int x = W; x < W + EXT; x++) { // The floor's cables run on, rising as in the room
        const int up = (x - W) * FQ / FS;
        for (int y = FY - 12; y < H; y++) S[y][x] = S[std::min(H - 1, y + FQ)][x - FS];
        for (int y = FY - up; y < H; y++) {
            if (S[y][x] && S[y][x] != DARK)
                front[y][x - W] = S[y][x];
            else if (y >= FY + 4)
                front[y][x - W] = DARK;
        }
    }
    for (int x = 0; x < EXT; x++) { // The brown tube, over them
        const int n = x / PERIOD + 1, xs = W + x - n * PERIOD, dark = x / 22;
        const int a = tubeRows[xs - (W - PERIOD)][0], b = tubeRows[xs - (W - PERIOD)][1];
        for (int y = a - 1; y < b; y++) {
            const int Y = y + n * DROP;
            if (Y < H) front[Y][x] = uint16_t(y < a ? DARK : dark ? dim(S[y][xs], dark) : S[y][xs]);
        }
    }
    return true;
}
} // namespace brainwall
