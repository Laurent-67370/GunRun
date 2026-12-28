// Mission 4's cliff, for Full width and display only. Five of its pieces, 128 pixels each, are objects that the stage
// list (96fa8) makes when the camera is 320 pixels before them. They can be shot to pieces and bring soldiers along, so
// they keep that moment, and the game removes them 128 pixels past the left of the 4:3 picture. The wide picture showed
// a hole in the cliff beside it, for as long as the camera stood there. Until a piece is on screen, its first pose
// stands at its place. Once the game has taken it away on the left, it stays as it was last seen, whole or broken,
// until it has left the wide picture too.
enum { CLIFFS = 5, CLIFF_PIECE = 0x270616, CLIFF_LAST = 0x27150a, CLIFF_END = 0x271ac8, CLIFF_COLOURS = 0x95 };

static struct {
    uint32_t list; // As it was last seen, or 0
    int key;
} cliff[CLIFFS];

static void prepare_cliff(void) {
    static const int16_t place[CLIFFS] = {1344, 1600, 1728, 1856, 1984};
    static int full = -1;
    if (full < 0) {
        const char *e = getenv("MSLUG_EXTENDED");
        full = e && !strcmp(e, "1");
    }
    int pad = (ng_screen_w - 320) / 2;
    if (!full || pad <= 0) return;
    if (bus_peek16(0x106ece) >> 8 != 2) {
        memset(cliff, 0, sizeof cliff);
        return;
    }
    int cx = (int16_t)bus_peek16(0x106f50) + main_dx, y = 337 + (int16_t)bus_peek16(0x106f54) + main_dy;
    for (int i = 0; i < CLIFFS; i++) {
        int x = place[i] - cx, seen = 0;
        if (x >= 320 + pad) cliff[i].list = 0;
        if (x >= 320 + pad || x <= -128 - pad) continue;
        for (int n = 1; n < 381 && !seen; n++) {
            const side_column *c = slot_from[n];
            if (!c || c->list < CLIFF_PIECE || c->list >= CLIFF_END || abs(c->from - x) > 12) continue;
            cliff[i].list = c->list;
            cliff[i].key = c->key;
            seen = 1;
        }
        if (seen) continue;
        if (!cliff[i].list && x > 300)
            ahead_pieces(i == CLIFFS - 1 ? CLIFF_LAST : CLIFF_PIECE, 0, 0x200, CLIFF_COLOURS, x, y - 1, 0);
        else if (x < -100) // Never seen after "Pick a part", which goes past too fast for the game, or after a load
            ahead_pieces(cliff[i].list ? cliff[i].list : i == CLIFFS - 1 ? CLIFF_LAST : CLIFF_PIECE, 0,
                cliff[i].list ? cliff[i].key : 0x200, CLIFF_COLOURS, x, y - 1, 1);
    }
}
