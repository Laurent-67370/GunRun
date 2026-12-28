// For 2, 2 Turbo and X. Scenery that never reacts, and that no camera stop can wait for, is made one margin of camera
// earlier, at the same place in the level, so it doesn't pop up inside the wider picture. Only for Full width. The
// game's own walker reads the scripts through a table, so only script data changes: a list is rebuilt in unused program
// space with the moved entries behind an earlier camera wait, and the table points at the copy. things.py decides what
// may move and writes the tables. The lists of trial 8 (pad 20 and 40) come first, where they were, for games saved in
// them. Nothing else reads those.
static int early_word(const uint8_t *p, int a) { return p[a] << 8 | p[a + 1]; }

static void early_put(uint8_t *p, int a, int v) {
    p[a] = (uint8_t)(v >> 8);
    p[a + 1] = (uint8_t)v;
}

static void early_lists(uint8_t *p, int pad) {
    static const int room[][2] = {EARLY_ROOM};

    enum { ROOMS = sizeof room / sizeof *room, LISTS = sizeof early_thread / sizeof *early_thread };

    int used[ROOMS], total = 0;
    for (int h = 0; h < ROOMS; h++) {
        used[h] = room[h][0];
        for (int a = room[h][0]; a < room[h][1]; a++)
            if (p[a]) return;
    }
    for (int t = 0; t < LISTS; t++) {
        const __typeof__(early_thread[0]) *e = &early_thread[t];
        int slot = EARLY_TABLE + 4 * e->slot, h = 0;
        while (h < ROOMS && used[h] + e->size > room[h][1]) h++;
        if ((e->pad && e->pad != pad) || h == ROOMS) continue;
        int to = used[h];
        if (!e->pad) {
            early_put(p, slot, to >> 16);
            early_put(p, slot + 2, to);
        }
        for (int i = e->first; i < e->first + e->count; i++) {
            const __typeof__(early_piece[0]) *q = &early_piece[i];
            if (q->kind == 1) {
                early_put(p, to, 6);
                early_put(p, to + 2, q->at);
                early_put(p, to + 4, -1);
                to += 6;
                continue;
            }
            memcpy(p + to, p + q->at, q->size);
            // One entry, or a group of them. Those placed from the screen stand `shift` further right.
            if (q->kind == 2)
                for (int a = to, end = to + q->size; a < end && p[a + 1] >= 2; a += p[a + 1])
                    if (p[a] == 7 && p[a + 3] & EARLY_SCREEN) early_put(p, a + 6, early_word(p, a + 6) + q->shift);
            total += !e->pad && q->kind == 2;
            to += q->size;
        }
        used[h] = to;
    }
    fprintf(stderr, "[early] entries made one margin earlier: %d\n", total);
}
