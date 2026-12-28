// Objects at the market that the game has not made yet, or has already dropped, although the wide picture still shows
// their place. Whatever the game does submit is drawn from its own list (actors.inc), never from here.
typedef struct {
    int x, y, h, tiles, attr, slot;
    const uint32_t *pens;
} MS2Side;

static MS2Side ms2_side[80];
static int ms2_side_n;
static uint32_t peek32(uint32_t);
#include "ahead.inc"

static void ms2_side_prepare(void) {
    ms2_side_n = 0;
    if (!ms2_p || ng_raw_wide || !ms2_plane[2].valid || ms2_plane[2].origin < 50) return;

    ms2_wreck_tail();
}

// Mission 4's wrecked end boss is one row of columns standing on a common ground line. The game loads every column but
// switches off (height 0) those outside the 4:3 picture. They are shown beside the first one it left on.
static void wreck_off(int slot, int scanline, uint32_t *row) {
    if (slot < 1 || slot > 377 || (lspc_vram[0x8200 + slot] & 63)) return;
    int pad = (ng_screen_w - 320) / 2, raw = lspc_vram[0x8400 + slot] >> 7, m = slot + 1, rows = 0;
    while (m <= slot + 3 && !(lspc_vram[0x8200 + m] & 63)) m++;
    int attr = lspc_vram[64 * slot + 1];
    if (m > slot + 3 || (lspc_vram[0x8200 + m] & 64) || lspc_vram[64 * m + 1] != attr ||
        lspc_vram[0x8000 + slot] != 0xfff)
        return;
    if (((lspc_vram[0x8400 + m] >> 7) - raw & 511) != 16 * (m - slot)) return;
    int x = raw > 400 ? raw - 512 : raw;
    if (x >= 8 || x <= -pad - 16) return;
    for (int k = 0; k < 16; k++) {
        int t = lspc_vram[64 * slot + 2 * k];
        if (!t) break;
        if (t != 0x2f9 && (t < 0x89e8 || t > 0x8a95)) return;
        rows = k + 1;
    }
    if (!rows) return;
    // The common ground line, from the column left on.
    int y = (512 - (lspc_vram[0x8200 + m] >> 7) & 511) + 16 * (lspc_vram[0x8200 + m] & 63) - 16 * rows,
        dy = scanline - y;
    if (dy < 0 || dy >= 16 * rows) return;
    int tile = lspc_vram[64 * slot + 2 * (dy >> 4)] | ((attr & 240) << 12);
    const uint8_t *g = s_spr + ((tile & s_spr_tiles_mask) << 8) + (dy & 15) * 16;
    for (int u = 0; u < 16; u++) {
        int sx = x + u + pad, ink = g[(attr & 1) ? 15 - u : u];
        if (ink && sx >= 0 && sx < pad + 8) row[sx] = s_pens[s_pal_bank][16 * (attr >> 8) + ink];
    }
}

static void ms2_side_draw(int slot, int scanline, uint32_t *row) {
    int pad = (ng_screen_w - 320) / 2;
    for (int i = 0; i < ms2_side_n; i++) {
        const MS2Side *c = &ms2_side[i];
        int y = scanline - c->y;
        if (c->slot != slot || y < 0 || y >= 16 * c->h) continue;
        if (fringe_has(ms2_word(c->tiles), c->x - pad)) continue;
        int tile = ms2_word(c->tiles + 2 * (y >> 4));
        if (!tile) continue;
        tile |= (c->attr & 240) << 12;
        const uint8_t *gfx = s_spr + ((tile & s_spr_tiles_mask) << 8) + (y & 15) * 16;
        for (int u = 0; u < 16; u++) {
            int x = c->x + u;
            if (x < 0 || x >= ng_screen_w || (x >= pad + 8 && x < pad + 312)) continue;
            int ink = gfx[(c->attr & 1) ? 15 - u : u];
            if (ink) row[x] = c->pens ? c->pens[ink] : s_pens[s_pal_bank][16 * (c->attr >> 8) + ink];
        }
    }
}
