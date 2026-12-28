/* The menus' own lettering, a bit for each block: seven rows to a letter. C and C++. */
#ifndef SLUG_ARCADE_FONT_H
#define SLUG_ARCADE_FONT_H

struct slug_glyph {
    char letter;
    unsigned char width, rows[7];
};
static const struct slug_glyph slug_glyphs[] = {
    {'A', 6, {30, 51, 51, 63, 51, 51, 51}},
    {'B', 6, {31, 51, 51, 31, 51, 51, 31}},
    {'C', 6, {62, 3, 3, 3, 3, 3, 62}},
    {'D', 6, {31, 51, 51, 51, 51, 51, 31}},
    {'E', 6, {63, 3, 3, 31, 3, 3, 63}},
    {'F', 6, {63, 3, 3, 31, 3, 3, 3}},
    {'G', 6, {62, 3, 3, 59, 51, 51, 62}},
    {'H', 6, {51, 51, 51, 63, 51, 51, 51}},
    {'I', 4, {15, 6, 6, 6, 6, 6, 15}},
    {'J', 6, {56, 48, 48, 48, 51, 51, 30}},
    {'K', 6, {51, 27, 15, 7, 15, 27, 51}},
    {'L', 6, {3, 3, 3, 3, 3, 3, 63}},
    {'M', 7, {99, 119, 127, 107, 99, 99, 99}},
    {'N', 6, {51, 55, 63, 59, 51, 51, 51}},
    {'O', 6, {30, 51, 51, 51, 51, 51, 30}},
    {'P', 6, {31, 51, 51, 31, 3, 3, 3}},
    {'Q', 6, {30, 51, 51, 51, 51, 30, 56}},
    {'R', 6, {31, 51, 51, 31, 15, 27, 51}},
    {'S', 6, {62, 3, 3, 30, 48, 48, 31}},
    {'T', 6, {63, 12, 12, 12, 12, 12, 12}},
    {'U', 6, {51, 51, 51, 51, 51, 51, 30}},
    {'V', 6, {51, 51, 51, 51, 51, 30, 12}},
    {'W', 7, {99, 99, 99, 107, 127, 119, 99}},
    {'X', 6, {51, 51, 30, 12, 30, 51, 51}},
    {'Y', 6, {51, 51, 51, 30, 12, 12, 12}},
    {'Z', 6, {63, 48, 24, 12, 6, 3, 63}},
    {'0', 6, {30, 51, 59, 63, 55, 51, 30}},
    {'1', 4, {6, 7, 6, 6, 6, 6, 15}},
    {'2', 6, {30, 51, 48, 24, 12, 6, 63}},
    {'3', 6, {30, 51, 48, 28, 48, 51, 30}},
    {'4', 6, {24, 28, 30, 27, 63, 24, 24}},
    {'5', 6, {63, 3, 31, 48, 48, 51, 30}},
    {'6', 6, {30, 3, 3, 31, 51, 51, 30}},
    {'7', 6, {63, 51, 48, 24, 12, 12, 12}},
    {'8', 6, {30, 51, 51, 30, 51, 51, 30}},
    {'9', 6, {30, 51, 51, 62, 48, 48, 30}},
    {'!', 2, {3, 3, 3, 3, 3, 0, 3}},
    {'?', 6, {30, 51, 48, 24, 12, 0, 12}},
    {'.', 2, {0, 0, 0, 0, 0, 3, 3}},
    {',', 2, {0, 0, 0, 0, 3, 3, 1}},
    {'\'', 2, {3, 3, 1, 0, 0, 0, 0}},
    {'-', 4, {0, 0, 0, 15, 0, 0, 0}},
    {':', 2, {0, 3, 3, 0, 3, 3, 0}},
    {'(', 3, {6, 3, 3, 3, 3, 3, 6}},
    {')', 3, {3, 6, 6, 6, 6, 6, 3}},
    {'/', 6, {48, 24, 24, 12, 6, 6, 3}},
    {'&', 6, {14, 27, 27, 14, 59, 27, 46}},
    {'+', 6, {0, 12, 12, 63, 12, 12, 0}},
};

static inline const struct slug_glyph *slug_glyph_of(char c) {
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    for (unsigned i = 0; i < sizeof slug_glyphs / sizeof *slug_glyphs; i++)
        if (slug_glyphs[i].letter == c) return &slug_glyphs[i];
    return 0;
}

/* In blocks; -1: a letter it hasn't got */
static inline int slug_arcade_width(const char *s) {
    int x = 0;
    for (; *s; s++) {
        const struct slug_glyph *g = slug_glyph_of(*s);
        if (!g && *s != ' ') return -1;
        x += g ? g->width + 1 : 4;
    }
    return x ? x - 1 : 0;
}

/* The gold, from a letter's top to its foot (0xRRGGBB), and its dark edge */
static const unsigned slug_gold[7] = {0xFFFCCE, 0xFFEE82, 0xFFD946, 0xFFBA26, 0xFA921A, 0xE96614, 0xC83E12};

/* The camouflage's tone at a cell: 0 the ground, 1 lighter, 2 darker */
static inline int slug_camo(int x, int y) {
    unsigned v[2];
    int k;
    for (k = 0; k < 2; k++) {
        const int sx = k ? 13 : 15, sy = k ? 7 : 8, ix = x / sx, iy = y / sy, fx = (x % sx) * 256 / sx,
                  fy = (y % sy) * 256 / sy;
        int i;
        unsigned c[4];
        for (i = 0; i < 4; i++) {
            unsigned h =
                (unsigned)(ix + (i & 1)) * 374761393u + (unsigned)(iy + (i >> 1)) * 668265263u + (k ? 91u : 7u);
            h = (h ^ (h >> 13)) * 1274126177u;
            c[i] = (h ^ (h >> 16)) & 255;
        }
        v[k] = ((c[0] * (256 - fx) + c[1] * fx) / 256 * (256 - fy) + (c[2] * (256 - fx) + c[3] * fx) / 256 * fy) / 256;
    }
    return v[0] > 148 ? 1 : v[1] > 156 ? 2 : 0;
}
#endif
