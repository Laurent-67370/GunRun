// The sides of the How to Play screen in 2 and X, made like in 3. The backdrop is twenty strips from slot 289 with
// METALSLUG2 or METALSLUGX over and over: the lines are 24 pixels apart, a line repeats after 256, and every other line
// is moved by half of that. The shapes of the letters come from the two whole lines under the window. Every colour
// comes from the picture's own edge on the same line, because the ground darkens towards the window. This is display
// only.
static uint16_t how_pen[224][96]; // Left -48..-1 and right 320..367: palette * 16 + ink, 0 for none
static uint8_t how_art[224][320];
static uint16_t how_all[224][320];

static int how_lettered(int x, int y) {
    int q = (y - 161 + 480) % 48, p = q % 24, u = (x + 512 + (q >= 24 ? 128 : 0)) & 255, r = 161 + p;
    // Between two lines.
    if (p >= 22) return 0;
    // The window's frame covers the top of the upper line.
    if (p < 4) {
        u = (u + 128) & 255;
        r = 185 + p;
    }
    // Letters are 8 on a ground of 9 in their middle rows.
    return how_art[r][u < 24 ? u + 256 : u] < (r < 175 ? 9 : 8);
}

static void how_prepare(void) {
    static uint64_t built;
    uint64_t key = 14695981039346656037ull;
    for (int n = 289; n < 309; n++)
        for (int i = 32; i < 64; i++) key = (key ^ lspc_vram[n * 64 + i]) * 1099511628211ull;
    // The game puts the strips up over several pictures.
    if (key == built) return;
    built = key;
    for (int y = 0; y < 224; y++)
        for (int x = 0; x < 320; x++) {
            int a = 64 * (289 + (x >> 4)) + 2 * (17 + (y >> 4));
            unsigned attr = lspc_vram[a + 1], tile = lspc_vram[a] | ((attr & 240u) << 12);
            how_art[y][x] = s_spr[((tile & s_spr_tiles_mask) << 8) + 16 * ((y & 15) ^ ((attr & 2) ? 15 : 0)) +
                ((x & 15) ^ ((attr & 1) ? 15 : 0))];
            how_all[y][x] = (uint16_t)(16 * (attr >> 8) + how_art[y][x]);
        }
    for (int y = 0; y < 224; y++)
        for (int j = 0; j < 96; j++) {
            int x = j < 48 ? j - 48 : 320 + j - 48, letter = how_lettered(x, y), pen = -1;
            // The picture's own edge first, then the other one. The phase of the dither is kept as far as possible.
            for (int far_ = 0; far_ < 2 && pen < 0; far_++)
                for (int step = 4; step && pen < 0; step >>= 1)
                    for (int d = 0; d < 16; d++) {
                        int e = (x < 0) != (far_ != 0) ? d : 319 - d;
                        if (((e - x) & (step - 1)) == 0 && how_lettered(e, y) == letter) {
                            pen = how_all[y][e];
                            break;
                        }
                    }
            how_pen[y][j] = (uint16_t)(pen < 0 ? how_all[y][x < 0 ? 0 : 319] : pen);
        }
}

// The same ink as in the dark area: two steps on, but the ground no further than 9.
static int how_dark(int k) {
    int i = k & 15;
    return !i || i >= 9 ? k : (k & ~15) | (i + 2 > 9 ? 9 : i + 2);
}

static void how_line(int y, uint32_t *row, uint32_t none) {
    int pad = (ng_screen_w - 320) / 2;
    if (!y) how_prepare();
    if ((unsigned)y >= 224 || pad > 48) return;
    for (int side = 0; side < 2; side++)
        for (int i = 0; i < pad; i++) {
            int k = how_pen[y][side ? 48 + i : 48 - pad + i];
            if (y >= 8 && y < 214 && (side ? pad - 1 - i : i) >= 18) k = how_dark(k);
            row[side ? pad + 320 + i : i] = k & 15 ? s_pens[s_pal_bank][k] : none;
        }
    // The dark area behind the window stops 18 pixels from the art's edges, 8 from its top and 10 from its bottom.
    // Here it stops 18 from the edges of the wide picture.
    if (pad && y >= 8 && y < 214)
        for (int x = 0; x < 18; x++)
            for (int side = 0; side < 2; side++) {
                int e = side ? 319 - x : x, k = how_dark(how_all[y][e]);
                if (k & 15) row[pad + e] = s_pens[s_pal_bank][k];
            }
}
