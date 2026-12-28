// For 2, 2 Turbo and X. A map with nothing drawn past an end that the wide picture shows: its outermost columns, turned
// round, or where the art repeats, the columns so many pixels further on. LAYER_ENDS holds {map, side, the end in pixels,
// on}, LAYER_TEX gives a pixel of a map.
static int end_turned(const EdgeMap *p, int u, int y, uint32_t *pixel) {
    static const struct {
        unsigned map;
        int side, at, on;
    } ends[] = {LAYER_ENDS};

    for (unsigned i = 0; i < sizeof ends / sizeof ends[0]; i++) {
        if (ends[i].map != p->m.map) continue;
        int d = ends[i].side > 0 ? u - ends[i].at : ends[i].at - 1 - u;
        if (d < 0 || d >= 96) continue;
        int v = ends[i].on ? u + ends[i].on : ends[i].side > 0 ? ends[i].at - 1 - d : ends[i].at + d;
        unsigned c = LAYER_TEX(p->m.map, p->m.height, v - 16 * p->m.base_column, y);
        if (c) *pixel = s_pens[s_pal_bank][c];
        return 1;
    }
    return 0;
}

// The backdrop of Mission 2's temple. Its left and right walls are each other's mirror image, 128 lines apart, so they
// join without a seam but make masks there. The columns and houses from the walls' inner sides stand in front of it.
static int temple_wall(const EdgeMap *p, int u, int y, uint32_t *pixel) {
    int m = u - 48, side = m < 0 ? 525 : -525;
    if (p->m.map != LAYER_TEMPLE || (m >= 18 && m < 512)) return 0;
    unsigned c = LAYER_TEX(p->m.map, p->m.height, m < 18 ? m + 205 : m - 205, 832 + ((y - 832) & 255));
    if (!c && m >= 0 && m < 528) return 0;
    if (!c) c = LAYER_TEX(p->m.map, p->m.height, m + side, y < 832 ? y + 128 : y - 128);
    if (c) *pixel = s_pens[s_pal_bank][c];
    return 1;
}
