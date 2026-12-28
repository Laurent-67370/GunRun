// Mission 4: while the street collapses, the game stamps rubble over the visible columns, so the layer no longer
// matches its map. As in Metal Slug X, the last fit is kept and the rubble is taken as drawn. To the left it goes on
// with the game's own finished patch, and further left stands what the camera passed. X's wrecked tank on the right is
// not in this game.
#define STREET4 0x2512d8

static struct {
    int hold, leftdone, pmin, pmax;
    unsigned sig;

    struct {
        int key, patched;
        uint32_t rom;
        uint16_t tile[32], attr[32];
    } rub[64];
} fall;

static void fall_scan(EdgeMap *p) {
    fall.sig = 0;
    for (int j = 0; j < 32; j++) {
        int n = p->m.ring + j, t = lspc_vram[0x8200 + n], sx = ms2_x(n);
        // Columns just past the right edge are loaded early by the game, with their height cleared until they scroll
        // in. They are read too.
        int preload = !(t & 63) && sx >= 160;
        if ((!(t & 63) && !preload) || (t & 64) || sx < 0 || sx > 319 + 64 || ((sx - p->x) & 15)) continue;
        int world = (sx - p->x) >> 4, col = map_column(&p->m, world);
        if (world < 0 || col < 0) continue;
        int h = preload ? 32 : (t & 63) > 32 ? 32 : t & 63, start = ((512 - (t >> 7) - p->y + 8) & 511) / 16, diff = 0;
        __typeof__(fall.rub[0]) *e = &fall.rub[world & 63];
        e->key = world + 1;
        e->rom = 0;
        for (int r = 0; r < 32; r++) {
            int a = (r - start) & 31;
            unsigned tile = a < h ? lspc_vram[n * 64 + 2 * a] : 0, attr = a < h ? lspc_vram[n * 64 + 2 * a + 1] : 0;
            e->tile[r] = tile;
            e->attr[r] = attr;
            if (r < (int)p->m.height && a < h) {
                int same = ms2_word(p->m.map + 4 * (col * p->m.height + r)) == tile;
                diff += !same;
                if (same && tile) e->rom |= 1u << r;
            }
        }
        e->patched = diff > 2;
        if (e->patched) {
            if (world < fall.pmin) fall.pmin = world;
            if (world > fall.pmax) fall.pmax = world;
        }
    }
    for (int i = 0; i < 64; i++)
        if (fall.rub[i].key && fall.rub[i].patched)
            for (int r = 0; r < 32; r++)
                fall.sig = fall.sig * 31u + fall.rub[i].tile[r] * 7u + fall.rub[i].attr[r] + (unsigned)fall.rub[i].key;
}

static int fall_tile(unsigned tile) {
    static uint8_t set[65536 / 8];
    static int ready;
    if (!ready) {
        ready = 1;
        for (unsigned a = 0xcaca6;; a += 12) {
            unsigned m = (ms2_word(a) << 16) | ms2_word(a + 2), w = ms2_word(a + 8), h = ms2_word(a + 10);
            if (m < 0x25cb58 || m >= 0x25e2c4 || !w || w > 64 || !h || h > 32) break;
            for (unsigned i = 0; i < w * h; i++) {
                unsigned tt = ms2_word(m + 4 * i);
                if (tt) set[tt >> 3] |= 1 << (tt & 7);
            }
        }
    }
    return tile && (set[tile >> 3] >> (tile & 7) & 1);
}

static int fall_columns(EdgeMap *p, const MS2MapInfo *m) {
    int n = 0;
    for (int j = 0; j < 32; j++) {
        int c = m->ring + j, t = lspc_vram[0x8200 + c], sx = ms2_x(c);
        if (!(t & 63) || (t & 64) || sx < -16 || sx > 319 || ((sx - p->x) & 15)) continue;
        int world = (sx - p->x) >> 4, col = map_column(m, world);
        // Only the street collapse (worlds 56-90). When stalls are destroyed elsewhere on this map, the ordinary fit
        // stays.
        if (world < 56 || world > 90 || col < 0) continue;
        int h = (t & 63) > 32 ? 32 : t & 63, start = ((512 - (t >> 7) - p->y + 8) & 511) / 16, hits = 0;
        for (int r = 0; r < 32 && r < (int)m->height; r++) {
            int a = (r - start) & 31;
            if (a >= h) continue;
            unsigned tile = lspc_vram[c * 64 + 2 * a];
            hits += fall_tile(tile) && ms2_word(m->map + 4 * (col * m->height + r)) != tile;
        }
        n += hits >= 3;
    }
    return n;
}

static int fall_left(const MS2MapInfo *m) {
    for (int j = 0; j < 32; j++) {
        int c = m->ring + j, hits = 0;
        for (int r = 0; r < 8; r++) {
            unsigned want = ms2_word(0x25cfd8 + 4 * (6 * 8 + r));
            if (!want) continue;
            for (int a = 0; a < 32; a++)
                if (lspc_vram[c * 64 + 2 * a] == want) {
                    hits++;
                    break;
                }
        }
        if (hits >= 4) return 1;
    }
    return 0;
}

static void fall_enter(EdgeMap *p, const MS2MapInfo *m, int was) {
    if (!was) {
        memset(&fall, 0, sizeof fall);
        fall.pmin = 1 << 20;
        fall.pmax = -1;
    }
    fall.hold = 1;
    fall_scan(p);
    if (!fall.leftdone) fall.leftdone = fall_left(m);
}

// One margin pixel of the fallen street. Returns 1 if it is painted or left open, 0 for the map's own.
static int fall_pixel(int world, int r, int u, int y, uint32_t *pixel) {
    unsigned tile, attr;
    if (r < 0 || r >= 32) return 0;
    if (fall.rub[world & 63].key == world + 1 && fall.rub[world & 63].patched) {
        tile = fall.rub[world & 63].tile[r];
        attr = fall.rub[world & 63].attr[r];
    } else if (fall.leftdone && world >= 56 && world <= 62) {
        if (r < 4 || r >= 12) return 0;
        unsigned cell = 0x25cfd8 + 4 * ((world - 56) * 8 + (r - 4));
        tile = ms2_word(cell);
        attr = ms2_word(cell + 2);
    } else
        return 0;
    if (tile) {
        unsigned pen =
            ext_tile_pen(s_spr, s_spr_tiles_mask, tile, attr, u, y, lspc_animation_enabled(), lspc_anim_counter);
        if (pen) *pixel = s_pens[s_pal_bank][pen];
    }
    return 1;
}
