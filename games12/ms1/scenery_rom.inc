// Makes Metal Slug 1's edge strips (pass, woods, wreck, zones) at the start from the player's own ROM. The steps come
// in a fixed order: quilting, zones, grove, canopy, finish, corner, climb. The pens come from the game's maps and
// tiles. Our own shading stays as rules. Needs s_spr, s_spr_tiles_mask, bus_peek16 and the arrays pass, woods, wreck
// and zones.
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "scenery_tables.h"
#include "scenery_grow.h"
#define SCN_HASH 0xc9ce29e4u // The checksum of the four finished arrays

typedef uint16_t sr_P;

typedef struct {
    sr_P rock[512][1360], backg[320][816];
    sr_P zrock[416][320], zbuf[1][48][320];
    sr_P win[6][320][416];
    sr_P gmap[320][384], cmap[320][448];
    uint32_t rgb[4096];
    int right, grown;
    unsigned seed;
} sr_mem;

static sr_mem *sr;
static int sr_blocks;

enum { SR_J1, SR_J6, SR_T3, SR_T6, SR_T5, SR_I3 };

static int sr_min(int a, int b) { return a < b ? a : b; }

static int sr_max(int a, int b) { return a > b ? a : b; }

static int sr_clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

#define SR_LIST(...)                                                                                                   \
    (const int[]) { __VA_ARGS__ }

// ---- Reading the ROM ----
static sr_P sr_tile_pen(uint32_t code, int flip, int bank, int x, int y) {
    int u = x & 15, v = y & 15;
    if (flip & 1) u = 15 - u;
    if (flip & 2) v = 15 - v;
    int k = s_spr[((size_t)(code & s_spr_tiles_mask) << 8) + 16 * v + u];
    return k ? (sr_P)(bank * 16 + k) : 0;
}

static sr_P sr_map_pen(uint32_t map, int x, int y) {
    int w = bus_peek16(map), h = bus_peek16(map + 2), c = x >> 4, r = y >> 4;
    if (c < 0 || c >= w || r < 0 || r >= h) return 0;
    uint32_t p = (((uint32_t)bus_peek16(map + 4) << 16) | bus_peek16(map + 6)) + 4u * (c * h + r);
    unsigned t = bus_peek16(p), a = bus_peek16(p + 2);
    return sr_tile_pen(t | ((a << 12) & 0xf0000u), a & 3, a >> 8, x, y);
}

static void sr_window(int n) {
    for (int y = 0; y < 320; y++)
        for (int x = 0; x < 416; x++) sr->win[n][y][x] = sr_map_pen(scn_win[n].map, scn_win[n].x + x, scn_win[n].y + y);
    for (int i = scn_win[n].first; i < scn_win[n].first + scn_win[n].runs; i++)
        for (int k = 0; k < scn_run[i].n; k++) {
            int c = scn_run[i].c + k, r = scn_run[i].r, bank = scn_run[i].bank;
            uint32_t t = scn_run[i].tile + (bank ? k : 0);
            for (int v = 0; v < 16; v++)
                for (int u = 0; u < 16; u++)
                    sr->win[n][16 * r + v][16 * c + u] = bank ? sr_tile_pen(t & 0xffffff, t >> 24, bank, u, v) : 0;
        }
}

// The colours, for comparing. The program ROM keeps them as five-bit R, G, B and looks up the hardware word at 0x2f30.
// The strips were made with this scaling.
static uint32_t sr_channel(int c, int dark) { return (2 * c + (dark ^ 1)) * 255 / 63; }

static void sr_palette(int first, int n) {
    for (int i = first; i < first + n; i++) {
        for (int k = 1; k < 16; k++) {
            uint32_t at = scn_pal[i].at + 4 * k;
            unsigned rg = bus_peek16(at), b = bus_peek16(at + 2) >> 8;
            unsigned index = ((rg >> 8 & 31) << 10) | ((rg & 31) << 5) | (b & 31);
            unsigned w = bus_peek16(0x2f30 + 2 * index), d = w >> 15 & 1;
            sr->rgb[scn_pal[i].bank * 16 + k] = 0xff000000u | sr_channel((w >> 7 & 0x1e) | (w >> 14 & 1), d) << 16 |
                sr_channel((w >> 3 & 0x1e) | (w >> 13 & 1), d) << 8 | sr_channel((w << 1 & 0x1e) | (w >> 12 & 1), d);
        }
    }
}

// ---- Quilting and joining ----
typedef struct {
    const sr_P *map;
    int height, left, right;
    sr_P *buf;
} sr_quilt;

static int sr_delta(sr_P a, sr_P b) {
    if (!a || !b) return a == b ? 0 : 50000;
    int i = sr->rgb[a], j = sr->rgb[b];
    int r = ((i >> 16) & 255) - ((j >> 16) & 255), g = ((i >> 8) & 255) - ((j >> 8) & 255), b0 = (i & 255) - (j & 255);
    return r * r + g * g + b0 * b0;
}

static sr_P sr_src(const sr_quilt *q, int s, int d, int y) {
    return q->map[(s ? q->right + d : q->left - d) * q->height + sr_clamp(y, 0, q->height - 1)];
}

static sr_P *sr_cell(const sr_quilt *q, int s, int d, int y) { return q->buf + (s * 48 + d) * q->height + y; }

static void sr_grow(const sr_quilt *q, int s, int top, int end) {
    for (int y = top; y < end; y += 8)
        for (int d = 1; d <= 48; d += 8) {
            int n = sr_min(end - y, 8);
            const signed char *g = scn_grow[sr->grown++];
            int bx = g[0], by = bx ? y + g[1] : 0;
            for (int j = 0; j < n; j++)
                for (int k = 0; k < 8; k++) {
                    sr_P a = sr_src(q, s, bx + k, by + j);
                    *sr_cell(q, s, d - 1 + k, y + j) = a ? a : sr_src(q, s, 0, y + j);
                }
        }
}

static void sr_beam(const sr_quilt *q, int side, int y0, int y1, int period) {
    for (int d = 1; d <= 48; d++)
        for (int y = y0; y <= y1; y++) {
            sr_P v = sr_src(q, side, (d - 1) % period + 1 - period, y);
            if (v) *sr_cell(q, side, d - 1, y) = v;
        }
}

static void sr_join(sr_P *strip, int height, int y, sr_P edge, sr_P inner) {
    if (!edge || !strip[y]) return;
    sr_P prev = edge;
    for (int d = 0; d < 5; d++) {
        sr_P *cur = &strip[d * height + y], next = strip[(d + 1) * height + y];
        if (!*cur || !next) break;
        static const int weight[] = {41, 31, 20, 12, 6};
        int w = weight[d];
        if (sr_delta(prev, *cur) < 400) w /= 2;
        sr_P best = *cur;
        int score = 2147483647;
#define SR_TEST(p_)                                                                                                    \
    do {                                                                                                               \
        sr_P p = (p_);                                                                                                 \
        if (p) {                                                                                                       \
            int cost = w * sr_delta(p, prev) + (90 - w) * sr_delta(p, *cur) + 10 * sr_delta(p, next);                  \
            if (cost < score) {                                                                                        \
                score = cost;                                                                                          \
                best = p;                                                                                              \
            }                                                                                                          \
        }                                                                                                              \
    } while (0)
        SR_TEST(*cur);
        SR_TEST(prev);
        SR_TEST(next);
        SR_TEST(inner);
        for (int k = -3; k <= 3; k++)
            if (y + k >= 0 && y + k < height) {
                SR_TEST(strip[d * height + y + k]);
                SR_TEST(strip[(d + 1) * height + y + k]);
            }
#undef SR_TEST
        *cur = best;
        prev = best;
    }
}

static void sr_artist(void) {
    sr_P(*rock)[1360] = sr->rock, (*backg)[816] = sr->backg;
    for (int x = 0; x < 512; x++)
        for (int y = 0; y < 1360; y++) rock[x][y] = sr_map_pen(0x92d94, x, y);
    for (int x = 0; x < 320; x++)
        for (int y = 0; y < 816; y++) backg[x][y] = sr_map_pen(0x92dc4, x, y);
    sr_palette(SCN_FRONT_PAL, SCN_FRONT_PALS);
    sr_quilt q = {&rock[0][0], 1360, 64, 383, &pass[0][0][0]};
    static const short left[] = {48, 336, 416, 526, 552, 768, 864, 1068, 1104, 1312, 1360};
    static const short right[] = {280, 352, 608, 688, 784, 992, 1088, 1312, 1360};
    for (int i = 0; i < 10; i++) sr_grow(&q, 0, left[i], left[i + 1]);
    for (int i = 0; i < 8; i++) sr_grow(&q, 1, right[i], right[i + 1]);
    sr_beam(&q, 0, 336, 362, 24);
    sr_beam(&q, 0, 390, 401, 24);
    sr_beam(&q, 0, 526, 550, 24);
    sr_beam(&q, 0, 781, 811, 24);
    sr_beam(&q, 0, 830, 855, 24);
    sr_beam(&q, 0, 1070, 1101, 24);
    sr_beam(&q, 1, 991, 1016, 28);
    sr_beam(&q, 1, 1017, 1049, 28);
    for (int d = 0; d < 48; d++)
        for (int y = 140; y < 280; y++) pass[1][d][y] = rock[384 + d][y];
    // Riveted retaining wall and struts behind the mountain battery.
    for (int d = 0; d < 48; d++)
        for (int y = 637; y < 688; y++) {
            int j = y - 637, r = (d + 9) % 26;
            int p = 10;
            if (r == 0 || r == 1 || r == 25)
                p = 8;
            else if (r == 2)
                p = 13;
            else if (r == 3 || r == 24)
                p = 9;
            else if ((r == 5 || r == 21) && (j % 12 == 4))
                p = 13;
            else if ((r == 5 || r == 21) && (j % 12 == 5))
                p = 8;
            else if ((d * 43 + y * 71 + d * y * 3) % 29 < 3)
                p = 9;
            if (j < 6) p = SR_LIST(8, 13, 11, 10, 9, 8)[j];
            if (j >= 43) p = SR_LIST(8, 12, 10, 9, 8, 8, 9, 8)[j - 43];
            int br = (d + j - 26);
            if (br >= 0 && br < 8) p = SR_LIST(8, 13, 12, 11, 10, 9, 8, 8)[br];
            if (d > 0 && j >= 0) pass[1][d][y] = 0x4e0 + p;
        }
    // Continue the bridge brace on its diagonal into the snow.
    for (int d = 0; d < 48; d++) {
        for (int y = 1051; y <= 1128; y++) {
            int z = y - d - 1;
            int k = (d * 37 + y * 71 + d * y * 5) % 59;
            sr_P p = rock[383][sr_clamp(y - (d + 1) / 2 + (k % 3) - 1, 1052, 1116)];
            if (p >= 0x448 && p < 0x450) p = 0x445 + (k % 2);
            if (z >= 1069 && z <= 1080 && d < 24)
                p = rock[383][z];
            else if (y >= 1083 + d / 2 && k < 7)
                p = 0x454 + (k % 3);
            if (y < 1115 + d / 4) pass[1][d][y] = p;
        }
        for (int y = 723; y < 784; y++)
            if (d >= 10) {
                int x = d - 10, h = y - 723, t = (x * 41 + y * 23 + x * y * 17) % 47;
                int p = 10;
                if (x == 0 || x == 1 || h == 0 || h == 59 || h == 60)
                    p = 8;
                else if (x == 2 || h == 1)
                    p = 12;
                else if (x < 5 || h < 4 || h > 56)
                    p = 9;
                else if (x == 5 || h == 4 || h == 56)
                    p = 8;
                else if ((x == 8 || x == 29) && h % 13 < 2)
                    p = (h % 13) ? 8 : 12;
                else if ((h + x) % 34 < 5)
                    p = SR_LIST(8, 11, 10, 9, 8)[(h + x) % 34];
                else if (t < 6)
                    p = 9;
                pass[1][d][y] = 0x4f0 + p;
            }
    }
    for (int d = 0; d < 48; d++)
        for (int y = 8; y < 264; y++) {
            woods[0][d][y] = backg[255 - d][y];
            woods[1][d][y] = backg[64 + d][y];
        }
    for (int d = 0; d < 48; d++)
        for (int y = 280; y < 280 + d / 3; y++) pass[1][d][y] = rock[384 + d][279];
    for (int s = 0; s < 2; s++) {
        for (int y = s ? 280 : 48; y < 1360; y++)
            sr_join(&pass[s][0][0], 1360, y, sr_src(&q, s, 0, y), sr_src(&q, s, -1, y));
        for (int y = 8; y < 264; y++) sr_join(&woods[s][0][0], 264, y, backg[s ? 319 : 0][y], backg[s ? 318 : 1][y]);
    }
}

// The strip beside the ruined corner (number 4). Grove and canopy repaint the other four strips completely, so they
// are not made here.
static void sr_zones(void) {
    sr_P(*rock)[320] = sr->zrock, (*buf)[48][320] = sr->zbuf;
    for (int x = 0; x < 416; x++)
        for (int y = 0; y < 320; y++) rock[x][y] = sr->win[SR_T5][y][x];
    sr_palette(scn_win[SR_T5].pal, scn_win[SR_T5].pals);
    sr_quilt q = {&rock[0][0], 320, 48, 367, &buf[0][0][0]};
    // Broken silhouette above the rubble, stepped downward to meet the live corner.
    for (int d = 0; d < 48; d++) {
        for (int y = 0; y < 201; y++) {
            sr_P p = rock[240 - d][y + 4];
            if (y < 112 + d % 3) p = 0;
            buf[0][d][y] = p;
        }
        for (int y = 201; y < 256; y++) buf[0][d][y] = rock[47 - d][y];
    }
    for (int y = 0; y < 256; y++) sr_join(&buf[0][0][0], 320, y, sr_src(&q, 0, 0, y), sr_src(&q, 0, -1, y));
    for (int d = 0; d < 48; d++)
        for (int y = 0; y < 256; y++) zones[4][d][y] = buf[0][d][y];
}

// ---- Grove and canopy: painted over the pens of the map ----
typedef struct {
    int x, y;
} sr_Pt;

static int sr_rnd(int n) {
    sr->seed = sr->seed * 1664525u + 1013904223u;
    return (sr->seed >> 8) % n;
}

static int sr_canvas; // 0 grove, 1 canopy

static sr_P *sr_px(int x, int y) { return sr_canvas ? &sr->cmap[y][(sr->right ? 384 : 64) + x] : &sr->gmap[y][64 + x]; }

#define AT(x, y) (*sr_px((x), (y)))

static void sr_dot(int x, int y, int c) {
    int ok = sr_canvas ? (sr->right ? (x >= 0 && x < 64) : (x >= -64 && x < 0)) : (x >= -64 && x < 0);
    if (ok && y >= 0 && y < 320) AT(x, y) = c;
}

static void sr_stroke(int c, const sr_Pt *pts, int count) {
    sr_Pt p = pts[0];
    for (int i = 0; i < count; i++) {
        sr_Pt q = pts[i];
        int n = sr_max(abs(q.x - p.x), abs(q.y - p.y));
        for (int k = 0; k <= n && n; k++)
            sr_dot(round(p.x + (q.x - p.x) * k / (double)n), round(p.y + (q.y - p.y) * k / (double)n), c);
        p = q;
    }
}

static int sr_order(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static void sr_poly(int c, const sr_Pt *pts, int count) {
    for (int y = 0; y < 280; y++) {
        int xs[100], n = 0;
        sr_Pt p = pts[count - 1];
        for (int i = 0; i < count; i++) {
            sr_Pt q = pts[i];
            if ((p.y > y) != (q.y > y)) xs[n++] = round(p.x + (y - p.y) * (q.x - p.x) / (double)(q.y - p.y));
            p = q;
        }
        qsort(xs, n, sizeof *xs, sr_order);
        for (int i = 0; i + 1 < n; i += 2)
            for (int x = xs[i]; x < xs[i + 1]; x++) sr_dot(x, y, c);
    }
}

#define SR_PTS(...) (const sr_Pt[]){__VA_ARGS__}, (int)(sizeof((const sr_Pt[]){__VA_ARGS__}) / sizeof(sr_Pt))
#define STROKE(c, ...) sr_stroke((c), SR_PTS(__VA_ARGS__))
#define POLY(c, ...) sr_poly((c), SR_PTS(__VA_ARGS__))

static void sr_sprig(int x, int y, int dir) {
    for (int j = 0; j < 6; j++) {
        int u = x + dir * j, v = y + j / 2;
        sr_dot(u, v, 0x131);
        sr_dot(u, v + 1, 0x131);
        if (j < 4) {
            sr_dot(u, v - 1, 0x132);
            if (j < 2) sr_dot(u, v - 2, 0x133 + sr_rnd(2));
        }
    }
}

static void sr_grove(void) {
    sr_canvas = 0;
    sr->seed = 204;
    for (int y = 0; y < 320; y++)
        for (int x = 0; x < 320; x++) AT(x, y) = sr->win[SR_J1][y][48 + x];
    for (int d = 0; d < 48; d++)
        for (int y = 0; y < 320; y++) AT(-d - 1, y) = zones[0][d][y];
#include "scenery_grove.inc"
    for (int d = 0; d < 48; d++)
        for (int y = 0; y < 320; y++) zones[0][d][y] = AT(-1 - d, y);
}

static void sr_leaf(int x, int y, int r, int fall, int pal, int bright) {
    for (int j = 0; j <= abs(r); j++) {
        int u = x + (r < 0 ? -j : j), v = y + j * j * fall / (r * r) - j / 2 + sr_rnd(2);
        if (j < abs(r) - 1) {
            sr_dot(u, v + 1, pal + 4);
            sr_dot(u, v, pal + 3);
        }
        sr_dot(u, v - 1, pal + (j < abs(r) / 2 ? bright : 3));
        if (j == 2) sr_dot(u, v - 2, pal + bright);
    }
}

static void sr_fan(int x, int y, int p, int light) {
    sr_leaf(x, y, -7, 6, p, light);
    sr_leaf(x, y, 6, 6, p, light);
    sr_leaf(x, y, -4, 8, p, light);
    sr_leaf(x, y, 4, 10, p, light);
    sr_leaf(x, y, 2, 10, p, light);
    sr_leaf(x, y, -2, 9, p, light);
}

static void sr_slab(int left, int y0, int len, int rise, int deep) {
    for (int d = 0; d < len; d++) {
        int x = left + d, y = y0 + rise * d / len;
        for (int t = 0; t < deep; t++) {
            int k = sr_rnd(32), p = t < 2 ? 5 + sr_rnd(3) : t < deep - 4 ? 7 : 9;
            if (k < 4) p++;
            if (k == 9 || k == 10) p--;
            if (d < 2 || d > len - 3) p = 9;
            if (t == 0) p = 5 + sr_rnd(3);
            if (t == deep - 1) p = 10;
            if (t > 2 && t < deep - 3 && d > 1 && d < len - 2) {
                int u = (d + left + 80) % 31, v = 143 + (t * 2 + y0 + rise * d / len) % 46;
                int material = AT(u, v) & 15;
                if (material >= 4 && material <= 10) p = (p + 2 * material) / 3;
                if ((t == 7 || t == 15) && (d % 13 > 2)) p = 9;
                if (t == 8 && d % 13 > 3) p = 6;
                if ((d + 4 * (t / 8)) % 12 == 1) p = 9;
            }
            sr_dot(x, y + t, 0x260 + p);
        }
    }
}

static void sr_canopy(void) {
    static const int from[5] = {0, SR_J6, SR_T3, SR_T6, SR_T5};
    sr_canvas = 1;
    for (int i = 1; i <= 4; i++) {
        sr->right = i == 2 || i == 3;
        sr->seed = 147 + i;
        memset(sr->cmap, 0, sizeof sr->cmap);
        for (int y = 0; y < 320; y++) {
            for (int x = 0; x < 320; x++) sr->cmap[y][64 + x] = sr->win[from[i]][y][48 + x];
            for (int d = 0; d < 48; d++) AT(sr->right ? d : -1 - d, y) = zones[i][d][y];
        }
#include "scenery_canopy.inc"
        for (int d = 0; d < 48; d++)
            for (int y = 0; y < 320; y++) zones[i][d][y] = AT(sr->right ? d : -1 - d, y);
    }
}

#include "scenery_late.inc"
#undef AT
#undef STROKE
#undef POLY

// FNV-1a of the four arrays as they must come out. Other ROM data gives no strips.
static uint32_t sr_hash(uint32_t h, const void *p, size_t n) {
    const unsigned char *b = p;
    while (n--) h = (h ^ *b++) * 16777619u;
    return h;
}

static int scenery_rom(void) {
    memset(pass, 0, sizeof pass);
    memset(woods, 0, sizeof woods);
    memset(wreck, 0, sizeof wreck);
    memset(zones, 0, sizeof zones);

    // The maps the strips come from must be where they were.
    static const struct {
        uint32_t map;
        uint16_t w, h;
    } need[] = {{0x92d94, 32, 85}, {0x92dc4, 20, 51}, {0x91940, 120, 18}, {0x9373a, 123, 16}, {0x92f16, 158, 19},
        {0x93ae6, 83, 26}};

    for (int i = 0; i < 6; i++)
        if (bus_peek16(need[i].map) != need[i].w || bus_peek16(need[i].map + 2) != need[i].h) return 0;
    if (!s_spr || s_spr_tiles_mask < 0x1ffff) return 0;
    sr = calloc(1, sizeof *sr);
    if (!sr) return 0;
    for (int n = 0; n < 6; n++) sr_window(n);
    sr_artist();
    sr_zones();
    sr_grove();
    sr_canopy();
    sr_polish();
    sr_corner();
    sr_climb();
    sr_blocks = sr->grown;
    free(sr);
    sr = 0;
    uint32_t h = 2166136261u;
    h = sr_hash(h, pass, sizeof pass);
    h = sr_hash(h, woods, sizeof woods);
    h = sr_hash(h, wreck, sizeof wreck);
    h = sr_hash(h, zones, sizeof zones);
    if (h != SCN_HASH) {
        memset(pass, 0, sizeof pass);
        memset(woods, 0, sizeof woods);
        memset(wreck, 0, sizeof wreck);
        memset(zones, 0, sizeof zones);
        return 0;
    }
    return 1;
}
