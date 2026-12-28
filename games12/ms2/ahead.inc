// The stationary wreck can lose its last column while still inside the wide viewport. Track only its confirmed
// position and palette. Drop the cache on a reset, a scene change or discontinuous scroll.
static void ms2_wreck_tail(void) {
    static struct {
        int world, y, attr;
    } last;

    static int64_t clock;
    static int oldcam;
    MS2Plane *p = ms2_plane + 2;
    int cam = p->origin * 16 - p->x;
    if (!ms2_town || cam < 1420 || cam > 1680 || !clock || ng_frame_start - clock != NG_CLOCKS_PER_FRAME ||
        cam < oldcam || cam - oldcam > 10)
        memset(&last, 0, sizeof last);
    if (!ms2_town || cam < 1420 || cam > 1680) return;
    clock = ng_frame_start;
    oldcam = cam;
    int found = 0;
    for (int i = 193; i < 381; i++) {
        if ((lspc_vram[0x8200 + i] & 63) != 3 || lspc_vram[64 * i] != 0xc37d || (lspc_vram[64 * i + 1] & 255) != 16)
            continue;
        int x = ms2_x(i), v = (-(lspc_vram[0x8200 + i] >> 7)) & 511;
        if (x + cam < 1600 || x + cam > 1618 || v < 144 || v > 186) continue;
        found = 1;
        last.world = cam + x;
        last.y = v - p->y;
        last.attr = lspc_vram[64 * i + 1];
    }
    if (!found && last.world && last.world - cam < 0) {
        int x = last.world - cam + (ng_screen_w - 320) / 2;
        int top = p->y + last.y;
        for (int i = 0; i < 3 && x > -16 && ms2_side_n < 80; i++, x -= 16) {
            const int data[] = {0x16d6a4, 0x16d69e, 0x16d690};
            ms2_side[ms2_side_n++] =
                (MS2Side){x, top - (i == 2 ? 16 : 0), i == 2 ? 4 : 3, data[i], last.attr, 193, NULL};
        }
    }
}
