// What the game deletes past the edges of the 4:3 picture goes on in the strips.
#define LEAVE_1

enum {
    LEAVE_BASE = 0x800,
    LEAVE_SIZE = 0xa0,
    LEAVE_OBJECTS = 164,
    LEAVE_DELETE = 0x546,
    LEAVE_ATTACK = 0x283d8,
    LEAVE_MISSION = 0x6ece,
    LEAVE_PART = 0x6ed0,
    LEAVE_ANY = 0x5dd5c,
    LEAVE_LISTS = 3
};

#define LEAVE_GAME 1

typedef struct {
    int x, y, height, rows;
    uint16_t attr, zoom, tile[32];
} SideColumn;

#include "things.h"
#include "../leave.inc"

// What can be hit: the game's own two lists.
static void leave_targets(void) {
    for (int k = 0; k < 2; k++) {
        unsigned h = k ? 0x8a0 : 0x800, order = bus_peek16(0x100010 + h) >> 8, o = leave32(h + 8);
        for (int n = 0; n < 200 && o >> 16 == 0x10 && order < bus_peek16(o + 16) >> 8; n++, o = leave32(o + 8)) {
            uint32_t t = leave32(o + 0x48);
            int i = leave_index(o);
            if (i >= 0 && t && t != 0xffffffff) lv.o[i].tag |= 1;
        }
    }
}

static int leave_own(int b, uint32_t *life) {
    int i = leave_drawn(b, video_object);
    if (i >= 0) *life = lv.o[i].life;
    return i;
}

static short leave_at[383]; // What is kept, by the slot it goes before (+ 1; 0 means nothing)
// Before a picture: the list on screen (every slot knows its call), its columns beside the 4:3 picture, and what is
// kept in it.
static void leave_new(void);

static void leave_picture(void) {
// The halfway picture is drawn from what was there before this, so it takes over what this made of it.
#ifdef lspc_vram
    LEAVE_STAYS static struct {
        typeof(lv) all;
        short at[383], of[LEAVE_ROOM];
    } was = {{0}};

    if (in60) {
        memcpy(&lv, &was.all, sizeof lv);
        memcpy(leave_at, was.at, sizeof leave_at);
        memcpy(leave_of, was.of, sizeof leave_of);
        return;
    }
    leave_new();
    if (on60) {
        memcpy(&was.all, &lv, sizeof lv);
        memcpy(was.at, leave_at, sizeof leave_at);
        memcpy(was.of, leave_of, sizeof leave_of);
    }
#else
    leave_new();
#endif
}

static void leave_new(void) {
    memset(leave_at, 0, sizeof leave_at);
    leave_frame();
    if (!leave_on()) return;
    int votes[3] = {0}, b = 0;
    for (int n = 1; n < 381; n++)
        for (int i = 0; slot_from[n] && i < 3; i++)
            votes[i] += slot_from[n] >= sides[i].c && slot_from[n] < sides[i].c + 384;
    for (int i = 1; i < 3; i++)
        if (votes[i] > votes[b]) b = i;
    if (!votes[b]) return;
    LeaveList *l = lv.l + b;
    if (!l->stepped && l->seq) {
        l->taken = 0;
        for (int n = 0; n < 381; n++) l->own[n].obj = -1;
        for (int n = 1; n < 381; n++) {
            const side_column *c = slot_from[n];
            if (!c || c < sides[b].c || c >= sides[b].c + 384 || c->own < 0) continue;
            l->own[n] = (LeaveNext){c->own, c->life};
            int ctl = lspc_vram[0x8200 + n], rows = ctl & 63;
            if (c->park) continue;
            LeaveTaken *t = leave_take(b, c->own, c->life, c->x, (512 - (ctl >> 7)) & 511, rows, 32);
            if (!t) continue;
            t->c.attr = lspc_vram[64 * n + 1];
            t->c.zoom = lspc_vram[0x8000 + n];
            for (int k = 0; k < 32; k++) t->c.tile[k] = lspc_vram[64 * n + 2 * k];
        }
        leave_step(b);
    }
    for (int s = l->n - 1; s >= 0; s--) {
        const LeaveKept *q = lv.k + l->s[s].kept;
        int at = 0;
        for (int k = 0; k < 8 && !at && q->next[k].obj >= 0; k++)
            for (int n = 1; n < 381 && !at; n++)
                if (l->own[n].obj == q->next[k].obj && l->own[n].life == q->next[k].life) at = n;
        if (!at) at = q->slot;
        leave_of[s] = leave_at[at];
        leave_at[at] = (short)(b << 8 | (s + 1));
    }
}

static void leave_line(int line, uint32_t *row, int n) {
    for (int k = leave_at[n]; k; k = leave_of[(k & 255) - 1]) {
        const LeaveShown *v = &lv.l[k >> 8].s[(k & 255) - 1];
        for (int i = 0; i < lv.k[v->kept].n; i++) leave_put(v, i, line, row);
    }
}
