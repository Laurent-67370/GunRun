// Mission 1 uses a single physical terrain map across two rings. The market switches after column 90. At the domes,
// the ground occupies rows 13..17, followed by the roof through a 512px wrap. Match these five persistent rows,
// independent of the animated roof.
static int ms2_town;

static int ms2_town_slot(int col) { return (col < 91 ? 161 : 33) + (col & 31); }

static int ms2_town_bottom(int n) {
    int h = lspc_vram[0x8200 + n] & 63;
    return (h > 18 ? 0 : h - 5);
}

// A VRAM snapshot can straddle two scroll updates. Keep the most recent complete plane for at most one frame, and only
// if the ring still carries enough matching columns. Do not advance its clock.
static int ms2_ring_still_live(const MS2Plane *p, int town) {
    if (!p->layer.frame || (ng_frame_start != p->layer.frame && ng_frame_start - p->layer.frame != NG_CLOCKS_PER_FRAME))
        return 0;
    int matches = 0;
    for (int i = 0; i < 20; i++) {
        int n = town ? ms2_town_slot(p->origin + i) : p->ring + ((p->origin + i) & 31);
        int h = lspc_vram[0x8200 + n] & 127;
        if (!h || h > 32) continue;
        int dx = ms2_x(n) - (p->x + 16 * i);
        if (dx < -12 || dx > 12) continue;
        int col = (p->origin + i) % p->width;
        const ExtCell *cell = ext_read(&p->layer, col, p->height - 1);
        if (!cell) continue;
        int row = h > 18 ? 4 : h - 1;
        if (lspc_vram[n * 64 + row * 2] == cell->tile && lspc_vram[n * 64 + row * 2 + 1] == cell->attr) matches++;
    }
    return matches >= 10;
}

static void ms2_town_fit(void) {
    int previous = ms2_town;
    ms2_town = 0;
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return;
    MS2Plane *p = ms2_plane + 2;
    for (int i = 0; i < 3; i++) {
        MS2Plane *layer = &ms2_plane[i];
        if (!layer->valid && ms2_ring_still_live(layer, i == 2 && previous)) {
            layer->valid = 1;
            if (i == 2) ms2_town = previous;
        }
    }
    // The ground repeats after 32 columns, so the place has to be near the game's own.
    const MS2MapInfo active = ms2_active(p);
    int best = 0, origin = 0, xx = 0, yy = 0;
    for (int c = 68; c <= 123; c++) {
        int first = ms2_town_slot(c);
        int left = ms2_x(first);
        if (left < -10 || left > 8 || !ext_pose_allowed(p->map, left - 16 * c, active.map, active.previous_x, 24)) continue;
        int score = 0, aligned = 0, top = 0, xs[20], ys[20], pose;
        for (int i = 0; i < 20; i++) {
            int n = ms2_town_slot(c + i);
            unsigned t = lspc_vram[0x8200 + n];
            int bot = ms2_town_bottom(n);
            if (bot < 0 || (t & 64) || ms2_x(n) != left + 16 * i) continue;
            int y = ((512 - (t >> 7) + bot * 16) & 511) - 208;
            if (y < -60 || y > 40) continue;
            int a = p->map + 4 * ((c + i) * 18 + 13);
            int old = score;
            for (int k = 0; k < 5; k++)
                if (ms2_word(a + 4 * k) == lspc_vram[n * 64 + 2 * (bot + k)] &&
                    ms2_word(a + 4 * k + 2) == lspc_vram[n * 64 + 2 * (bot + k) + 1])
                    score++;
            if (score > old) {
                xs[aligned] = left;
                ys[aligned++] = y;
            }
        }
        if (score > best && score >= 42 && aligned >= 12 && ext_consensus(xs, ys, aligned, &pose, &top) >= 6) {
            best = score;
            origin = c;
            xx = left;
            yy = top;
        }
    }
    if (!best) return;
    ms2_town = 1;
    p->valid = 1;
    p->first = xx;
    p->x = xx;
    p->last = xx + 320;
    p->origin = origin;
    p->y = yy;
    ext_begin(&p->layer, p->map, p->ring, 0, 16 * origin - xx, yy, 128, ng_frame_start, NG_CLOCKS_PER_FRAME);
    for (int i = 0; i < 20; i++) {
        int c = origin + i, n = ms2_town_slot(c);
        int h = lspc_vram[0x8200 + n] & 127;
        if (h < 5 || h > 32 || ms2_x(n) != xx + 16 * i) continue;
        int y = ((512 - (lspc_vram[0x8200 + n] >> 7) + ms2_town_bottom(n) * 16) & 511) - 208;
        if (y != yy) continue;
        ExtStrip *strip = ext_strip(&p->layer, c, 0, 1);
        for (int j = 0; j < 18; j++) {
            int row = h > 18 ? (j + 19) & 31 : j - 18 + h;
            if (row >= 0 && row < h) ext_store(strip, j, lspc_vram[n * 64 + row * 2], lspc_vram[n * 64 + row * 2 + 1]);
        }
    }
}

static void ms2_dome_front(int scanline, uint32_t *row) {
    if (!ms2_town) return;
    MS2Plane *p = ms2_plane + 2;
    int y = scanline - p->y - 96;
    if (y < 0 || y >= 128) return;
    int pad = (ng_screen_w - 320) / 2;
    for (int side = 0; side < 2; side++) {
        int start = side ? 312 : -pad, end = side ? 320 + pad : 8;
        for (int x = start; x < end; x++) {
            int world = p->origin * 16 + x - p->x;
            int col = (world >> 4) - 116;
            if (col < 0 || col >= 24) continue;
            int addr = 0x221170 + 4 * (8 * col + (y >> 4));
            ext_draw(ext_view(ng_screen_w, 304), row, pad + x, s_spr, s_spr_tiles_mask, ms2_word(addr),
                ms2_word(addr + 2), world, y, 0, 0, s_pens[s_pal_bank]);
        }
    }
}
