// The later steps of the edge strips: finishing the canopy, the corner of the ruin and the climb.
static unsigned sr_seed2;

static int sr_r(int n) {
    sr_seed2 = sr_seed2 * 1664525u + 1013904223u;
    return (sr_seed2 >> 10) % n;
}

static void sr_polish(void) {
    sr_P(*leaves)[416] = sr->win[SR_J6];
    sr_seed2 = 233;
    // Shadow the plates from the projecting rail, break long uniform edges.
    for (int h = 0; h < 2; h++)
        for (int d = 2; d < 48; d++) {
            int hi = h ? 723 : 637;
            for (int i = 0; i < (hi == 637 ? 51 : 61); i++) {
                sr_P *p = &pass[1][d][hi + i];
                int a = *p & 15;
                if ((*p >> 4) != (hi == 637 ? 78 : 79) || a < 8 || a > 14) continue;
                int shade = (i >= 5 && i < 9 + (d % 11) / 4) + (i > 11 && d < sr_max(0, 14 - i / 3)) +
                    (i > 32 && d > 23 && i + d > 72);
                if (a > 8 && a <= 11 && shade) a = sr_max(8, a - shade);
                if (a == 10 && sr_r(10) == 0) a = 11;
                if (a >= 11 && sr_r(9) == 0) a--;
                if ((d + i * 3) % 27 < 4 && sr_r(4) == 0 && a == 9) a = 10;
                *p = (*p & ~15) | a;
            }
        }
    for (int j = 0; j < 33; j++) {
        int x = 3 + sr_r(39), y = 643 + sr_r(36);
        for (int k = 0, n = 1 + sr_r(5); k < n; k++) {
            sr_P *p = &pass[1][x + k][y - k / 3];
            if (*p == 0x4ea || *p == 0x4e9) *p = k ? 0x4e9 : 0x4eb;
        }
    }
    // Stagger short tapered grain and shadow the cap and vertical brace.
    sr_P(*wood)[320] = zones[2];
    for (int x = 1; x < 48; x++)
        for (int y = 122; y < 176; y++) {
            sr_P *p = &wood[x][y];
            if (*p < 0x3fb || *p > 0x3fe) continue;
            if (y < 130 + sr_r(3) || (x > 26 && x <= 29 && y > 132) || y > 171 + sr_r(4)) (*p)++;
        }
    for (int j = 0; j < 69; j++) {
        int x = 2 + sr_r(41), y = 131 + sr_r(42), n = 2 + sr_r(9);
        for (int k = 0; k < n && x + k < 48; k++) {
            if (x + k >= 18 && x + k <= 26) continue;
            sr_P *p = &wood[x + k][y + (k + 2) / 6];
            if (*p >= 0x3fc && *p <= 0x3fe) *p = (j % 3 ? 0x3fe : 0x3fc) + (k == n - 1);
        }
    }
    // Thin palm tips in three clusters, keeping the trunk in silhouette.
    sr_P(*fern)[320] = zones[1];
    for (int d = 3; d < 48; d++)
        for (int y = 149; y <= 210; y++) {
            int u = 48 + ((d < 19) ? 45 - d : 115 - d);
            int v = y + (d < 19 ? -3 : 4) + (d % 17) / 6;
            sr_P q = leaves[v][u];
            if (!q || q < 0x160 || q >= 0x1c0) continue;
            int center = y > 154 + (d % 7) && y < 183 + (d % 9);
            if ((center && (q & 15) <= 5 && sr_r(9) > 1) || ((fern[d][y] & 15) <= 2 && sr_r(4))) fern[d][y] = q;
        }
    for (int j = 0; j < 16; j++) {
        int x = 4 + sr_r(40), y = 158 + sr_r(13), dir = j % 2 ? 1 : -1;
        for (int k = 0; k < 7; k++) {
            int d = x + dir * (k * 2 / 3), v = y + k * k / 9;
            fern[d][v] = k < 3 ? 0x172 : 0x173;
            fern[d][v + 1] = k < 4 ? 0x173 : 0x174;
        }
    }
    // Weathering follows the roof drip line and the fasteners.
    sr_P(*bay)[320] = zones[3];
    for (int x = 3; x < 48; x++)
        for (int y = 88 + x * 3 / 10; y < 202; y++) {
            sr_P *p = &bay[x][y];
            int a = *p & 15;
            if (a < 3 || a > 8) continue;
            int streak = (x == 6 || x == 13 || x == 21 || x == 31 || x == 35);
            if (streak && (y % 37) < 19 && sr_r(6)) a++;
            if (y < 93 + x * 3 / 10 + sr_r(5)) a++;
            if (x >= 27 && x <= 33 && sr_r(6) == 0) a += sr_r(2) ? 1 : -1;
            if (x < 27 && sr_r(22) == 0) a--;
            if (x == 8 && y % 24 < 3) a = (y % 24 == 0 ? 5 : 8);
            *p = (*p & ~15) | sr_clamp(a, 3, 8);
        }
    for (int j = 0; j < 27; j++) {
        int x = 5 + sr_r(37), y = 99 + sr_r(87);
        for (int k = 0, n = 1 + sr_r(7); k < n; k++) {
            sr_P *p = &bay[x][y + k];
            if ((*p & 15) > 5 && (*p & 15) <= 8 && sr_r(5)) (*p)--;
        }
    }
}

static void sr_corner(void) {
    sr_P(*raw)[1360] = sr->rock; // The front map, read by sr_artist
    sr->seed = 624;
    for (int round = 0; round < 2; round++) {
        int m = round ? 3 : 6;
        sr_P(*src)[416] = sr->win[m == 6 ? SR_T6 : SR_I3];
#define FROM(x_, y_) (src[y_][368 + (x_)])
        if (m == 6) {
            for (int x = 0; x < 48; x++) {
                int k = x < 24 ? 24 : 48;
                for (int y = 48; y <= 102; y++) {
                    sr_P *p = &zones[3][x][y];
                    int rise = (y < 65 + x / 3) ? k * 7 / 24 : k / 3;
                    if (y < 81 + x / 3) {
                        *p = FROM(x - k, y - rise);
                        if (y < 56 + (x + 1) * 7 / 24)
                            *p = 0;
                        else if (!*p)
                            *p = 0x304;
                    } else if (y <= 84 + x / 3)
                        *p = 0x308;
                }
                for (int y = 84 + x / 3; y < 208; y++) {
                    sr_P *p = &zones[3][x][y];
                    if (x < 5) *p = FROM(x - 6, y);
                    if (x < 3 && y >= 195) *p = FROM(-1, y);
                    if (x >= 11 && x <= 26 && y < 165) {
                        int yy = y - 5;
                        *p = FROM(x - 28, yy);
                        if ((y == 117 || y == 118 || y == 157) && x > 11) *p = 0x307;
                    }
                }
                for (int y = 208; y < 262; y++) {
                    int v = y - (x + 2) / 4;
                    int p = 0x36d;
                    if (v < 208)
                        p = 0x318;
                    else if (v < 217)
                        p = sr_rnd(8) == 0 ? 0x36e : 0x36d;
                    else if (v < 220)
                        p = sr_rnd(3) ? 0x364 : 0x36d;
                    else if (v < 225)
                        p = 0x362 + sr_rnd(3);
                    else if (v < 230)
                        p = 0x363 + ((x + y) & 1);
                    else if (v < 238)
                        p = 0x361 + (sr_rnd(8) == 0);
                    else
                        p = 0x362 + (sr_rnd(4) == 0);
                    if (v >= 222 && v <= 248) {
                        int h = y - 233 - (x * 9 + 5) / 10;
                        if (h >= -1 && h <= 2) p = SR_LIST(0x364, 0x36d, 0x364, 0x364)[h + 1];
                        if (h > 2 && v < 237) p = 0x363 + ((x + y) & 1);
                    }
                    if (v == 222 || v == 225 || v == 239) p = 0x364;
                    if (y >= 230 && y < 234 && x > 9) p = 0x363 + ((x + y) & 1);
                    if (y >= 234 && y <= 238 && x > 12) p = 0x361 + (sr_rnd(6) == 0);
                    if (x < 7 && y >= 232 && y < 239 && y > 234 + x) p = FROM(-1, y);
                    if (x < 4 && y < 231 && sr_rnd(5) > x) p = FROM(-1, y - x / 3);
                    zones[3][x][y] = p;
                }
            }
            continue;
        }
        for (int x = 0; x < 48; x++)
            for (int y = 43; y < 208; y++) {
                sr_P *p = &pass[1][x][576 + y];
                if (y < 62) {
                    *p = FROM(x % 18 - 18, y);
                    continue;
                }
                if (y < 75) {
                    int n = y - 62;
                    *p = 0x4e0 + SR_LIST(1, 4, 3, 3, 3, 3, 4, 8, 1, 2, 1, 4, 8)[n];
                    if (n == 2 || n == 3 || n == 5 || n == 9) *p += (sr_rnd(6) == 0);
                    if (x == 14 || x == 15 || x == 39 || x == 40) *p = n == 1 ? 0x4e5 : 0x4e1;
                    continue;
                }
                if (y < 112) {
                    int a = 10;
                    if (y < 78 && x > 2) a = 9;
                    if (x > 4 && sr_rnd(16) == 0) a = 9 + sr_rnd(3);
                    if (x >= 21 && x <= 25) a = SR_LIST(8, 12, 11, 10, 9)[x - 21];
                    *p = 0x4e0 + a;
                    double d = hypot(x - 4., (y - 96) * 1.02);
                    int q = 1 + sr_rnd(2);
                    if (d < 20) q = 1;
                    if (d < 17) q = 8;
                    if (d < 16) q = (y < 96 ? 4 : 2);
                    if (d < 15) q = (y < 96 ? 3 : 1);
                    if (d < 14) q = 2 + (sr_rnd(8) == 0);
                    if (d < 11) q = 1;
                    if (d < 10) q = 8;
                    if (d < 9) q = y < 92 ? 4 : 2;
                    if (d < 8) q = 2;
                    if (d < 5) q = 1;
                    if (d < 4) q = 8;
                    if (d < 3) q = y < 96 ? 5 : 3;
                    if (d < 2) q = 2;
                    if (d >= 14 && d < 16 && y < 92 && x < 14) q = sr_rnd(4) ? 4 : 5;
                    if (d >= 8 && d < 9 && y < 94) q = 5;
                    if (y == 94 && x >= 3 && x <= 5) q = 6;
                    if (y == 95 && x == 3) q = 4;
                    if (d >= 19) {
                        q = 2 + (sr_rnd(5) == 0);
                        if ((x + y / 2) % 13 < 2) q = 1;
                        if (y < 82) q = 1;
                        if (x >= 29 && x <= 35) q = SR_LIST(8, 4, 3, 3, 2, 1, 8)[x - 29];
                    }
                    if (hypot(x - 14., y - 88.) <= 1.6) q = y == 87 ? 6 : y == 88 ? 4 : 8;
                    if (hypot(x - 16., y - 102.) <= 1.6) q = y == 101 ? 5 : y == 102 ? 3 : 8;
                    if (x < 3 && sr_rnd(4) > x) q = FROM(-1, y) & 15;
                    wreck[x][y - 75] = 0x4e0 + q;
                    // The live battery overlays its blank grey tile with a lighter hub.
                    *p = 0xa70 + SR_LIST(0, 4, 3, 3, 2, 6, 1, 1, 8)[q];
                } else {
                    for (int broken = 0; broken < 2; broken++) {
                        int yy = y;
                        if (y > 152 && y < 193) yy = y + sr_min(6, x / 5);
                        int k = x < 19 ? 24 : 50;
                        if (y >= 127 && y < 155) k = 46 + (x > 39 ? 10 : 0);
                        int h = yy;
                        if (y > 121 && y < 150) h += (int)(2 * sin(x * .3));
                        int a = (broken ? FROM(x - k, h) : raw[384 + x - k][576 + h]) & 15;
                        if (a < 8 || a > 14) a = 10;
                        if (y >= 171 && y < 208) {
                            int u = x + (y - 170) / 2;
                            a = (broken ? FROM(-1 - (u % 9), y) : raw[383 - u % 9][576 + y]) & 15;
                            if (u > 16 && u < 27) a = sr_max(8, a - 1);
                            if (u >= 27) a = sr_max(8, a - 2);
                            if (u == 17 || u == 27) a = 8;
                            if (y > 193 && x > 12) a = 9 + sr_rnd(2);
                        }
                        if (x < 6 && sr_rnd(7) > x) a = (broken ? FROM(-1, yy) : raw[383][576 + yy]) & 15;
                        if (y >= 112 && y <= 114) a = y == 112 ? 12 + sr_rnd(2) : 11 + sr_rnd(2);
                        if (broken)
                            wreck[x][y - 75] = 0x4f0 + a;
                        else
                            *p = 0x4f0 + a;
                    }
                }
            }
#undef FROM
    }
}

// The climb's two joins: pieces of the same rock face, cut along the rows in the table.
static void sr_climb(void) {
    sr_P(*rock)[1360] = sr->rock;
    static const unsigned char reach[] = {2, 3, 5, 6, 8, 6, 4, 3, 5, 7, 9, 7, 5, 4, 2, 3, 5, 4};
    for (int d = 0; d < 48; d++)
        for (int y = scn_cut_top[d]; y < scn_cut_bot[d]; y++) pass[1][d][y] = rock[69 + d][603 + y - 466];
    for (int i = 0; i < (int)(sizeof scn_trim / sizeof *scn_trim); i++) {
        int y = scn_trim[i];
        for (int d = 0; d < reach[y % 18]; d++) pass[1][d][y] = rock[383][y];
    }
    for (int d = 0; d < 48; d++) {
        for (int y = scn_left_top[d]; y < scn_left_bot[d]; y++) pass[0][d][y] = pass[1][d][y - 102];
    }
}
