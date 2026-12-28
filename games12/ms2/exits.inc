// Openings through which the game goes on to a new area, and the gates of Mission 5's underground. An exit's front
// (its near jamb) is an object the game draws over whoever goes through, and the 4:3 picture ends on it. The wide
// picture shows the solid wall that goes on from it. At the object's own slot that wall is painted once more, over
// everything drawn before, so nobody is seen walking on beyond the opening. One row per exit. at: where the wall begins
// on its map. top: open sky above it. tile, attr: a column of the front object.
static const struct {
    unsigned map;
    int at, top, tile, attr;
} exit_walls[] = {
    {0x224e2c, 640, 64, 0x7ad3, 0x2c10}, // Mission 2: into the tomb
    {0x2260a0, 2720, 0, 0x7b0d, 0x1610}, // Mission 2: out of the first tomb
    {0x2643f4, 1952, 0, 0x3618, 0x2c10}, // Mission 5: the railway tunnel
    {0x26793c, 1920, 0, 0x38ac, 0x3710}, // Mission 5: the arch at the subway's end
};

static int exit_plane = -1, exit_x, exit_slot, exit_top;

static void exits_open(void) {
    exit_plane = -1;
    exit_slot = 0;
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return;
    for (int k = 0; k < 4; k++)
        for (unsigned i = 0; i < sizeof exit_walls / sizeof exit_walls[0]; i++) {
            int x = exit_walls[i].at + planes[k].x;
            if (planes[k].m.map != exit_walls[i].map || slot_for[planes[k].m.ring] != k + 1 ||
                x >= 320 + (ng_screen_w - 320) / 2)
                continue;
            exit_plane = k;
            exit_x = x;
            exit_top = exit_walls[i].top;
            for (int n = 1; n < 381; n++)
                if (lspc_vram[64 * n] == exit_walls[i].tile && lspc_vram[64 * n + 1] == exit_walls[i].attr &&
                    (lspc_vram[0x8200 + n] & 127))
                    exit_slot = n;
        }
}

// A stone face seen at an angle: its courses spread from the eye's height. d: how far past the edge. e: before it.
static int spread(int y, int eye, int d, int e, int k) { return eye + (y - eye) * (10000 - k * e) / (10000 + k * d); }

// The near face of the railway tunnel, from the front object's last column (map x 1936, rows from 105).
static unsigned portal_stone(const EdgeMap *p, int u, int y) {
    if (y >= 105 && y < 329) {
        int tile = 0x13618 + ((y - 105) >> 4),
            ink = s_spr[((tile & s_spr_tiles_mask) << 8) + 16 * ((y - 105) & 15) + u - 1936];
        if (ink) return 0x2c0 + ink;
    }
    return temple_tex(p->m.map, p->m.height, u, y);
}

// Stone by stone: the first goes on from the edge, each next one is a face from another course, behind a dark joint.
static int portal_wall(const EdgeMap *p, int u, int y, uint32_t *pixel) {
    // Joints at the edge.
    static const short course[] = {24, 46, 70, 92, 115, 137, 158, 179, 200, 225, 248, 269, 289, 308, 327};

    enum { N = sizeof course / sizeof course[0] - 1 };

    if (p->m.map != 0x2643f4 || u < 1952 || u >= 2000) return 0;
    int d = u - 1951, e = d % 28, v = spread(y, 228, d, 0, 65), i = 0;
    if (e > 13) e = 27 - e;
    while (i < N && v >= course[i + 1]) i++;
    if (v >= course[0] && i < N) {
        int q = d - 5 - i * 5 % 9, m = 0; // Where the first joint stands
        while (q >= 0) {
            m++;
            if (q < 15) break;
            q -= 15;
        }
        if (m) {
            if (!q) {
                *pixel = s_pens[s_pal_bank][0x2cd];
                return 1;
            }
            int j = (i + 4 * m + i % 3) % N;
            v = course[j] + (v - course[i]) * (course[j + 1] - course[j]) / (course[i + 1] - course[i]);
            e = 15 - q;
        }
    }
    unsigned c = portal_stone(p, 1951 - e, 228 + (v - 228) * (10000 - 65 * e) / 10000);
    if (c) *pixel = s_pens[s_pal_bank][c];
    return 1;
}

// The KEEP OUT door (map x 270 to 320) stands in a partition that comes towards us, under the slanting beam and along
// the slot in the floor. Beside it the room is closed by the partition itself: this room's tiled wall (map x 208 to
// 255, one tile wide) at the door's angle. When the door is gone and the picture begins to move, the wall draws back
// faster than the picture does, because the open way behind the door is part of the same area.
static int door_seal(const EdgeMap *p, int u, int y, uint32_t *pixel) {
    // The picture waits at 8.
    if (p->m.map != 0x26977c || p->x > 0 || u < 320 || u >= 368 || u < 320 - 3 * (p->x + 8)) return 0;
    int t = u - 269, v = spread(y, 130, t, 0, 27);
    if (y * 1000 < 75000 - 153 * t || y * 1000 >= 216000 + 233 * t) return 0;
    // The shadow under the pipes.
    if (v < 98)
        v = 84 + (v > 73 ? v - 73 : 0) / 2;
    else if (v >= 196)
        v -= 16; // No pipe along the foot
    unsigned c = temple_tex(p->m.map, p->m.height, 208 + (12 + (u - 320) * 3 / 2) % 48, v);
    if (c) *pixel = s_pens[s_pal_bank][c];
    return 1;
}

// The boards in front of the dock doorway (rows 275 to 287), past the map's end. Their joints repeat every 64 pixels,
// but the doorway's shade doesn't. The 4:3 picture ends in the shade, just where the next joint begins. The plank
// before that joint goes on in its own tones, the joint runs on down, and the plank after it lies in the shade too,
// without snow.
static int dock_boards(unsigned map, int height, int u, int y) {
    static const short joint[13] = {3819, 3824, 3828, 3833, 3836, 3839, 3843, 3848, 3852, 3856, 3861, 3865, 3869};
    int d = u - joint[y - 275], k;
    if (d < 0) {
        k = temple_tex(map, height, 3839 - (u - 3840) % 24, y) & 15;
        if (k < 9) k = 11;
        if (d >= -10 && d < -3) k = 12;
        if (d == -1) k = 10;
    } else if (d < 4)
        k = y < 279 || d == 1 || d == 2 ? 9 : 10;
    else {
        int c = temple_tex(map, height, u - 64, y);
        k = c >> 4 == 0x35 ? c & 15 : 11;
        if (y < 279)
            k = k >= 4 && k <= 7 && d < 9 ? 11 : k == 9 ? 9 : 10;
        else if ((k >= 4 && k <= 7) || k == 13)
            k = 12;
        else if (k == 12)
            k = d > 12 ? 11 : 12;
        else if (k < 9 || k > 13)
            k = 11;
    }
    return 0x350 | k;
}

// The dock map ends inside the doorway. The lintel, the floor and the bricks above go on; the right jamb is the left
// one turned round. At the spillway before it the water's last three columns go on with the live wave cycle. Both as in
// X.
static int dock_edge(const EdgeMap *p, int u, int y, uint32_t *pixel) {
    int x;
    if (u >= 2192 && u < 2240 && ((p->m.map == 0x26caf4 && y >= 400) || p->m.map == 0x2736f4))
        x = u + 128;
    else if (p->m.map == 0x26caf4 && u >= 3840 && u < 3888) {
        // The boards and their slanting joints repeat every 64 pixels.
        if (y >= 275)
            x = u - 64;
        else if (y < 176)
            x = u - 48;
        else if (u >= 3869)
            x = 7657 - u;
        else if (y >= 192 && y < 220)
            x = 3833 + (u - 3840) % 7; // The wall beside the sign, so that there is no second sign
        else
            x = u - 48;
    } else
        return 0;
    int c = p->m.map == 0x26caf4 && u >= 3840 && y >= 275 && y < 288 ? dock_boards(p->m.map, p->m.height, u, y)
                                                                     : temple_tex(p->m.map, p->m.height, x, y);
    if (c) *pixel = s_pens[s_pal_bank][c];
    return 1;
}

// The three barred gates (map x 768, 1280, 1792) are only drawn as far as the 4:3 picture: the last column ends in the
// middle of the lock plate. Their bars, 8 pixels apart, go on up to the edge in the gate's colours of the moment (it
// flashes when hit). A second gate stands next to it. It is whole while the first one is bent, and goes when that goes.
// Both sides are the same area, so the wall and whoever is behind the bars stay in sight.
static int gate_x, gate_slot, gate_y, gate_pal;
static unsigned gate_tile[12]; // The game's column in its damage step of the moment

static int column_x(int n) {
    int x = lspc_vram[0x8400 + n] >> 7;
    return x >= 400 ? x - 512 : x;
}

static void gates_open(void) {
    static const uint16_t first[] = {0x365f, 0x3728, 0x3768, 0x37aa, 0x37e9};
    gate_slot = 0;
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return;
    for (int k = 0; k < 4; k++) {
        if (planes[k].m.map != 0x26977c || slot_for[planes[k].m.ring] != k + 1) continue;
        for (int g = 0; g < 3; g++) {
            int x = 848 + 512 * g + planes[k].x;
            if (x < 200 || x >= 304 + (ng_screen_w - 320) / 2) continue;
            int slot = 0, left = 0, at = x; // left: the game left the column out. at: it shakes when hit.
            for (int i = 0; i < 5; i++) {
                for (int j = 0; fringe && j < fringe->count; j++) {
                    const SideColumn *c = &fringe->c[j];
                    if (c->tile[0] == first[i] && c->height == 12 && abs(c->x - x) < 20) {
                        slot = 381;
                        left = 1;
                        gate_pal = c->attr >> 8;
                        at = c->x;
                        for (int r = 0; r < 12; r++) gate_tile[r] = c->tile[r] | ((unsigned)(c->attr & 0xf0) << 12);
                        for (int s = 0; s < 382; s++)
                            for (int q = fringe_first[s]; q >= 0; q = fringe_next[q])
                                if (q == j) slot = s;
                    }
                }
                for (int n = 1; !left && n < 381; n++)
                    if (lspc_vram[64 * n] == first[i] && (lspc_vram[64 * n + 1] & 0xf0) == 0x10 &&
                        (lspc_vram[0x8200 + n] & 63) == 12 && abs(column_x(n) - x) < 9 &&
                        n > slot) { // There are two buffers, and the higher slot is on top
                        slot = n;
                        at = column_x(n);
                        gate_pal = lspc_vram[64 * n + 1] >> 8;
                        for (int r = 0; r < 12; r++)
                            gate_tile[r] =
                                lspc_vram[64 * n + 2 * r] | ((unsigned)(lspc_vram[64 * n + 2 * r + 1] & 0xf0) << 12);
                    }
            }
            if (!slot) continue;
            gate_slot = slot;
            gate_x = at + 16;
            gate_y = planes[k].y + 46;
        }
    }
}

// Mission 6's dock door, as in Metal Slug X (same map, same artwork). The game only draws its left 64 pixels, a little
// past the middle of the crossed beams. The right side is the left one turned round about the middle of the cross
// (pixel 52.5), and the lintel in front goes on with its own columns, 48 pixels apart. There are three pictures of the
// door. eye: the row its perspective leaves level. The player walks into the doorway in front of it.
static const struct {
    unsigned list;
    int tile, eye;
} dock_doors[3] = {{0x18aae2, 0x3b4f, 0}, {0x18ab2a, 0x3b6f, 30}, {0x18ab72, 0x3b8f, 120}};

static int jamb_plane;
static int dock_x, dock_y, dock_slot, dock_pic, dock_pal, lintel_x, lintel_y, lintel_pal;

static void dock_open(void) {
    dock_slot = 0;
    jamb_plane = -1;
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return;
    int here = 0;
    for (int k = 0; k < 4; k++)
        if (planes[k].m.map == 0x26caf4 && slot_for[planes[k].m.ring] == k + 1 &&
            planes[k].x + 3840 < 320 + (ng_screen_w - 320) / 2)
            here = k + 1;
    if (!here) return;
    jamb_plane = here - 1;
    int left = planes[here - 1].x + 3776, door = 0, top = 0;
    for (int n = 1; n < 381; n++) {
        int t = lspc_vram[64 * n], a = lspc_vram[64 * n + 1], c = lspc_vram[0x8200 + n];
        if (abs(column_x(n) - left) > 8) continue;
        if ((c & 63) == 8 && (a & 0xff) == 0x10)
            for (int f = 0; f < 3; f++)
                if (t == dock_doors[f].tile) {
                    door = n;
                    dock_pic = f;
                    dock_x = column_x(n);
                    dock_y = (512 - (c >> 7)) & 511;
                    dock_pal = a >> 8;
                }
        if ((c & 63) == 7 && t == 0x3bab && (a & 0xff) == 0x10) {
            top = n;
            lintel_x = column_x(n);
            lintel_y = (512 - (c >> 7)) & 511;
            lintel_pal = a >> 8;
        }
    }
    if (!door || !top) return;
    // The last column of the pair in drawing order.
    dock_slot = door > top ? door : top;
    for (int n = dock_slot + 1; n < dock_slot + 4 && n < 381; n++) {
        int t = lspc_vram[64 * n];
        if ((lspc_vram[0x8200 + n] & 63) == 7 && (t == 0x3ba4 || t == 0x3b9d || t == 0x3b96))
            dock_slot = n;
        else
            break;
    }
}

static void dock_paint(int line, uint32_t *row) {
    int pad = (ng_screen_w - 320) / 2, dy = ((line - dock_y + 128) & 511) - 128,
        ly = ((line - lintel_y + 128) & 511) - 128, e = dock_doors[dock_pic].eye;
    // From the first column the game may have left out.
    for (int x = 312; x < 320 + pad; x++) {
        int p = x - dock_x, m = p < 64 ? p : 105 - p,
            s = p < 64 ? dy : e + ((dy - e) * (4560 + 9 * (m - 12))) / (4560 + 9 * (p - 12));
        if (p < 0) continue;
        if (m >= 0 && dy >= (p < 64 ? 0 : -64) && s >= 0 && s < 128) {
            unsigned tile = ms2_word(dock_doors[dock_pic].list + 16 * (m >> 4) + 2 * (s >> 4)) | 0x10000;
            int ink = s_spr[((tile & s_spr_tiles_mask) << 8) + 16 * (s & 15) + (m & 15)];
            if (ink) row[x + pad] = s_pens[s_pal_bank][dock_pal * 16 + ink];
        }
        if (ly >= 0 && ly < 112) {
            int q = x - lintel_x;
            while (q >= 64) q -= 48;
            unsigned tile = (0x13bab - 7 * (q >> 4) + (ly >> 4));
            int ink = s_spr[((tile & s_spr_tiles_mask) << 8) + 16 * (ly & 15) + (q & 15)];
            if (ink) row[x + pad] = s_pens[s_pal_bank][lintel_pal * 16 + ink];
        }
    }
}

// Mission 6, out of the tunnel. The player comes out from behind a piece of wall left of the lit door (a sprite at map
// x 0 to 27, rows 160 to 239). It ends at the edge of the 4:3 picture. The stone goes on to the left, along the slope
// of the ridge above it, and at the sprite's own slot once more over whoever is behind it.
static int mouth_slot, mouth_x, mouth_y, rock_slot; // rock_slot: after the map's own columns

static void mouth_open(void) {
    mouth_slot = rock_slot = 0;
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return;
    for (int k = 0; k < 4; k++)
        if (planes[k].m.map == 0x279664 && slot_for[planes[k].m.ring] == k + 1 && planes[k].x > -32) {
            mouth_x = planes[k].x;
            mouth_y = planes[k].y;
            rock_slot = planes[k].m.ring + 31;
            for (int n = 1; n < 381; n++)
                if (lspc_vram[64 * n] == 0x3d9c && lspc_vram[64 * n + 1] == 0x2210 && (lspc_vram[0x8200 + n] & 63) == 6)
                    mouth_slot = n;
        }
}

static int mouth_wall(int u, int y, uint32_t *pixel) {
    int d = -u, top = 160 - d / 3, bottom = 239 + d / 3;
    if (u >= 0 || u < -48 || y < top || y >= bottom) return 0;
    int t = (y - top) * 1000 / (bottom - top), z = 8 + t * 79 / 1000; // t: how far down the wall
    // The grain of the smooth slope right of the door, in this wall's tones: darker downwards. Its first pixels lead
    // over from the sprite's own first column.
    int k = temple_tex(0x279664, 17, 118 - d, 163 + t * 55 / 1000) & 15;
    int base = 6000 - (t < 450 ? t : 450) * 2000 / 450 - (t > 450 ? t - 450 : 0) * 700 / 550;
    k = k < 4 ? 4 : k > 7 ? 7 : k;
    if (d < 6) {
        int own = s_spr[(((0x13d9c + (z >> 4)) & s_spr_tiles_mask) << 8) + 16 * (z & 15)];
        base = (base * d + 1000 * own * (6 - d)) / 6;
        k = 6 + (k - 6) * d / 6;
    }
    unsigned n = (unsigned)(d * 1951 + y * 11447 + d * y * 43);
    n = ((n ^ (n >> 6)) * 2654435761u) >> 29;
    int v = (base + (k - 6) * 800 + (int)n * 125) / 1000;
    *pixel = s_pens[s_pal_bank][0x220 + (v < 3 ? 3 : v > 7 ? 7 : v)];
    return 1;
}

// The map's first eight columns, only ever seen in the margin, are unfinished: the rock above the ridge joins on
// column eight, over the game's own first column.
static void rock_paint(int line, uint32_t *row) {
    int pad = (ng_screen_w - 320) / 2, y = line - mouth_y;
    if (y < 0 || y >= 136) return;
    for (int u = 0; u < 8; u++) {
        int x = u + mouth_x, c;
        if (x >= -pad && x < 8 && (c = temple_tex(0x279664, 17, u + 48, y + 2))) row[x + pad] = s_pens[s_pal_bank][c];
    }
}

static void mouth_paint(int line, uint32_t *row) {
    int pad = (ng_screen_w - 320) / 2;
    for (int x = -pad; x < 8; x++) mouth_wall(x - mouth_x, line - mouth_y, &row[x + pad]);
}

static void exit_paint(int line, uint32_t *row) {
    edge_from = exit_x < 312 ? 312 : exit_x;
    edge_top = exit_top;
    edge_draw(&planes[exit_plane], line, row);
    edge_from = -1000;
    edge_top = 0;
}

static void gate_bars(int line, uint32_t *row) {
    int pad = (ng_screen_w - 320) / 2;
    for (int x = gate_x; x < 320 + pad; x++) {
        int d = x - gate_x, e = 7 - (d & 7), y;
        y = spread(line - gate_y, 97, d, e, 26);
        // The chains end at the edge of the 4:3 picture. Past it are the bars alone, from the rows without a chain.
        if (y >= 82 && y < 119) y = 80;
        if (y >= 138 && y < 164) y = 166;
        if (y < 0 || y >= 192) continue;
        unsigned tile = gate_tile[y >> 4];
        int ink = s_spr[((tile & s_spr_tiles_mask) << 8) + 16 * (y & 15) + 15 - e];
        if (ink) row[x + pad] = s_pens[s_pal_bank][gate_pal * 16 + ink];
    }
}

// Whoever goes through the doorway goes behind its right jamb, which is seen from about 390 pixels of width on.
static void jamb_paint(int line, uint32_t *row) {
    const EdgeMap *p = &planes[jamb_plane];
    int pad = (ng_screen_w - 320) / 2, y = (line - p->y) & 511;
    if (y < 192 || y >= 288) return;
    for (int x = p->x + 3869; x < 320 + pad; x++)
        if (x >= 312) dock_edge(p, x - p->x, y, &row[x + pad]);
}

// The bright pipe at Mission 5's sewer start ends where the 4:3 picture does. In the margin its own columns come
// again, 192 pixels to the left, like the map's (side_copy in Metal Slug X's video.c).
static struct {
    int slot, x, y, tile, pal;
} pipe[3];

static int pipes;

static void pipe_open(void) {
    pipes = 0;
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return;
    int here = 0;
    for (int k = 0; k < 4; k++)
        if (planes[k].m.map == 0x26977c && slot_for[planes[k].m.ring] == k + 1 && planes[k].x > -32) here = 1;
    for (int n = 1; here && n < 381 && pipes < 3; n++) {
        int t = lspc_vram[64 * n], c = lspc_vram[0x8200 + n];
        if ((c & 63) != 4 || (lspc_vram[64 * n + 1] & 0xff) != 0x10 || (t != 0x36de && t != 0x36e2 && t != 0x36e6))
            continue;
        pipe[pipes].slot = n;
        pipe[pipes].x = column_x(n) - 192;
        pipe[pipes].y = (512 - (c >> 7)) & 511;
        pipe[pipes].tile = 0x10000 | t;
        pipe[pipes++].pal = lspc_vram[64 * n + 1] >> 8;
    }
}

static void strip_put(int x, int y, int tile, int rows, int pal, int line, uint32_t *row);

// Slot n and what belongs before it have been drawn.
static void exits_after(int n, int line, uint32_t *row) {
    for (int i = 0; i < pipes; i++)
        if (pipe[i].slot == n) {
            strip_put(pipe[i].x, pipe[i].y, pipe[i].tile, 4, pipe[i].pal, line, row);
            pipe[i].slot = -1;
        }
    if (exit_slot && n >= exit_slot) {
        exit_paint(line, row);
        exit_slot = 0;
    }
    if (dock_slot && n >= dock_slot) {
        dock_paint(line, row);
        dock_slot = 0;
    }
    if (jamb_plane >= 0 && n >= 380) jamb_paint(line, row);
    if (rock_slot && n >= rock_slot) {
        rock_paint(line, row);
        rock_slot = 0;
    }
    if (mouth_slot && n >= mouth_slot) {
        mouth_paint(line, row);
        mouth_slot = 0;
    }
    if (gate_slot && n >= gate_slot) {
        gate_bars(line, row);
        gate_slot = 0;
    }
}
