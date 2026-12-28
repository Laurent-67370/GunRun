// Left of the Mission 2 opening (map 0x30853c, columns -48..-1, rows 118..255): palette 25-27 in the high nibble, pen
// in the low; 0 is clear. Made once from the map's own first columns and colour ramp in the player's cartridge. No
// pixels are kept here. Without the expected data the table stays clear.
static int x_sphinx_left_pen(int x, int y) {
    if (x < 0) x = 0;
    if (y < 0 || y >= 256) return 0;
    unsigned a = 0x30853c + 4 * ((x >> 4) * 16 + (y >> 4)), t = ms2_word(a), q = ms2_word(a + 2);
    t |= (q & 0xf0) << 12;
    if (!t) return 0;
    int px = (x & 15) ^ ((q & 1) ? 15 : 0), py = (y & 15) ^ ((q & 2) ? 15 : 0);
    int v = s_spr[((t & s_spr_tiles_mask) << 8) + 16 * py + px];
    return v ? 16 * (q >> 8) + v : 0;
}

static double x_sphinx_left_noise(int x, int y) {
    uint32_t v = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    v = (v ^ (v >> 13)) * 1274126177u;
    return ((v ^ (v >> 16)) & 1023) / 1024.0;
}

static int x_sphinx_left_tone(double t, int x, int y) {
    static const int bay[2][2] = {{0, 2}, {3, 1}};
    int k = (int)t;
    double f = t - k + .18 * (x_sphinx_left_noise(x, y) - .5);
    k += f > (bay[y & 1][x & 1] + .5) / 4;
    return k < 9 ? k : 9;
}

static int x_sphinx_left_tri(int d, int n) {
    int k = (d - 1) % (2 * n);
    return k < n ? k : 2 * n - 1 - k;
}

static const unsigned char (*x_sphinx_left_get(void))[48] {
    static unsigned char out[138][48];
    static int ready;
    if (ready) return out;
    ready = 1;
    if (!ms2_p || !s_spr) return out;
    static uint16_t a_[48][256];
    static const int ch[8] = {0, 1, 0, 2, 1, 0, 1, 2};
    for (int d = 1; d <= 48; d++) {
        uint16_t *A = a_[d - 1];
        int rim = (d < 8 ? d : 8) / 3 + (d > 8 ? (d - 8) / 5 : 0), band = d / 8, low = d / 7;
        // Hazy hills.
        for (int y = 118 + d / 9; y < 170; y++)
            A[y] = x_sphinx_left_pen((4 - d % 4) % 4, y < 119 ? 119 : y > 138 ? 138 : y);
        // The broken wall: the real rim, then stone blocks shaded with a checkered dither of its ramp.
        int top0 = 140 - rim, v0 = top0 + 6, foot = 176 - band;
        for (int y = top0; y < foot; y++) {
            int a = y - top0, n = 0;
            double f = (double)(y - v0) / (foot - v0 > 1 ? foot - v0 : 1);
            int lean = (y - v0) >= 0 ? (y - v0) / 9 : -((v0 - y + 8) / 9), e = d - lean;
            if (a < 6) {
                int q = x_sphinx_left_pen((d - 1) % 6, 140 + a);
                n = (q >> 4) == 0x26 ? q & 15 : 7;
                if (a == 0 || n > 9) n = 7;
            } else if (e < 10)
                n = x_sphinx_left_tone(4.0 + .5 * (e > 7), d, y); // The lit block the picture cuts
            else if (e < 11)
                n = 3;
            else if (e < 13)
                n = e == 11 || f > .3 ? 8 : 7;
            else if (e < 33) {
                double g = (e - 13) / 20.0;
                n = x_sphinx_left_tone(5.2 + 1.5 * g + .9 * f, d, y);
                if (e == 13) n = 5;
                int c = e + (int)(f * 24);
                // A crack running down across it.
                if ((c == 29 || c == 30) && f > .45) n = 8;
            } else if (e < 35)
                n = 8;
            else {
                double g = (e - 35) / 14.0;
                n = x_sphinx_left_tone(4.4 + 1.6 * g + .6 * f, d, y);
                if (e == 35) n = 4;
            }
            if (y >= foot - 2 && a >= 6 && n < 7) n = 7;
            A[y] = (y < 160 ? 0x260 : 0x270) + n;
        }
        // Band and path, mirrored on their own slope.
        int c = x_sphinx_left_tri(d, 24);
        for (int y = 176 - band; y < 200; y++) {
            int s = y + band + c / 8;
            A[y] = x_sphinx_left_pen(c, s < 205 ? s : 205);
        }
        // Lower face, chipped edge and rubble.
        int edge = 233 - low - (d > 3 ? ch[(d / 4) % 8] : 0);
        for (int y = 200; y < 256; y++) {
            int z = y + low;
            if (y < edge) {
                double q = 5.0 + (206 < z && z < 217 ? 0.9 : z < 206 ? -.5 : .15);
                q += .55 * ((((d * 5 + z * 9) / 7) % 5) == 0); // Worn streaks along the slope
                int n = x_sphinx_left_tone(q, d, y);
                if (edge - y <= 2) n = edge - y == 2 ? 6 : 7;
                int m = x_sphinx_left_pen(x_sphinx_left_tri(d, 8), z < 255 ? z : 255);
                double w = (9 - d > 0 ? 9 - d : 0) / 9.0; // The real face fades into it
                A[y] = x_sphinx_left_noise(d, y) < w ? m : 0x270 + n;
            } else {
                int s = 235 + (y - edge);
                A[y] = x_sphinx_left_pen(x_sphinx_left_tri(d, 15), s < 255 ? s : 255);
            }
        }
    }
    uint32_t h = 2166136261u;
    for (int y = 0; y < 138; y++)
        for (int k = 0; k < 48; k++) {
            int q = a_[47 - k][118 + y];
            out[y][k] = q ? ((q >> 4) - 0x25) * 16 + (q & 15) : 0;
            h = (h ^ out[y][k]) * 16777619u;
        }
    if (h != 0x5cf70fb4u) memset(out, 0, sizeof out);
    return out;
}

#define x_sphinx_left x_sphinx_left_get()
