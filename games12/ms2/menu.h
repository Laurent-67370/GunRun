// Only continues the menu planes that are identified, before the common shadow pass.
static int menu_strip(int n, int h, int r, int tile) {
    return (lspc_vram[0x8200 + n] & 63) == h && lspc_vram[64 * n + 2 * r] == tile;
}

#include "../howto.h"

static void wide_menu_line(int game, int y, uint32_t *row, int background) {
    int pad = (ng_screen_w - 320) / 2;
    if (pad <= 0 || s_fix_use_bios) return;
    int base, u, v;
    // The intro allocates the title after a variable number of moving sprites and reverses the list on alternate
    // updates. Find its two live endpoints at frame start, then follow the vertical shake.
    static int title, step;
    if (background && !y) {
        title = 0;
        step = 1;
        for (int n = 1; n <= 380 && !title; n++) {
            if (!menu_strip(n, 16, 0, game == 1 ? 0x752 : 0x9292) || (lspc_vram[0x8400 + n] >> 7) != 0) continue;
            for (int dir = -1; dir <= 1; dir += 2) {
                int last = n + 19 * dir;
                if (last < 1 || last > 380 || (lspc_vram[0x8400 + last] >> 7) != 304) continue;
                if (!menu_strip(last, 16, 0, game == 1 ? 0x782 : 0x9292)) continue;
                title = n;
                step = dir;
                break;
            }
        }
    }
    if (background != (title != 0)) return;
    if (title)
        base = title;
    else if (game == 2 && menu_strip(289, 33, 17, 0x3db) && menu_strip(308, 33, 17, 0x413)) {
        how_line(y, row, fix_line.backdrop);
        return;
    } else if (game == 2 && menu_strip(285, 33, 17, 0xc83c) && menu_strip(304, 33, 17, 0xc891))
        base = 285;
    else if (game == 2 && menu_strip(1, 33, 17, 0x200) && menu_strip(9, 33, 18, 0x229) && menu_strip(17, 33, 18, 0x252))
        base = 1;
    else if (game == 1 && menu_strip(1, 16, 0, 0xda80) && menu_strip(11, 16, 1, 0xdaa8) &&
        menu_strip(20, 16, 3, 0xdad6))
        base = 1;
    else
        return;
    for (int side = 0; side < 2; side++)
        for (int i = 0; i < pad; i++) {
            int x = side ? 320 + i : i - pad;
            if (title) {
                u = (x + 512) % (game == 1 ? 64 : 16);
                v = (y + NG_FIRST_VISIBLE + (lspc_vram[0x8200 + title] >> 7)) & 511;
                if (v >= 256) continue;
            } else if (base == 1) {
                // Match the surrounding soil colour, never duplicate the helmet.
                u = 0;
                v = game == 1 ? 16 : 272;
                // Taper the lit sand into the dark soil using the outside edge of the live artwork, with a fixed pixel
                // dither.
                int d = side ? i : -1 - x;
                int radius = side ? 12 : 20;
                int dy = y - 130;
                int sample = 130 + dy * (radius + d) / ((d < radius ? radius - d / 2 : radius));
                if (d < radius && (unsigned)sample < 224 &&
                    d * 16 < radius * (16 - ((x * 7 + y * 11 + (y & 3) * 3) & 15))) {
                    u = side ? 319 : 0;
                    v += sample;
                }
            } else if (base == 289) {
                u = side ? x - 128 : x + 128;
                v = 272 + 168 + (y + 24) % 48;
            } else {
                int k = side ? i : -1 - x;
                int t = k % 32;
                if (t > 15) t = 31 - t;
                u = side ? 319 - t : t;
                v = 272 + y;
            }
            int a = (base + step * (u >> 4)) * 64 + 2 * (v >> 4);
            unsigned attr = lspc_vram[a + 1], tile = lspc_vram[a] | ((attr & 240u) << 12);
            unsigned ink = s_spr[((tile & s_spr_tiles_mask) << 8) + 16 * ((v & 15) ^ ((attr & 2) ? 15 : 0)) +
                ((u & 15) ^ ((attr & 1) ? 15 : 0))];
            unsigned pen = ink ? 16 * (attr >> 8) + ink : 0;
            row[x + pad] = pen ? s_pens[s_pal_bank][pen] : (background ? row[x + pad] : fix_line.backdrop);
        }
}
