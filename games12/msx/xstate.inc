// Optional tail for older local saves. Reject invalid counts and slot indices before consulting any restored witnesses
// in xlive().
// The scenery history (damaged tiles, the hold in Mission 4's collapse) only exists in the renderer. Without it a save
// made during the collapse would load with empty margins. It is stored after the sprites, with a checksum. Older saves
// have none and start from an empty history.
static uint32_t x_plane_sum(void) {
    const uint8_t *b = (const uint8_t *)planes;
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < sizeof planes; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

static void x_load_planes(FILE *f) {
    char magic[8];
    uint32_t head[2];
    if (fread(magic, 1, 8, f) == 8 && !memcmp(magic, "NGXPLAN1", 8) && fread(head, 4, 2, f) == 2 &&
        head[0] == sizeof planes && fread(planes, sizeof planes, 1, f) == 1 && head[1] == x_plane_sum())
        return;
    memset(planes, 0, sizeof planes);
}

int x_save(FILE *f) {
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return 1;
    return fwrite("NGXEDGE1", 1, 8, f) == 8 && fwrite(&xs, sizeof xs, 1, f) == 1 && fwrite("NGXPLAN1", 1, 8, f) == 8 &&
        fwrite((uint32_t[2]){sizeof planes, x_plane_sum()}, 4, 2, f) == 2 && fwrite(planes, sizeof planes, 1, f) == 1;
}

void x_load(FILE *f) {
    char magic[8];
    {
        memset(&xs, 0, sizeof xs);
        memset(xs_from, 0, sizeof xs_from);
        memset(xs_to, 0, sizeof xs_to);
    }
    memset(planes, 0, sizeof planes);
    if (!ms2_p || ng_raw_wide || ng_screen_w <= 320) return;
    if (fread(magic, 1, 8, f) != 8 || memcmp(magic, "NGXEDGE1", 8) || fread(&xs, sizeof xs, 1, f) != 1 ||
        (unsigned)xs.current > 1 || xs.last < 0 || xs.last > ng_cycles)
        goto bad;
    for (int b = 0; b < 2; b++) {
        SideList *q = xs.bank + b;
        if ((unsigned)q->nw > 16 || (unsigned)q->count > 192) goto bad;
        for (int i = 0; i < q->nw; i++)
            if ((unsigned)q->w[i].slot > 380) goto bad;
        for (int i = 0; i < q->count; i++) {
            SideColumn *c = q->c + i;
            if (c->x < -55 || c->x > 359 || (unsigned)c->y > 511 || (unsigned)c->height > 32 || (unsigned)c->rows > 32)
                goto bad;
        }
    }
    x_load_planes(f);
    return;
bad: {
    memset(&xs, 0, sizeof xs);
    memset(xs_from, 0, sizeof xs_from);
    memset(xs_to, 0, sizeof xs_to);
}
}
