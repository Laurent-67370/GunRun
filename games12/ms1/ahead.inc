// Draws what the mission script is about to place just right of the 4:3 picture before the game makes it. Only for
// Full width, and display only. The script's walker (44368) makes an object when the camera reaches the entry's
// trigger, most often 320 pixels from the left edge. That is outside the 4:3 picture, but in the middle of the wide
// margin. Each entry says what is made and where. So until the live object is on screen, its first pose stands at that
// place, in the right margin only. It is made from the game's own list of pieces with its own colours, at the depth the
// game will give it. Nothing is made, moved or timed differently. ahead-poses.inc names the pose of every entry. What
// runs or flies from its first moment is not in it.
#include "ahead-poses.inc"

enum { AHEAD_ITEMS = 24, AHEAD_COLUMNS = 160 };

typedef struct {
    int sx, top, rows, slot, flip, left;
    uint32_t tiles;
    unsigned attr;
    uint32_t *pens;
} ahead_column;

static ahead_column ahead_col[AHEAD_COLUMNS];
static uint32_t ahead_pens[AHEAD_COLUMNS][16];
static int ahead_n, ahead_pals;

// Passed by the walker, but not on screen yet.
static struct {
    uint32_t entry;
    int pose, x, y, screen_y, age;
} ahead_kept[AHEAD_ITEMS];

// In front of the walker at the last picture.
static struct {
    uint32_t entry;
    int pose, x, y, screen_y, screen_x, trigger;
} ahead_next[AHEAD_ITEMS];

static int ahead_next_n;

static void ahead_clear(void) {
    memset(ahead_kept, 0, sizeof ahead_kept);
    ahead_next_n = 0;
    ahead_n = 0;
}

// The object types (word at entry+4) that may be drawn ahead, sorted. They are scenery that never reacts: no hit box,
// and no hit test in its handler. Whatever a shot can hit or destroy, and every type that isn't certain, is not drawn
// ahead. It must react from the first moment it is seen, so it appears when the game makes it.
static const uint16_t ahead_scenery[] = {
    0x100, // Cloud
    0x10f, // Torches on stands
};

static int ahead_is_scenery(uint32_t e) {
    int t = bus_peek16(e + 4);
    for (int i = 0; i < (int)(sizeof ahead_scenery / sizeof *ahead_scenery); i++)
        if (ahead_scenery[i] == t) return 1;
    return 0;
}

static int ahead_find(uint32_t e) {
    int a = 0, b = (int)(sizeof ahead_pose / sizeof *ahead_pose);
    while (a < b) {
        int m = (a + b) / 2;
        if (ahead_pose[m].entry < e)
            a = m + 1;
        else
            b = m;
    }
    return a < (int)(sizeof ahead_pose / sizeof *ahead_pose) && ahead_pose[a].entry == e && ahead_is_scenery(e) ? a
                                                                                                                : -1;
}

int ahead_knows(uint32_t entry) { return ahead_find(entry) >= 0; }

// The end of one command of the script, as in ms1game.c.
static uint32_t ahead_end(uint32_t p, int depth) {
    int op = bus_peek16(p) >> 8;
    if (depth > 16) return 0x100000;
    if (op == 0) return p + 18;
    if (op == 1) return ahead_end(p + 10, depth + 1);
    if (op == 2 || op == 3) {
        for (p += 4; p < 0x100000 && bus_peek16(p) >> 8 != op + 11;) p = ahead_end(p, depth + 1);
        return p + 2;
    }
    if (op == 4 || op == 10 || op == 11) {
        p += 6;
        for (int n = op == 11 ? 3 : 2; n; n--) p = ahead_end(p, depth + 1);
        return p;
    }
    return op < 12 ? p + 4 : 0x100000;
}

// The colours the live one will have: a set the game has loaded already, or the cartridge's own (red, green, blue, 0).
static uint32_t *ahead_colours(int id) {
    static int ids[AHEAD_COLUMNS];
    uint32_t rom = 0x14e00 + 64u * id;
    for (int i = 0; i < ahead_pals; i++)
        if (ids[i] == id) return ahead_pens[i];
    if (ahead_pals >= AHEAD_COLUMNS) return NULL;
    uint32_t *out = ahead_pens[ahead_pals];
    ids[ahead_pals++] = id;
    for (int i = 0; i < 16; i++) {
        unsigned rg = bus_peek16(rom + 4 * i), b = bus_peek16(rom + 4 * i + 2) >> 8, r = rg >> 8, g = rg & 255;
        r &= 31;
        g &= 31;
        b &= 31;
        out[i] = color_to_argb(
            (uint16_t)((r & 1) << 14 | (g & 1) << 13 | (b & 1) << 12 | (r >> 1) << 8 | (g >> 1) << 4 | b >> 1));
    }
    // A set in use follows the scene's fades. One just handed out still holds the colours of its last owner, and a hit
    // makes it flash: neither is a darker copy of the cartridge's.
    for (int b = 0x94; b < 256; b++) {
        if (!bus_peek16(0x1082c8 + 32 * b + 6) || map_long(0x1082c8 + 32 * b + 2) != rom) continue;
        const uint32_t *live = s_pens[s_pal_bank] + 16 * b;
        int same = 1;
        for (int i = 1; i < 16; i++)
            for (int c = 0; c < 24; c += 8)
                if ((int)(live[i] >> c & 255) > (int)(out[i] >> c & 255) + 12) same = 0;
        if (same) {
            memcpy(out, live, 64);
            break;
        }
    }
    return out;
}

// The first sprite slot in front of this depth.
static int ahead_slot(int key) {
    int last = 0;
    for (int n = 0; n < 381; n++) {
        int k = slot_key[n];
        if (k < 0) continue;
        if (k > key) return n;
        last = n + 1;
    }
    return last;
}

// One list of pieces with its corner at ax, ay. left: for the left margin, else for the right one.
static void ahead_pieces(uint32_t p, int flip, int key, int pal, int ax, int ay, int left) {
    int pad = (ng_screen_w - 320) / 2, pieces = bus_peek16(p) >> 8, slot = -1;
    unsigned attr = (bus_peek16(p) & 255) ^ flip;
    for (p += 2; pieces > 0; pieces--) {
        int dx = (int16_t)bus_peek16(p), dy = (int16_t)bus_peek16(p + 2), cols = bus_peek16(p + 4) >> 8,
            rows = bus_peek16(p + 4) & 255;
        p += 6;
        if (!cols || cols > 64 || !rows || rows > 32) return;
        for (int c = 0; c < cols; c++, p += 2 * rows) {
            int sx = pad + (flip ? ax - dx - 16 * (c + 1) : ax + dx + 16 * c);
            if (left ? sx <= -16 || sx >= pad + 8 : sx + 16 <= pad + 312 || sx >= ng_screen_w) continue;
            if (ahead_n >= AHEAD_COLUMNS) continue;
            if (slot < 0) slot = ahead_slot(key);
            uint32_t *pens = ahead_colours(pal);
            if (!pens) return;
            ahead_col[ahead_n++] =
                (ahead_column){sx, 512 - ((ay + dy) & 511), rows, slot, attr & 1, left, p, attr, pens};
        }
    }
}

static void ahead_item(int pose, int x, int y) {
    for (int i = 0; i < ahead_pose[pose].parts; i++) {
        int k = ahead_pose[pose].part + i;
        ahead_pieces(ahead_part[k].list, ahead_part[k].flip, ahead_part[k].key, ahead_part[k].pal,
            x + ahead_part[k].dx, y + ahead_part[k].dy + ahead_pose[pose].up, 0);
    }
}

// Is the live one on screen? Something from the same corner of the game's art, made for the same place (some choose
// between a few first poses), or the first or last column of the leading piece just where the pose has it.
static int ahead_live(int pose, int x, int y) {
    int k = ahead_pose[pose].part;
    uint32_t p = ahead_part[k].list;
    int cols = bus_peek16(p + 6) >> 8, rows = bus_peek16(p + 6) & 255, flip = ahead_part[k].flip,
        dx = (int16_t)bus_peek16(p + 2);
    int top = y + ahead_part[k].dy + ahead_pose[pose].up + (int16_t)bus_peek16(p + 4);
    unsigned tile[2] = {bus_peek16(p + 8), bus_peek16(p + 8 + 2 * rows * (cols - 1))};
    for (int n = 1; n < 381; n++)
        if (slot_from[n]) {
            int d = (int)slot_from[n]->list - (int)ahead_part[k].list, u = slot_from[n]->from - x - ahead_part[k].dx;
            int v = ((lspc_vram[0x8200 + n] >> 7) - top + 256 & 511) - 256;
            if (d >= -0x200 && d <= 0x200 && u >= -12 && u <= 12 && v >= -20 && v <= 20) return 1000 + u;
        }
    for (int n = 1; n < 381; n++)
        for (int i = 0; i < 2; i++) {
            if ((lspc_vram[0x8200 + n] & 63) != rows || lspc_vram[64 * n] != tile[i]) continue;
            int at = dx + 16 * i * (cols - 1);
            int u = ((lspc_vram[0x8400 + n] >> 7) - (x + ahead_part[k].dx + (flip ? -at - 16 : at)) + 256 & 511) - 256;
            int v = ((lspc_vram[0x8200 + n] >> 7) - top + 256 & 511) - 256;
            if (u >= -16 && u <= 16 && v >= -12 && v <= 12) return 1000 + u;
        }
    return 0;
}

static void prepare_ahead(void) {
    static int64_t clock;
    ahead_n = ahead_pals = 0;
    int pad = (ng_screen_w - 320) / 2, go = 0;
    if (pad <= 0) return;
    if (ng_frame_start - clock != NG_CLOCKS_PER_FRAME) ahead_clear();
    clock = ng_frame_start;
    uint32_t at = 0;
    for (uint32_t o = 0x100440; o < 0x106e00 && !at; o += 0xa0)
        if (map_long(o) == 0x44368) {
            at = map_long(o + 0x70) & 0xffffff;
            go = !(bus_peek16(o + 0x74) >> 8);
        }
    if (at < 0xe8000 || at >= 0x100000) {
        ahead_clear();
        return;
    }
    int cam = (int16_t)bus_peek16(0x106f50), up = (int16_t)bus_peek16(0x106f54), lead = (int16_t)bus_peek16(0x106f5c);
    int players = bus_peek16(0x106ed0) & 255;
    // What the walker has passed since the last picture stays until it is seen, but only for a few pictures.
    for (int i = 0; i < ahead_next_n; i++)
        if (ahead_next[i].entry < at && at - ahead_next[i].entry < 0x200)
            for (int k = 0; k < AHEAD_ITEMS; k++)
                if (!ahead_kept[k].entry) {
                    ahead_kept[k].entry = ahead_next[i].entry;
                    ahead_kept[k].pose = ahead_next[i].pose;
                    ahead_kept[k].x = ahead_next[i].x + (ahead_next[i].screen_x ? lead - ahead_next[i].trigger : 0);
                    ahead_kept[k].y = ahead_next[i].y;
                    ahead_kept[k].screen_y = ahead_next[i].screen_y;
                    ahead_kept[k].age = 0;
                    break;
                }
    ahead_next_n = 0;
    int cx = cam + main_dx, cy = up + main_dy;
    for (int k = 0; k < AHEAD_ITEMS; k++)
        if (ahead_kept[k].entry) {
            int x = ahead_kept[k].x - cx;
            int y = 512 - ahead_kept[k].y + (ahead_kept[k].screen_y ? 0 : cy),
                live = ahead_live(ahead_kept[k].pose, x, y);
            if (ahead_kept[k].entry >= at || ++ahead_kept[k].age > 12 || live) {
                ahead_kept[k].entry = 0;
                continue;
            }
            ahead_item(ahead_kept[k].pose, x, y);
        }
    if (!go) return;
    for (int steps = 0; at < 0x100000 && steps < 64; steps++) {
        int op = bus_peek16(at) >> 8, trigger = (int16_t)bus_peek16(at + 2);
        if (op >= 12 || trigger == -1 || op == 5 || op == 6) return;
        if (op == 7 || op == 8 || op == 9) {
            at += 4;
            continue;
        }
        if (trigger > lead + pad + 200) return;
        uint32_t end = ahead_end(at, 0);
        if (op == 0 || op == 2)
            for (uint32_t p = op ? at + 4 : at; p < end && ahead_next_n < AHEAD_ITEMS;) {
                if (bus_peek16(p) >> 8) {
                    if (bus_peek16(p) >> 8 == 13) break;
                    p = ahead_end(p, 0);
                    continue;
                }
                int flags = bus_peek16(p) & 255, x = (int16_t)bus_peek16(p + 6), y = (int16_t)bus_peek16(p + 8),
                    who = flags & 3;
                int pose = ahead_find(p);
                // A trigger that is already behind waits for a fight to end. It comes when that is over, not before.
                if (pose >= 0 && trigger > lead && (!who || (who == 3 ? bus_peek16(0x100608) & 255 : who == players))) {
                    if (flags & 0x80) x += cam + trigger - lead;
                    ahead_item(pose, x - cx, 512 - y + (flags & 0x40 ? 0 : cy));
                    ahead_next[ahead_next_n].entry = p;
                    ahead_next[ahead_next_n].pose = pose;
                    ahead_next[ahead_next_n].x = x;
                    ahead_next[ahead_next_n].y = y;
                    ahead_next[ahead_next_n].screen_x = flags & 0x80;
                    ahead_next[ahead_next_n].trigger = trigger;
                    ahead_next[ahead_next_n++].screen_y = flags & 0x40;
                }
                p += 18;
            }
        at = end;
    }
}

static void draw_ahead(uint32_t *row, int line, int slot) {
    int pad = (ng_screen_w - 320) / 2;
    for (int i = 0; i < ahead_n; i++) {
        const ahead_column *c = &ahead_col[i];
        if (c->slot != slot || !on_line(line, c->top, c->rows)) continue;
        int v = (line - c->top) & 511, t = v >> 4;
        if (t >= c->rows) continue;
        if (c->attr & 2) t = c->rows - 1 - t;
        unsigned code = bus_peek16(c->tiles + 2 * t) | ((c->attr << 12) & 0xf0000u);
        if (c->attr & 8)
            code = (code & ~7u) | (lspc_anim_counter & 7);
        else if (c->attr & 4)
            code = (code & ~3u) | (lspc_anim_counter & 3);
        const uint8_t *gfx =
            s_spr + ((size_t)(code & s_spr_tiles_mask) << 8) + 16 * ((v & 15) ^ (c->attr & 2 ? 15 : 0));
        for (int u = 0; u < 16; u++) {
            int x = c->sx + u, ink = gfx[c->flip ? 15 - u : u];
            if (ink && (c->left ? x >= 0 && x < pad + 8 : x >= pad + 312 && x < ng_screen_w)) row[x] = c->pens[ink];
        }
    }
}
