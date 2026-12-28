// Sprites that Metal Slug 2 leaves out at the edges of the 4:3 picture, drawn only in the margins of Full width.
// Nothing is written to the game's memory. The game keeps two lists in work RAM, used in turn: 380 columns of 12 bytes,
// a table of its objects (sort key and first column) and their two sizes. A finished list is sorted by key and then
// takes SCB slots in that order: upwards from the zone's first slot, or downwards from its last, alternately. Bit 12 of
// a column's second word picks the zone (behind or in front of the market's roof ring, for one). So every column left
// out has an exact place between the columns that were kept. The list on screen is the one whose kept columns are found
// in their slots.
extern uint16_t bus_peek16(uint32_t);
extern int64_t ng_cycles;

typedef struct {
    int x, y, height, rows, index;
    int at[2];    // Drawn before this slot, for a list going up or down
    uint32_t key; // The object's entry in the table
    uint16_t attr, zoom, tile[32];
} SideColumn;

typedef struct {
    short slot[2];
    uint16_t ctl, x, attr;
} Witness;

typedef struct {
    int count, done, nw;
    Witness w[16];
    short order[2][192];
    SideColumn c[192];
} SideList;

static struct {
    SideList list[2];
    int writing, toggle, shown;
    int64_t last;
} ms;

static SideColumn *past60(int b, int before, int extra);
static void full60(int b);
#define LIST_BYTES 0x11d0

static uint32_t peek32(uint32_t a) { return ((uint32_t)bus_peek16(a) << 16) | bus_peek16(a + 2); }

// What the game deletes past the edges of the 4:3 picture goes on in the strip.
enum {
    LEAVE_BASE = 0x15e4,
    LEAVE_SIZE = 0xa8,
    LEAVE_OBJECTS = 105,
    LEAVE_DELETE = 0x234e,
    LEAVE_ATTACK = 0x77f98,
    LEAVE_MISSION = 0xc31e,
    LEAVE_PART = 0xc320,
    LEAVE_ANY = 0x3170,
    LEAVE_LEFT = 0,
    LEAVE_RIGHT = 0x140,
    LEAVE_LISTS = 2
};

#define LEAVE_GAME ms2_p
#include "../leave.inc"

// What can be hit: the game's own two lists.
static void leave_targets(void) {
    static const unsigned T[2] = {0x106030, 0x105cda};
    for (int k = 0; k < 4; k++) {
        unsigned t = T[k & 1], at = bus_peek16(t + 0x302 + (k & 2));
        for (int n = 0; n < 200 && at < 0x300; n++, at = bus_peek16(t + at + 4 + (k & 2))) {
            int i = leave_index(bus_peek16(t + at + 2));
            if (i >= 0 && bus_peek16(t + at) == 0x10) lv.o[i].tag |= 1;
        }
    }
}

// Before b in drawing order? Down a list the objects keep their order, the columns of one object are reversed.
static int side_before(const SideColumn *a, uint32_t key, int index, int down) {
    if (a->key != key) return a->key < key;
    return down ? a->index > index : a->index < index;
}

// The game has gone over to the other list: this one is sorted. Give every column its slot.
static void finish60(int b) {
    ram60at();

    static struct {
        uint32_t key;
        int index, slot[2], zone;
    } k[380];

    SideList *q = &ms.list[b];
    uint32_t base = b ? 0x107c2e : 0x106658, table = base + LIST_BYTES + 2;
    int records = bus_peek16(base + 0x15d2) / 4, n = 0;
    int first[2] = {bus_peek16(0x109204) + 1, bus_peek16(0x10920e) + 1},
        end[2] = {bus_peek16(0x109206) + 1, bus_peek16(0x109210) + 1};
    q->done = 1;
    q->nw = 0;
    if (records > 255) records = 0;
    for (int r = 0; r < records; r++) {
        uint32_t key = peek32(table + 4 * r);
        for (int i = key & 65535; i < LIST_BYTES && n < 380; i += 12) {
            k[n].key = key;
            k[n].index = i;
            k[n].zone = (bus_peek16(base + i + 2) >> 12) & 1;
            n++;
            if (bus_peek16(base + i + 2) & 0x8000) break;
        }
    }
    int up[2] = {first[0], first[1]}, down[2] = {end[0], end[1]};
    for (int i = 0; i < n; i++) k[i].slot[0] = up[k[i].zone]++;
    // Objects from the last to the first, their columns forwards.
    for (int e = n; e > 0;) {
        int s = e - 1;
        while (s > 0 && k[s - 1].key == k[e - 1].key) s--;
        for (int i = s; i < e; i++) k[i].slot[1] = --down[k[i].zone];
        e = s;
    }
    for (int i = 0; i < 16; i++) {
        if (n <= 16 && i >= n) break;
        int j = n <= 16 ? i : i * (n - 1) / 15;
        uint32_t a = base + k[j].index;
        // A list may be longer than its zone. The rest is never shown.
        int z = k[j].zone, s0 = k[j].slot[0] < end[z] ? k[j].slot[0] : 0,
            s1 = k[j].slot[1] >= first[z] ? k[j].slot[1] : 0;
        q->w[q->nw++] = (Witness){{s0, s1}, bus_peek16(a + 4), bus_peek16(a + 6), bus_peek16(a)};
    }
    leave_step(b);
    // Where what is kept goes among them.
    for (int d = 0; d < 2; d++)
        for (int s = 0; s < lv.l[b].n; s++)
            for (int i = 0; i < lv.k[lv.l[b].s[s].kept].n; i++) {
                const SideColumn *c = &lv.k[lv.l[b].s[s].kept].c[i];
                int z = (c->zoom >> 12) & 1, at = 1 << 20, last = first[z];
                for (int j = 0; j < n; j++) {
                    if (k[j].zone != z) continue;
                    if (k[j].key > c->key) {
                        if (k[j].slot[d] < at) at = k[j].slot[d];
                    } else if (k[j].slot[d] >= last)
                        last = k[j].slot[d] + 1;
                }
                if (at == 1 << 20) at = d ? end[z] : last;
                lv.l[b].s[s].at[d][i] = at < 1 ? 1 : at > 381 ? 381 : at;
            }
    for (int d = 0; d < 2; d++) {
        for (int i = 0; i < q->count; i++) {
            SideColumn *c = &q->c[i];
            int z = (c->zoom >> 12) & 1, at = 1 << 20, last = first[z];
            for (int j = 0; j < n; j++) {
                if (k[j].zone != z) continue;
                int after = k[j].key != c->key ? k[j].key > c->key : d ? k[j].index < c->index : k[j].index >= c->index;
                if (after && k[j].slot[d] < at) at = k[j].slot[d];
                if (!after && k[j].slot[d] >= last) last = k[j].slot[d] + 1;
            }
            if (at == 1 << 20) at = d ? end[z] : last;
            c->at[d] = at < 1 ? 1 : at > 381 ? 381 : at;
            int p = i;
            while (p > 0 && side_before(c, q->c[q->order[d][p - 1]].key, q->c[q->order[d][p - 1]].index, d)) {
                q->order[d][p] = q->order[d][p - 1];
                p--;
            }
            q->order[d][p] = i;
        }
    }
}

static void side_finish(int b) {
    finish60(b);
    if (on60) full60(b);
}

static void side_poll(void) {
    int b = bus_peek16(0x106656) >> 15; // The list being written
    if (!ms.list[1 - b].done && ms.writing == 1 - b) side_finish(1 - b);
    // The game turns this byte over after it has put a list on screen. It names the finished one.
    int t = (bus_peek16(0x106656) >> 7) & 1;
    if (t != ms.toggle) {
        ms.shown = 1 - b;
        ms.toggle = t;
    }
}

static void actor_frame(void) {
    if (ng_cycles < ms.last || ng_frame_start - ms.last > 8 * NG_CLOCKS_PER_FRAME) memset(&ms, 0, sizeof ms);
    leave_frame();
}

void submit_ms2(unsigned pc, unsigned d1, unsigned d3, unsigned d6, unsigned a0, unsigned a1, unsigned a2) {
    (void)pc;
    if (ng_screen_w <= 320) narrow60(a1, a2);
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return;
    int b = a2 == 0x107828 ? 0 : a2 == 0x108dfe ? 1 : -1;
    if (b < 0 || a1 < a2 - LIST_BYTES || a1 >= a2 || (a0 & 1)) return;
    side_poll();
    SideList *q = &ms.list[b];
    int index = a1 - (a2 - LIST_BYTES);
    if (ms.writing != b || q->done || (!index && !bus_peek16(a2 + 0x402) && q->count && q->c[q->count - 1].index)) {
        q->count = q->nw = q->done = 0;
        ms.writing = b;
        list60(b);
        leave_begin(b);
    }
    ms.last = ng_cycles;
    note60(b, index);
    {
        int i = leave_drawn(b, leave_a6()), w = (d6 & 127) >> 1;
        LeaveTaken *t = i < 0
            ? NULL
            : leave_take(b, i, lv.o[i].life, (int16_t)d3 - 8, (512 - (d3 >> 16)) & 511, (d6 >> 16) & 63, w);
        if (t) {
            t->c.index = index;
            t->c.key = peek32(a2 + 2 + bus_peek16(a2 + 0x402));
            t->c.attr = d1 >> 16;
            t->c.zoom = (uint16_t)d1;
            for (int k = 0; k < w; k++) t->c.tile[k] = bus_peek16(a0 + 2 * (d1 & 0x2000 ? w - 1 - k : k));
        }
    }
    int x = (int16_t)d3 - 8, pad = (ng_screen_w - 320) / 2;
    int rows = (d6 >> 16) & 63, h = (d6 & 127) >> 1;
    // Just out of the wide picture: kept for the halfway one.
    const int gone = on60 && ((x < -pad - 15 && x >= -pad - 39) || (x >= 320 + pad && x < 344 + pad)) && rows &&
        rows <= 32 && h && h <= 32;
    if (!gone && ((x >= -8 && x < 312) || x < -pad - 15 || x >= 320 + pad || !rows || rows > 32 || !h || h > 32))
        return;
    int y = (512 - (d3 >> 16)) & 511;
    if (y >= 240 && y + rows * 16 < 528) return;
    if (q->count >= 192) return;
    if (!gone) side60(b, q->count);
    SideColumn *c = gone ? past60(b, q->count, 0) : &q->c[q->count++];
    if (!c) return;
    c->x = x;
    c->y = y;
    c->height = h;
    c->rows = rows;
    c->index = index;
    c->key = peek32(a2 + 2 + bus_peek16(a2 + 0x402));
    c->attr = d1 >> 16;
    c->zoom = (uint16_t)d1;
    // Bit 13: upside down, tiles last to first.
    for (int k = 0; k < h; k++) c->tile[k] = bus_peek16(a0 + 2 * (d1 & 0x2000 ? h - 1 - k : k));
}

static int side_seen(const SideList *q, int d) {
    int n = 0;
    for (int i = 0; q->done && i < q->nw; i++) {
        const Witness *w = q->w + i;
        int s = w->slot[d];
        n += s && lspc_vram[0x8200 + s] == w->ctl && lspc_vram[0x8400 + s] == w->x && lspc_vram[s * 64 + 1] == w->attr;
    }
    return n;
}

// Columns by the slot they go before (381: after the last), sorted anew for each line: the list can change in mid
// picture.
static short fringe_first[382], fringe_next[LEAVE_FIRST + LEAVE_ROOM]; // From 192 on: columns of the other list
static const SideList *fringe, *fringe_other;

static const SideColumn *fringe_column(int k) { return k < 192 ? &fringe->c[k] : &fringe_other->c[k - 192]; }

// Is the kept column nearest to this slot in its place on screen?
static int side_near(const SideList *q, int d, int slot) {
    int best = 1000, hit = 0;
    for (int i = 0; i < q->nw; i++) {
        const Witness *w = q->w + i;
        int s = w->slot[d], far = abs(s - slot);
        if (!s || far >= best) continue;
        best = far;
        hit = lspc_vram[0x8200 + s] == w->ctl && lspc_vram[0x8400 + s] == w->x && lspc_vram[s * 64 + 1] == w->attr;
    }
    return hit;
}

#include "exits.inc"

static void fringe_open(void) {
    for (int i = 0; i < 382; i++) fringe_first[i] = -1;
    fringe = fringe_other = NULL;
    exits_open();
    gate_slot = 0;
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return;
    side_poll();
    int best = 0, way = 0, part = 0, back = 0;
    // Two lists may differ in a left out column only: then the one put up last.
    for (int e = 0; e < 2; e++)
        for (int d = 0; d < 2; d++) {
            int b = e ? 1 - ms.shown : ms.shown, n = side_seen(&ms.list[b], d);
            if (n > best && 2 * n >= ms.list[b].nw) {
                best = n;
                way = d;
                fringe = &ms.list[b];
            }
        }
    // The game writes a list slot by slot while the picture is being drawn: until it is through, a part of each is on
    // screen. A column left out then belongs to the one whose kept columns beside it are in their slots.
    if (fringe && best < fringe->nw) {
        const SideList *q = &ms.list[fringe == ms.list];
        for (int d = 0; d < 2; d++) {
            int n = side_seen(q, d);
            if (n > part) {
                part = n;
                back = d;
            }
        }
        if (part) fringe_other = q;
    }
    for (int i = fringe ? fringe->count - 1 : -1; i >= 0; i--) {
        int k = fringe->order[way][i], n = fringe->c[k].at[way];
        if (fringe_other && !side_near(fringe, way, n) && side_near(fringe_other, back, n)) continue;
        fringe_next[k] = fringe_first[n];
        fringe_first[n] = k;
    }
    for (int i = fringe_other ? fringe_other->count - 1 : -1; i >= 0; i--) {
        int k = fringe_other->order[back][i], n = fringe_other->c[k].at[back];
        if (side_near(fringe, way, n) || !side_near(fringe_other, back, n)) continue;
        fringe_next[k + 192] = fringe_first[n];
        fringe_first[n] = k + 192;
    }
    // In front of the others at the same slot: drawn before them.
    for (int e = 0, m = 0; e < 2; e++) {
        const SideList *q = e ? fringe_other : fringe, *r = e ? fringe : fringe_other;
        int d = e ? back : way, o = e ? way : back;
        const LeaveList *l = q ? &lv.l[q - ms.list] : NULL;
        for (int s = 0; l && s < l->n; s++)
            for (int i = 0; i < lv.k[l->s[s].kept].n && m < LEAVE_ROOM; i++) {
                int n = l->s[s].at[d][i];
                if (r && (e ? side_near(r, o, n) || !side_near(q, d, n) : !side_near(q, d, n) && side_near(r, o, n)))
                    continue;
                leave_of[m] = (short)((q - ms.list) << 12 | s << 6 | i);
                fringe_next[LEAVE_FIRST + m] = fringe_first[n];
                fringe_first[n] = LEAVE_FIRST + m++;
            }
    }
    gates_open();
    dock_open();
    mouth_open();
    pipe_open();
}

// Does the list on screen have this column itself?
static int fringe_has(int tile, int x) {
    for (int k = 0; fringe && k < fringe->count; k++)
        if (fringe->c[k].tile[0] == tile && fringe->c[k].x - x <= 16 && x - fringe->c[k].x <= 16) return 1;
    return 0;
}

// A sprite's column in the margins, in front of what is there.
static void strip_put(int x, int y, int tile, int rows, int pal, int line, uint32_t *row) {
    int pad = (ng_screen_w - 320) / 2, dy = ((line - y + 128) & 511) - 128;
    if (dy < 0 || dy >= 16 * rows) return;
    const uint8_t *g = s_spr + (((tile + (dy >> 4)) & s_spr_tiles_mask) << 8) + 16 * (dy & 15);
    for (int j = 0; j < 16; j++)
        if (g[j] && x + j >= -pad && x + j < 320 + pad && (x + j < 8 || x + j >= 312))
            row[x + j + pad] = s_pens[s_pal_bank][pal * 16 + g[j]];
}

// The awning over Mission 1's last shop front. The game only has its left part, up to the edge of the 4:3 picture. The
// whole awning is in the cartridge for the street before it, in the same four pictures of the wind. So its next three
// columns go on from there, as in Metal Slug X. down: how much lower they start.
static void awning_on(const SideColumn *c, int line, uint32_t *row) {
    static const struct {
        int tile, next, down;
    } awning[4] = {{0x2bce, 0x2b65, 4}, {0x2b7e, 0x2b81, 0}, {0x2bdc, 0x2b9c, -1}, {0x2bea, 0x2bb7, -3}};

    if (c->attr != 0xbf10 || c->height != 3 || c->x < 300 || c->x > 324) return;
    for (int f = 0; f < 4; f++)
        if (c->tile[0] == awning[f].tile)
            for (int i = 0; i < 3; i++)
                strip_put(
                    c->x + 16 + 16 * i, c->y + awning[f].down, 0x10000 | (awning[f].next + 3 * i), 3, 0xbf, line, row);
}

static void draw_fringe(int line, uint32_t *row, int slot) {
    int pad = (ng_screen_w - 320) / 2;
    for (int k = fringe_first[slot]; k >= 0; k = fringe_next[k]) {
        if (k >= LEAVE_FIRST) {
            int o = leave_of[k - LEAVE_FIRST];
            leave_put(&lv.l[o >> 12].s[o >> 6 & 63], o & 63, line, row);
            continue;
        }
        const SideColumn *c = fringe_column(k);
        awning_on(c, line, row);
        int dy = (line - c->y) & 511;
        if (dy >= c->rows * 16) continue;
        int hi = dy & 256;
        int z = s_zoom_rom[((c->zoom & 255) << 8) | ((dy & 255) ^ (hi ? 255 : 0))];
        if (hi) z ^= 511;
        if ((z >> 4) >= c->height) continue;
        int a = c->attr;
        unsigned tile = c->tile[z >> 4] | ((a & 240) << 12);
        if (lspc_animation_enabled()) {
            if (a & 8)
                tile = (tile & ~7u) | (lspc_anim_counter & 7);
            else if (a & 4)
                tile = (tile & ~3u) | (lspc_anim_counter & 3);
        }
        const uint8_t *g = s_spr + ((tile & s_spr_tiles_mask) << 8) + 16 * ((z & 15) ^ ((a & 2) ? 15 : 0));
        int x = c->x + pad, seam = seam60(c);
        for (int j = 0; j < 16; j++) {
            if (!s_zoom_x[(c->zoom >> 8) & 15][j]) continue;
            int ink = g[(a & 1) ? 15 - j : j];
            ext_put(ext_view(ng_screen_w, seam), row, x, ink, s_pens[s_pal_bank] + 16 * (a >> 8));
            x++;
        }
    }
}

int save_fringe(FILE *f) {
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return 1;
    return fwrite("MS2EDGE3", 1, 8, f) == 8 && fwrite(&ms, sizeof ms, 1, f) == 1;
}

// A save from an older version has another tag. The margins' sprites are back with the game's next list.
void load_fringe(FILE *f) {
    char tag[8];
    memset(&ms, 0, sizeof ms);
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320 || fread(tag, 1, 8, f) != 8 || memcmp(tag, "MS2EDGE3", 8) ||
        fread(&ms, sizeof ms, 1, f) != 1 || (unsigned)ms.writing > 1 || (unsigned)ms.shown > 1 || ms.last < 0 ||
        ms.last > ng_cycles)
        goto reset;
    for (int b = 0; b < 2; b++) {
        SideList *q = &ms.list[b];
        if ((unsigned)q->count > 192 || (unsigned)q->nw > 16) goto reset;
        for (int i = 0; i < q->nw; i++)
            for (int d = 0; d < 2; d++)
                if ((unsigned)q->w[i].slot[d] > 380) goto reset;
        for (int i = 0; i < q->count; i++) {
            SideColumn *c = &q->c[i];
            if (c->x < -55 || c->x > 359 || (unsigned)c->y > 511 || (unsigned)c->height > 32 || (unsigned)c->rows > 32)
                goto reset;
            if (q->done)
                for (int d = 0; d < 2; d++)
                    if ((unsigned)(c->at[d] - 1) > 380 || (unsigned)q->order[d][i] >= (unsigned)q->count) goto reset;
        }
    }
    return;
reset:
    memset(&ms, 0, sizeof ms);
}
