// Title, How to Play, Soldier Select and Game Over: the same screens as in Metal Slug 2, built the same way
// (ms2/menu.h), with X's own tiles. Each is found by its known strips. The sides are the picture's own outer edge,
// turned round.
static int menu_strip(int n, int h, int r, int tile) {
    return (lspc_vram[0x8200 + n] & 63) == h && lspc_vram[64 * n + 2 * r] == tile;
}

#include "../howto.h"

static void wide_menu_line(int y, uint32_t *row, int background) {
    int pad = (ng_screen_w - 320) / 2, base = 0, over = 0;
    static int title, step;
    if (pad <= 0 || ng_raw_wide || s_fix_use_bios) return;
    if (background && !y) {
        // The title's red backdrop. The list is reversed on alternate updates.
        title = 0;
        step = 1;
        for (int n = 1; n <= 380 && !title; n++) {
            if (!menu_strip(n, 16, 0, 0x53c) || (lspc_vram[0x8400 + n] >> 7) != 0) continue;
            for (int dir = -1; dir <= 1; dir += 2) {
                int last = n + 19 * dir;
                if (last < 1 || last > 380 || (lspc_vram[0x8400 + last] >> 7) != 304 || !menu_strip(last, 16, 0, 0x53c))
                    continue;
                title = n;
                step = dir;
                break;
            }
        }
    }
    if (background != (title != 0)) return;
    if (title)
        base = title;
    else if (menu_strip(289, 33, 17, 0xf466) && menu_strip(308, 33, 17, 0xf4ae)) {
        how_line(y, row, fix_line.backdrop);
        return;
    } // How to Play
    else if (menu_strip(285, 33, 17, 0xf2dd) && menu_strip(304, 33, 17, 0xf343))
        base = 285; // Soldier Select
    else if (menu_strip(1, 33, 21, 9) && menu_strip(9, 33, 18, 0x30) && menu_strip(20, 33, 19, 0x6a))
        base = over = 1; // Game Over
    else
        return;
    for (int side = 0; side < 2; side++)
        for (int i = 0; i < pad; i++) {
            int t = i % 32, v = 272 + y;
            if (t > 15) t = 31 - t;
            int u = side ? 319 - t : t;
            if (title) {
                v = (y + NG_FIRST_VISIBLE + (lspc_vram[0x8200 + title] >> 7)) & 511;
                if (v >= 256) continue;
            }
            if (over) {
                // The lit sand tapers into the dark soil from the live picture's outer edge. The helmet is never
                // repeated.
                int x = side ? 320 + i : -1 - i, radius = side ? 12 : 20, dy = y - 130,
                    from = 130 + dy * (radius + i) / (i < radius ? radius - i / 2 : radius);
                u = 0;
                v = 272;
                if (i < radius && (unsigned)from < 224 &&
                    i * 16 < radius * (16 - ((x * 7 + y * 11 + (y & 3) * 3) & 15))) {
                    u = side ? 319 : 0;
                    v += from;
                }
            }
            int a = (base + (title ? step : 1) * (u >> 4)) * 64 + 2 * (v >> 4);
            unsigned attr = lspc_vram[a + 1], tile = lspc_vram[a] | ((attr & 240u) << 12);
            unsigned ink = s_spr[((tile & s_spr_tiles_mask) << 8) + 16 * ((v & 15) ^ ((attr & 2) ? 15 : 0)) +
                ((u & 15) ^ ((attr & 1) ? 15 : 0))];
            int x = side ? pad + 320 + i : pad - 1 - i;
            if (ink)
                row[x] = s_pens[s_pal_bank][16 * (attr >> 8) + ink];
            else if (!background)
                row[x] = fix_line.backdrop;
        }
}
