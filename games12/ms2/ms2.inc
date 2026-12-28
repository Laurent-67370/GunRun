#include "../../shared/extended/layers.h"
#include "ms2_directory.h"
extern uint8_t *bus_wram(void);
// Read-only physical P-ROM offsets avoid touching the CPU's bank selection. Validate the map directory before using
// this revision.
static int ms2_cart;
static const uint8_t *ms2_p;

static unsigned ms2_word(int pos) { return ((unsigned)ms2_p[pos] << 8) | ms2_p[pos + 1]; }

#include "bounds2.inc"

void ms2_video_profile(uint8_t *p, size_t size, int width) {
    ms2_cart = 1;
    ms2_p = NULL;
    if (width <= 320 || size != 0x300000) return;
    ms2_p = p;
    if (ms2_word(0x531ba) != 0x21 || ms2_word(0x531bc) != 0xcdf0 || ms2_word(0x531c6) != 0x22 ||
        ms2_word(0x531c8) != 0x2010 || ms2_word(0x531d2) != 0x22 || ms2_word(0x531d4) != 0x2610)
        ms2_p = NULL;
    ms2_bounds(p, width);
}

typedef struct {
    int ring, map, width, height;
    int first, last, origin, x, y, valid;
    ExtLayer layer;
} MS2Plane;

static MS2Plane ms2_plane[3] = {{1, 0x222610, 128, 11}, {33, 0x222010, 64, 6}, {161, 0x21cdf0, 240, 18}};
static int fringe_has(int tile, int x);

static int ms2_x(int n) { return (((lspc_vram[0x8400 + n] >> 7) + 128) & 511) - 128; }

// Is any sprite inside the 4:3 picture?
static int ms2_occupied(void) {
    static int last = 1;
    for (int i = 0; i < 381; i++) {
        int n = (last + i) % 381, x;
        if (n && (lspc_vram[0x8200 + n] & 63) && (x = ms2_x(n)) > -16 && x < 320) {
            last = n;
            return 1;
        }
    }
    return 0;
}

// The game's own record of the layer that shows this bounded map.
static MS2MapInfo ms2_active(const MS2Plane *p) {
    MS2MapInfo info;
    for (int k = 0; k < 4; k++)
        if (ms2_map_info(ms2_p, bus_wram(), k, &info) && info.map == (unsigned)p->map && !info.base_column &&
            info.width == (unsigned)p->width && info.height == (unsigned)p->height)
            return info;
    return (MS2MapInfo){0};
}

// Fit the live columns to a map window. Use multiple columns to disambiguate repeating sky tiles and tolerate broken
// scenery.
static void ms2_fit(MS2Plane *p) {
    int lo = 0, hi = 0, first = 0, support = 0;
    p->valid = 0;
    // Offscreen slots may still carry the previous window. Choose the strongest contiguous alignment of visible
    // columns, not the minimum X.
    for (int j = 0; j < 32; j++) {
        int n = p->ring + j, t = lspc_vram[0x8200 + n] & 127, x = ms2_x(n);
        if (x < -16 || x > 8 || !t || t > p->height || (lspc_vram[0x8000 + n] & 4095) != 4095) continue;
        int count = 0, last = x;
        for (int k = 0; k <= 20; k++) {
            int slot = p->ring + ((j + k) & 31);
            int h = lspc_vram[0x8200 + slot] & 127;
            if (!h || h > p->height || ms2_x(slot) != x + 16 * k || (lspc_vram[0x8000 + slot] & 4095) != 4095) continue;
            count++;
            last = x + 16 * k;
        }
        if (count > support || (count == support && x < lo)) {
            support = count;
            lo = x;
            hi = last;
            first = n;
        }
    }
    if (support < 12) return;
    // Only bounded maps have a unique horizontal origin. A looping sky can legitimately match a different period of
    // the same texture.
    MS2MapInfo active = {0};
    if (p->ring == 161) active = ms2_active(p);
    int best = 0, bestY = 0;
    for (int col = first - p->ring; col < p->width; col += 32) {
        if (!ext_pose_allowed(p->map, lo - 16 * col, active.map, active.previous_x, 24)) continue;
        int score = 0, total = 0, votes = 0, xx[18], yy[18];
        for (int i = 0; i < 18; i++) {
            int n = p->ring + ((first - p->ring + i) & 31);
            int h = lspc_vram[0x8200 + n] & 127;
            if (!h || h > p->height || ms2_x(n) != lo + 16 * i) continue;
            int c = ext_column(col + i, 0, p->width, p->ring != 161);
            if (c < 0) continue;
            int before = score;
            int addr = p->map + 4 * ((c + 1) * p->height - h);
            for (int k = 0; k < h; k++) {
                total++;
                if (ms2_word(addr + 4 * k) == lspc_vram[64 * n + 2 * k] &&
                    ms2_word(addr + 4 * k + 2) == lspc_vram[64 * n + 2 * k + 1])
                    score++;
            }
            if (score > before) {
                xx[votes] = ms2_x(n) - 16 * i;
                yy[votes++] = (((512 - (lspc_vram[0x8200 + n] >> 7) + 128) & 511) - 128) - (p->height - h) * 16;
            }
        }
        int x, y;
        if (total >= 60 && score > best && score * 4 >= total * 3 && ext_consensus(xx, yy, votes, &x, &y) >= 3) {
            p->origin = col;
            best = score;
            bestY = y;
        }
    }
    if (!best) return;
    p->x = lo;
    p->first = lo;
    p->last = hi + 16;
    p->y = bestY;
    ext_begin(&p->layer, p->map, p->ring, 0, 16 * p->origin - lo, p->y, 128, ng_frame_start, NG_CLOCKS_PER_FRAME);

    for (int i = 0; i < 20; i++) {
        int n = p->ring + ((first - p->ring + i) & 31);
        int h = lspc_vram[0x8200 + n] & 127;
        if (!h || h > p->height || ms2_x(n) != lo + i * 16) continue;
        int c = ext_column(p->origin + i, 0, p->width, p->ring != 161);
        if (c < 0) continue;
        int y = (((512 - (lspc_vram[0x8200 + n] >> 7) + 128) & 511) - 128) - (p->height - h) * 16;
        if (y != p->y) continue;
        ExtStrip *strip = ext_strip(&p->layer, c, 0, 1);
        for (int j = 0; j < h; j++)
            ext_store(strip, j + p->height - h, lspc_vram[n * 64 + j * 2], lspc_vram[n * 64 + j * 2 + 1]);
    }
    p->valid = 1;
}

#include "townfit.inc"

static void ms2_prepare(void) {
    for (int i = 0; i < 3; i++) {
        ms2_plane[i].valid = 0;
        if (ms2_p && !ng_raw_wide && ng_screen_w > 320) ms2_fit(&ms2_plane[i]);
    }
    ms2_town_fit();
}

static void ms2_draw(MS2Plane *p, int scanline, uint32_t *row) {
    if (!p->valid) return;
    int sy = scanline - p->y;
    if (sy < 0 || sy >= p->height * 16) return;
    int pad = (ng_screen_w - 320) / 2;
    for (int side = 0; side < 2; side++) {
        // Include overscan under the actual ring, which may be latched a few pixels later than the start-of-frame
        // snapshot.
        int start = side ? 312 : -pad, end = side ? 320 + pad : 8;
        for (int x = start; x < end; x++) {
            int u = x - p->x + 512;
            int col = p->origin + (u >> 4) - 32;
            int line = sy;
            if (col < 0 && p->ring == 161) {
                // Beyond the map origin, follow the dune slopes with a small source patch that contains no foreground
                // props.
                int d = 512 - u - 16 * p->origin;
                int src = d % 20;
                if (src > 10) src = 20 - src;
                int depth = d + src;
                int slope = sy < 168 ? depth / 6 : sy < 198 ? -depth / 4 : -depth / 7;
                line += slope;
                if (line >= p->height * 16) line = p->height * 16 - 1;
                u = src;
                col = 0;
            }
            // The first sky band repeats after 32 columns.
            if (col < 0 && p->ring == 1) col += 32;
            col = ext_column(col, 0, p->width, p->ring != 161);
            if (col < 0 || line < 0 || line >= 16 * p->height) continue;
            int addr = p->map + 4 * (col * p->height + (line >> 4));
            const ExtCell *saved = ext_read(&p->layer, col, line >> 4);
            unsigned tile = saved ? saved->tile : ms2_word(addr);
            unsigned attr = saved ? saved->attr : ms2_word(addr + 2);
            ext_draw(ext_view(ng_screen_w, 304), row, x + pad, s_spr, s_spr_tiles_mask, tile, attr, u, line,
                lspc_animation_enabled(), lspc_anim_counter, s_pens[s_pal_bank]);
        }
    }
}

// Static props submitted separately from the village map. Their columns are culled independently at the 304px overscan
// edges. Follow a live column where available, since the sprite buffer can trail map scroll.
typedef struct {
    int x, y;
    unsigned tile[6];
} MS2Prop;

static const MS2Prop ms2_props[] = {{704, 72, {0x2ad7, 0x2ad8}}, {712, 56, {0, 0x2ad5, 0x2ad6}},
    {728, 56, {0x2ad2, 0x2ad3, 0x2ad4}}, {744, 56, {0, 0x2ad0, 0x2ad1}}, {760, 56, {0, 0x2ace, 0x2acf}},
    {776, 56, {0, 0x2acc, 0x2acd}}, {792, 56, {0, 0x2aca, 0x2acb}}, {808, 56, {0x2ac7, 0x2ac8, 0x2ac9}},
    {824, 56, {0, 0x2ac5, 0x2ac6}}, {611, 111, {0xe408, 0xe409, 0xe40a, 0xe40b, 0xe40c}},
    {627, 127, {0xe40d, 0xe40e, 0, 0xe40f}}, {643, 129, {0xe410}}, {659, 130, {0xe411}},
    {675, 111, {0xe412, 0xe413, 0xe414, 0xe415, 0xe416}}, {558, 162, {0xe417}}, {574, 141, {0xe418, 0xe419, 0xe41a}},
    {590, 145, {0xe41b, 0xe41c, 0xe41d}}, {606, 145, {0xe41e, 0xe41f, 0xe420}}, {622, 144, {0xe421, 0xe422, 0xe423}},
    {638, 158, {0xe424, 0xe425}}, {621, 117, {0xe3f3}}, {629, 118, {0xe3f4, 0xe3f5, 0xe3f6, 0xe3f7, 0xe3f8}},
    {645, 118, {0xe3f9, 0xe3fa, 0, 0, 0xe3fb}}, {661, 120, {0xe3fc, 0xe3fd}}, {677, 119, {0xe3fe, 0xe3ff}},
    {691, 103, {0xe400, 0xe401, 0xe402, 0xe403, 0xe404, 0xe405}}, {705, 119, {0xe406, 0, 0, 0, 0xe407}}};

static const struct {
    int start, end, attr;
} ms2_groups[] = {{0, 9, 0x5010}, {9, 14, 0x5f20}, {14, 20, 0x7f20}, {20, 27, 0x5f20}};

static int ms2_prop_x[27], ms2_prop_visible;

static void ms2_prepare_props(void) {
    MS2Plane *p = ms2_plane + 2;
    ms2_prop_visible = 0;
    if (!p->valid) return;
    int cam = p->origin * 16 - p->x;
    if (cam < 190 || cam > 900) return;
    for (int g = 0; g < 4; g++) {
        int offset = cam, from = ms2_groups[g].start, to = ms2_groups[g].end;
        unsigned submitted = 0;
        for (int n = 193; n < 381; n++) {
            if (!(lspc_vram[0x8200 + n] & 63) || lspc_vram[n * 64 + 1] != ms2_groups[g].attr) continue;
            for (int i = from; i < to; i++) {
                int k = ms2_props[i].tile[0] ? 0 : 1;
                if (lspc_vram[n * 64 + k * 2] != ms2_props[i].tile[k]) continue;
                int delta = ms2_props[i].x - ms2_x(n);
                if (delta - cam > 16 || delta - cam < -16) continue;
                offset = delta;
                submitted |= 1u << i;
            }
        }
        for (int i = from; i < to; i++) {
            int x = ms2_props[i].x - offset;
            if ((submitted & (1u << i)) || (x >= 0 && x <= 304)) continue;
            ms2_prop_visible |= 1u << i;
            ms2_prop_x[i] = x + (ng_screen_w - 320) / 2;
        }
    }
}

static void ms2_draw_props(int scanline, uint32_t *row) {
    if (!ms2_prop_visible) return;
    int pad = (ng_screen_w - 320) / 2;
    for (int g = 0; g < 4; g++) {
        int a = ms2_groups[g].attr;
        for (int i = ms2_groups[g].start; i < ms2_groups[g].end; i++) {
            if (!(ms2_prop_visible & (1u << i))) continue;
            int v = scanline - ms2_props[i].y;
            if (v < 0 || v >= 96 || !ms2_props[i].tile[v >> 4]) continue;
            if (fringe_has(ms2_props[i].tile[0], ms2_prop_x[i] - pad)) continue;
            unsigned code = ((a & 0xf0) << 12) | ms2_props[i].tile[v >> 4];
            for (int u = 0; u < 16; u++) {
                int x = ms2_prop_x[i] + u;
                if (x < 0 || x >= ng_screen_w || (x >= pad + 8 && x < pad + 312)) continue;
                int ink = s_spr[((code & s_spr_tiles_mask) << 8) + 16 * (v & 15) + u];
                if (ink) row[x] = s_pens[s_pal_bank][16 * (a >> 8) + ink];
            }
        }
    }
}

#include "townprops.inc"

#include "ground.inc"
