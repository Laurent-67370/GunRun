static uint16_t edge_controls[4][32][2];

static int edge_changed(int line) {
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
