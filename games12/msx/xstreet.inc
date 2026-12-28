// What stands left of the first column of Mission 4's street (map 0x335d48), 48 x 144: the rest of the restaurant
// sign, the bus stop board and the sign above. Made once from the player's cartridge. The signs and the board are the
// map's own columns, carried on, turned round and cut. Only the bottom strokes of the orange sign's first letter, which
// the map doesn't hold, are our own drawing (below). Without the expected data the strip stays clear.
static const unsigned short x_street_pens[] = {
    0x0, 0x111, 0x112, 0x113, 0x114, 0x115, 0x117, 0x119, 0x11b, 0x11c, 0x11d, 0x11e, 0x11f};

static const char *x_street_art_get(void) {
    static char out[144 * 48 + 1];
    static int ready;
    if (ready) return out;
    ready = 1;
    memset(out, '0', 144 * 48);
    if (!ms2_p || !s_spr) return out;
    static uint16_t g_[130][256], a_[48][144];
    for (int x = 0; x < 130; x++)
        for (int y = 0; y < 256; y++) {
            unsigned c = 0x335d48 + 4 * ((x >> 4) * 28 + (y >> 4)), t = ms2_word(c), q = ms2_word(c + 2);
            t |= (q & 0xf0) << 12;
            int v = t ? s_spr[((t & s_spr_tiles_mask) << 8) + 16 * ((y & 15) ^ ((q & 2) ? 15 : 0)) +
                            ((x & 15) ^ ((q & 1) ? 15 : 0))]
                      : 0;
            g_[x][y] = v ? 16 * (q >> 8) + v : 0;
        }
#define G(x, y) ((x) >= 0 && (x) < 130 && (y) >= 0 && (y) < 256 ? g_[x][y] : 0)
#define S(x, y, p) (a_[(x) + 48][y] = (p))
    // The top sign: its face and dark underside go on up their slope, one line up every 8 columns.
    for (int x = -48; x < 0; x++) {
        int up = (-x + 5) / 8, src = x & 15;
        for (int y = 0; y < 30; y++) {
            int q = G(1, y + up);
            if (q && y + up < 10) {
                int l = y + up < 9 ? y + up : 9, r = G(src, l), k = r & 15;
                q = k == 1 || k == 2 || k == 3 ? r : G(1, l);
            }
            S(x, y, q);
        }
    }
    // The orange sign: rim, face, underside. The left end is the right end turned round, on the sign's slope.
    for (int x = -27; x < 0; x++) {
        int up = (-x + 6) / 12;
        for (int y = 44; y < 91; y++) {
            int d = x + 27, q;
            if (d < 9) {
                int yy = y - (54 - up);
                q = yy >= 0 && yy <= 33 ? G(80 - d, 62 + (yy * 31 * 2 + 33) / 66) : 0;
                if (yy > 33 && yy <= 36) q = 0x117;
            } else
                q = y + up < 54 || y + up >= 91 ? 0 : G(7 + ((x >> 2) & 3), y + up);
            if (q) S(x, y, q);
        }
    }
    // The rest of its first letter: a bottom bar, a middle stroke and a left stroke. This is our own drawing.
    static const char *const letter[] = {
        "............f2f........",
        "............212........",
        "............111........",
        "............111........",
        "............1112.......",
        "............1112.......",
        "............1112.......",
        "...2........111f.......",
        "..f12.......111........",
        "..f11.......111........",
        "..f11.......111........",
        "..f11.......111........",
        "..211.......111........",
        "..211.......111........",
        "..211.......111......ff",
        "..211......f111....ff22",
        "..211ffff22211122221111",
        "..211111111111111111111",
        "..211111111111111111111",
        "..2111111111111111112ff",
        "..f111222fffff22222f...",
        "...f2f.................",
    };
    for (int r = 0; r < (int)(sizeof letter / sizeof *letter); r++) {
        int n = (int)strlen(letter[r]);
        for (int c = 0; c < n; c++) {
            char k = letter[r][c];
            if (k != '.') S(c - n, 59 + r, k == '1' ? 0x111 : k == '2' ? 0x112 : 0x11f);
        }
    }
    // The bus stop board: the bus is nearly symmetrical, so its rim is the right rim turned round. The numbers read
    // on.
    for (int x = -30; x < 0; x++) {
        int m = -1 - x;
        for (int y = 91; y < 140; y++) S(x, y, G(m + (m >= 28 ? 2 : 0), y));
    }
    for (int y = 119; y < 133; y++)
        for (int x = -28; x < 0; x++) S(x, y, y < 129 ? G(12, y < 120 ? 120 : y > 128 ? 128 : y) : G(12, y));
    for (int y = 121; y < 129; y++)
        for (int k = 0; k < 4; k++) {
            S(-17 + k, y, G(7 + k, y));
            S(-12 + k, y, G(2 + k, y));
        }
    // Where this cartridge's street differs from the one the strip was drawn on: short runs of its own map, {to x, y,
    // length, from x, y}.
    static const short patch[][5] = {
        {0, 0, 0, 0, 0},
    };
    for (int i = 0; i < (int)(sizeof patch / sizeof *patch); i++)
        for (int k = 0; k < patch[i][2]; k++) S(patch[i][0] + k, patch[i][1], G(patch[i][3] + k, patch[i][4]));
#undef G
#undef S
    uint32_t h = 2166136261u;
    for (int y = 0; y < 144; y++)
        for (int x = 0; x < 48; x++) {
            int n = (int)(sizeof x_street_pens / sizeof *x_street_pens), k = 0;
            while (k < n && x_street_pens[k] != a_[x][y]) k++;
            out[48 * y + x] = (char)('0' + k);
            h = (h ^ (unsigned char)out[48 * y + x]) * 16777619u;
        }
    if (h != 0x468a6288u) memset(out, '0', 144 * 48);
    return out;
}

#define x_street_art x_street_art_get()
