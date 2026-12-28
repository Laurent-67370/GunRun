static uint16_t edge_controls[4][32][2];
// The market's older layers (ms2_plane), rings 1, 33 and 161: all their columns as of the last fit.
static uint16_t town_controls[193][2];
static int town_live;

static void town_latch(void) {
    town_live = ms2_plane[0].valid | ms2_plane[1].valid << 1 | ms2_plane[2].valid << 2;
    for (int n = 1; n < 193; n++) {
        town_controls[n][0] = lspc_vram[0x8200 + n];
        town_controls[n][1] = lspc_vram[0x8400 + n];
    }
}

static int town_changed(int line) {
    if (line < 2 || line >= 224 || !town_live) return 0;
    int64_t fetch = ng_frame_start + (line + NG_FIRST_VISIBLE - 1) * NG_CLOCKS_PER_LINE + NG_RASTER_SHIFT;
    for (int n = 1; n < 193; n++) {
        if (town_controls[n][0] == lspc_vram[0x8200 + n] && town_controls[n][1] == lspc_vram[0x8400 + n]) continue;
        if (!(n < 33 ? town_live & 1 : n < 65 ? town_live & 6 : n > 160 && town_live & 4)) continue;
        if (lspc_sprite_at(0x200 + n, fetch) == lspc_vram[0x8200 + n] &&
            lspc_sprite_at(0x400 + n, fetch) == lspc_vram[0x8400 + n])
            return 1;
    }
    return 0;
}

static int edge_changed(int line) {
    // When the game slows down it scrolls as late as line 130.
    if (line < 2 || line >= 224) return 0;
    for (int k = 0; k < 4; k++) {
        int ring = planes[k].m.ring;
        if (!ring || slot_for[ring] != k + 1) continue;
        for (int j = 0; j < 32; j++) {
            int n = ring + j;
            if (edge_controls[k][j][0] == lspc_vram[0x8200 + n] && edge_controls[k][j][1] == lspc_vram[0x8400 + n])
                continue;
            int64_t fetch = ng_frame_start + (line + NG_FIRST_VISIBLE - 1) * NG_CLOCKS_PER_LINE + NG_RASTER_SHIFT;
            if (lspc_sprite_at(0x200 + n, fetch) == lspc_vram[0x8200 + n] &&
                lspc_sprite_at(0x400 + n, fetch) == lspc_vram[0x8400 + n])
                return 1;
        }
    }
    return line == 12;
}
