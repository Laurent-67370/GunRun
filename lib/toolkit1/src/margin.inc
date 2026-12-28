/* Mslug presentation only. Match a continuous run of 21 full-size
 * columns before interpreting hidden slots as prefetched scenery. */
static void slug_edges(uint32_t *row, int line, int base, int foreground) {
    int margin = (ng_screen_w - 320) / 2;
    if (!margin || margin > 40) return;
    int first = -1, x0 = 0;
    for (int i = 0; i < 32; i++) {
        int n = base + i, x = lspc_vram[0x8400+n] >> 7;
        if ((x == 0 || x > 496) && (lspc_vram[0x8200+n] & 63)) {
            first = i; x0 = x ? x - 512 : 0; break;
        }
    }
    if (first < 0) return;
    int ctl = lspc_vram[0x8200+base+first], y = 512 - (ctl >> 7);
    for (int k = 0; k < 21; k++) {
        int n = base + ((first+k)&31), c = lspc_vram[0x8200+n];
        if ((c&64) || (c>>7) != (ctl>>7) || (c&63) < (foreground ? 1 : 10) ||
            (lspc_vram[0x8000+n]&0xfff) != 0xfff ||
            (lspc_vram[0x8400+n]>>7) != ((x0+16*k)&511)) return;
    }
    for (int k = -3; k <= 23; k++) {
        if (k >= 0 && k <= 20) continue;
        int x = x0 + 16*k + margin;
        if (x >= ng_screen_w || x+16 <= 0) continue;
        int n = base + ((first+k+32)&31);
        int edge = base + ((first+(k<0 ? 0 : 20))&31);
        int rows = lspc_vram[0x8200+edge]&63;
        int sy = (line-y)&511;
        if (!on_line(line,y,rows)) continue;
        /* Outside the level or a short foreground strip, reflect scenery
         * only. Never reflect actors, effects or the HUD. */
        int flip = foreground || (!lspc_vram[n*64] && !lspc_vram[n*64+2] && !lspc_vram[n*64+4]);
        if (flip) n = base + ((first+(k<0 ? -k-1 : 41-k))&31);
        ng_extra_sprite_t copy = {0};
        copy.flip = flip;
        draw_column(row,n,x&511,sy,rows,255,15,&copy);
    }
}

