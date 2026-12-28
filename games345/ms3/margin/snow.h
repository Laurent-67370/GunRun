#pragma once
// Mission 2's ice cave: the snow slide that closes the cave's left end is drawn from the old picture's edge on and the
// ROM has no more of it. 48 more columns are made from patches of its own plain snow (colours 1..8, never its rocks and
// logs), joined along the least visible cut. Only the patches' places are kept here, found once by a search; the pixels
// are read from the game's sprites.
#include <algorithm>
#include <cstdint>

namespace snow {
constexpr int B = 18, O = 6, ST = B - O, H = 272, W = 48, SW = 64;

struct Patch {
    uint8_t sx;
    int16_t sy;
    uint8_t flip;
};

constexpr Patch patches[] = {
    {0, 13, 0},
    {0, 13, 1},
    {0, 14, 0},
    {0, 125, 1},
    {46, 82, 1},
    {0, 59, 1},
    {12, 19, 1},
    {46, 84, 1},
    {0, 96, 1},
    {9, 19, 1},
    {21, 144, 1},
    {21, 153, 1},
    {1, 214, 1},
    {2, 245, 1},
    {12, 19, 1},
    {36, 198, 0},
    {4, 94, 0},
    {7, 157, 0},
    {6, 57, 0},
    {0, 243, 0},
    {0, 13, 1},
    {1, 254, 1},
    {0, 13, 0},
    {1, 100, 1},
    {9, 53, 0},
    {0, 154, 1},
    {0, 19, 0},
    {37, 70, 0},
    {26, 194, 0},
    {7, 137, 0},
    {3, 135, 1},
    {9, 148, 0},
    {26, 194, 0},
    {46, 197, 1},
    {26, 195, 0},
    {45, 197, 1},
    {46, 93, 0},
    {9, 18, 0},
    {46, 73, 1},
    {0, 51, 0},
    {0, 63, 0},
    {12, 55, 0},
    {45, 89, 1},
    {0, 254, 1},
    {0, 15, 1},
    {12, 19, 1},
    {22, 140, 1},
    {22, 152, 0},
    {45, 199, 1},
    {4, 254, 1},
    {0, 14, 0},
    {33, 67, 0},
    {0, 137, 0},
    {13, 135, 1},
    {12, 148, 1},
    {27, 194, 1},
    {0, 214, 1},
    {1, 125, 1},
    {9, 152, 0},
    {4, 254, 1},
    {2, 15, 0},
    {36, 68, 0},
    {0, 50, 1},
    {0, 62, 1},
    {0, 125, 1},
    {44, 82, 1},
    {45, 93, 1},
    {0, 14, 0},
    {12, 19, 0},
    {0, 212, 0},
    {21, 153, 0},
    {45, 199, 1},
    {0, 96, 1},
    {0, 97, 1},
    {37, 68, 1},
    {36, 198, 0},
    {1, 124, 1},
    {46, 70, 1},
    {46, 70, 1},
    {36, 196, 1},
    {24, 151, 0},
    {9, 152, 1},
    {0, 91, 1},
    {1, 100, 1},
    {9, 53, 0},
    {1, 215, 1},
    {12, 62, 1},
    {13, 135, 0},
    {1, 135, 1},
    {0, 153, 1},
    {3, 254, 0},
    {0, 13, 1},
};
constexpr int lum[16] = {0, 61, 72, 85, 101, 120, 141, 154, 168, 176, 29, 50, 66, 90, 106, 122};

inline void cut(const int (*cost)[O], int n, int *path) {
    int D[B][O];
    std::copy_n(cost[0], O, D[0]);
    for (int r = 1; r < n; r++)
        for (int c = 0; c < O; c++) {
            int m = D[r - 1][c];
            if (c) m = std::min(m, D[r - 1][c - 1]);
            if (c < O - 1) m = std::min(m, D[r - 1][c + 1]);
            D[r][c] = cost[r][c] + m;
        }
    int c = int(std::min_element(D[n - 1], D[n - 1] + O) - D[n - 1]);
    path[n - 1] = c;
    for (int r = n - 2; r >= 0; r--) {
        int best = std::max(0, c - 1);
        for (int k = best + 1; k < std::min(O, c + 2); k++)
            if (D[r][k] < D[r][best]) best = k;
        path[r] = c = best;
    }
}

// source: the slide's first 64 columns, H lines; made: W columns
inline void make(const uint8_t (*G)[SW], uint8_t (*made)[W]) {
    static thread_local uint8_t C[H][W + O];
    for (int y = 0; y < H; y++) {
        std::fill_n(C[y], W, uint8_t(0));
        std::copy_n(G[y], O, C[y] + W);
    }
    const Patch *next = patches;
    for (int dx = W - ST; dx > -ST; dx -= ST)
        for (int dy = 0; dy < H - O; dy += ST) {
            const Patch &k = *next++;
            const int h = std::min(B, H - dy);
            auto p = [&](int x, int y) { return G[k.sy + y][k.sx + (k.flip ? B - 1 - x : x)]; };
            auto at = [&](int x, int y) -> int { return dx + x < 0 ? 0 : C[dy + y][dx + x]; };
            bool keep[B][B] = {};
            int cost[B][O], path[B];
            for (int y = 0; y < h; y++)
                for (int i = 0; i < O; i++) {
                    const int d = lum[at(ST + i, y)] - lum[p(ST + i, y)];
                    cost[y][i] = d * d;
                }
            cut(cost, h, path);
            for (int y = 0; y < h; y++)
                for (int i = path[y]; i < O; i++) keep[y][ST + i] = true;
            if (dy) {
                for (int x = 0; x < B; x++)
                    for (int i = 0; i < O; i++) {
                        const int have = at(x, i), d = lum[have] - lum[p(x, i)];
                        cost[x][i] = have ? d * d : 0;
                    }
                cut(cost, B, path);
                for (int x = 0; x < B; x++)
                    for (int i = 0; i < std::min(path[x], h); i++) keep[i][x] = true;
            }
            for (int y = 0; y < h; y++)
                for (int x = 0; x < B; x++)
                    if (dx + x >= 0 && dx + x < W && (!keep[y][x] || !C[dy + y][dx + x])) C[dy + y][dx + x] = p(x, y);
        }
    // Its last 16 columns pass over into the slide's first ones turned round (colours 1..8 are steps of brightness): no
    // line where the two meet
    constexpr uint8_t dither[4] = {2, 10, 14, 6};
    for (int y = 0; y < H; y++)
        for (int d = 0; d < 16; d++) {
            uint8_t &c = C[y][W - 1 - d];
            if (const int own = G[y][d]; own && own <= 8 && c <= 8)
                c = uint8_t((own * (16 - d) + c * d + dither[(d + 2 * y) & 3]) / 16);
        }
    for (int y = 0; y < H; y++) std::copy_n(C[y], W, made[y]);
}
} // namespace snow
