// Draws a layer of scenery that the stage script is about to start just right of the 4:3 picture. Only for Full width,
// and display only. The script at 10815c waits until the camera is 320 pixels short of a new layer's left end, and only
// then gives the layer its map. That is early enough for the 4:3 picture, but one margin too late for the wide one: the
// ground or the water's edge would be missing until then. The script names the map, its place and its scroll speed. So
// the part in the right margin is drawn from the same map in the cartridge until the game has the layer itself.
static struct {
    uint32_t map, runs;
    int x, y;
} next_layer[4];

static const uint32_t layer_record[4] = {0x106f6c, 0x107fe8, 0x108064, 0x1080e0};

// The length of one command (the readers are at 43874..43bc6). 0: don't look past this one.
static int stage_length(uint32_t p) {
    static const uint8_t fixed[23] = {22, 12, 0, 0, 8, 6, 0, 6, 6, 6, 0, 6, 4, 14, 6, 12, 6, 10, 4, 4, 0, 0, 4};
    int op = bus_peek16(p);
    // A test, in code. It ends with lea next,a1 and rts.
    if (op == 6) {
        for (int n = 2; n < 64; n += 2)
            if (bus_peek16(p + n) == 0x43fa && bus_peek16(p + n + 4) == 0x4e75)
                return n + 2 + (int16_t)bus_peek16(p + n + 2);
        return 0;
    }
    // Sets of colours, closed by ffff.
    if (op == 10) {
        for (int n = 2; n < 1024; n += 4)
            if (bus_peek16(p + n) == 0xffff) return n + 2;
        return 0;
    }
    return op < 23 ? fixed[op] : 0;
}

static void read_next_layers(void) {
    memset(next_layer, 0, sizeof next_layer);
    int cam = (int16_t)bus_peek16(0x106f50), up = (int16_t)bus_peek16(0x106f58) + (int16_t)bus_peek16(0x10817a);
    int margin = (ng_screen_w - 320) / 2, at = 0;
    uint32_t p = map_long(0x10815c);
    // A scene is running.
    for (int i = 0; i < 4; i++)
        if ((bus_peek16(layer_record[i] + 12) & 0x100) && map_address(map_long(layer_record[i] + 14))) at = -1;
    if (!at) return;
    int waits = 0; // 1: for this camera x
    for (int steps = 0; steps < 60 && map_address(p); steps++) {
        int op = bus_peek16(p), n = stage_length(p), i = 0;
        if (n <= 0) return;
        uint32_t r = map_long(p + 2);
        while (i < 4 && layer_record[i] != r) i++;
        if (op == 6) {
            // Cmpi.w #x,camera / scs d0.
            if (n == 18 && bus_peek16(p + 2) == 0x0c79 && map_long(p + 6) == 0x106f50 && bus_peek16(p + 10) == 0x55c0) {
                at = (int16_t)bus_peek16(p + 4);
                if (at > cam + margin + 16) return;
                waits = 1;
            } else
                waits = 0;
        } else if (op == 0 && i < 4 && waits && at > cam - 16 && !next_layer[i].map) {
            int x0 = (int16_t)bus_peek16(p + 18), y0 = (int16_t)bus_peek16(p + 20);
            int speed = (int16_t)bus_peek16(r + 0x74);
            // Its own speed and outline follow.
            for (uint32_t q = p + n; map_address(q) && bus_peek16(q) != 6;) {
                int m = stage_length(q);
                if (m <= 0) break;
                if (map_long(q + 2) == r && bus_peek16(q) == 1) speed = (int16_t)bus_peek16(q + 8);
                if (map_long(q + 2) == r && bus_peek16(q) == 17) next_layer[i].runs = map_long(q + 6);
                q += m;
            }
            next_layer[i].map = p + 6;
            next_layer[i].x = at - x0 - (at - cam) * speed / 256;
            next_layer[i].y = up - y0;
        }
        p += n;
    }
}

// Its columns in the right margin, at the depth the layer always has.
static void draw_next_layer(int i, margin_layer *out, int moved_x, int moved_y) {
    uint32_t map = next_layer[i].map, data = map_long(map + 4);
    int w = bus_peek16(map), h = bus_peek16(map + 2), margin = (ng_screen_w - 320) / 2;
    int cx = next_layer[i].x + moved_x, cy = next_layer[i].y + moved_y;
    if (!w || !h || w > 4096 || h > 1024 || !map_address(data)) return;
    int first = (cy + NG_FIRST_VISIBLE) >> 4;
    for (int k = 0; k < w && out->count < 10; k++) {
        int x = 16 * k - cx + margin;
        if (x >= ng_screen_w) break;
        if (x + 16 <= margin + 312) continue;
        margin_column *c = &out->col[out->count++];
        c->sx = x;
        c->top = cy;
        c->clip_left = margin + 312;
        int start = map_top(next_layer[i].runs, k);
        for (int t = 0; t < 16; t++) {
            int y = first + t;
            if (y < start || y < 0 || y >= h) continue;
            uint32_t p = data + 4u * (k * h + y);
            put_cell(c, t, (terrain){bus_peek16(p), bus_peek16(p + 2)});
        }
    }
}
