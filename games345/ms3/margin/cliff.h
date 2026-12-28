#pragma once

// SPDX-License-Identifier: GPL-3.0-only
// Mission 4's pyramid climb: the hill (map 317b3c) starts at the old picture's edge, sky beside it. It goes on down its
// slope: rock from 256 pixels further along the same map, the grass rim from the slope beside it, 48 left and 16 down,
// joined along the least visible cuts. Only the cuts are kept here; the pixels are the game's
// own.
namespace cliff {
constexpr int along = 256;
constexpr const char *right = // lines 336-511: the map's own again from column 32 + this
    "ihgffedcba9876543211111111111111111111111111111111111111111111111111111111111111111111111111111111111112345677789a"
    "bbcddeeeddcdcdefghijijjjiijjjjjjjjjjijihgfedcba987654321111111";
constexpr const char *rim = // columns -16..31: depth of the grass, 6 + this
    "a98999887667655543221212123210001234566556543343";
constexpr int outline[48] = {348, 348, 348, 347, 347, 347, 346, 346, 345, 345, 345, 344, 344, 343, 342, 341, 341, 339,
    337, 336, 337, 336, 335, 336, 336, 335, 333, 334, 335, 334, 335, 334, 335, 333, 334, 332, 333, 331, 332, 333, 332,
    331, 332, 333, 333, 332, 331, 332};
constexpr const char *above = // columns 0-39: the map's own again from line 512 + this
    "0000000000000000000000000000000000000000";
constexpr const char *crest = // lines 296-335: the map's own from column 32 + this
    "0000000000000000000000000000000000000011";
constexpr const char *beside = // lines 512-767: the map's own again from column this
    "000000000000000000123456665666543456789abcdefeffedcba9aaaaba9987676555433234567899abcbba98765445432100012101122234"
    "3344454555543456678899abcdedcba989aba9abbabbccbbba98765443221001001012100122210000123456788789876566789aabccbbbccc"
    "babbaa989abbcbcbbbcba9876555";
constexpr int lip[12][2] = {{332, 320}, {332, 319}, {332, 317}, {331, 318}, {331, 319}, {331, 318}, {330, 319},
    {330, 318}, {329, 319}, {329, 317}, {329, 318}, {328, 316}};

inline int digit(char h) { return h <= '9' ? h - '0' : h - 'a' + 10; }

// The map pixel shown at (u, y): 1 (in su, sv), -1 nothing there
inline int source(int u, int y, int &su, int &sv) {
    su = u;
    sv = y;
    if (u >= 32 && u < 44 && y >= lip[u - 32][0] &&
        y < lip[u - 32][0] + "788987876542"[u - 32] - '0') { // The map's bare lip: tufts from up the slope
        su = u + 24;
        sv = y - lip[u - 32][0] + lip[u - 32][1];
        return 1;
    }
    if (y >= 512) {
        if (u < 0 || (u < 40 && y < 512 + digit(above[u]))) {
            if (u < 32 + digit(right[175])) su = u + along;
        } else if (y < 768 && u < digit(beside[y - 512]))
            su = u + along;
        return 1;
    }
    if (u >= 32 + (y >= 336 ? digit(right[y - 336]) : y >= 296 ? digit(crest[y - 296]) : 0)) return 1;
    if (y < 336 && u >= 32) {
        su = u + 48;
        sv = y - 16;
        return 1;
    }
    if (u < 32) {
        const int k = u + 16;
        if (y < outline[k]) return -1;
        if (y < outline[k] + digit(rim[k]) + 6) {
            su = u + 48;
            sv = y - 16;
            return 1;
        }
    }
    su = u + along;
    return 1;
}
} // namespace cliff
