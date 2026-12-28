// What the picture is drawn from goes through these names, so that a halfway picture can be drawn from copies.
#include <neogeorecomp/bus.h>
#include <neogeorecomp/cpu.h>
#include "fps60.h"
// Where the game keeps its four layers (their numbers of slots at RING60, their maps after it, their places at +1c and
// +20), its mission and the part of it, which list it is making, and the slots the lists may take.
#ifdef X60
static const int LAYER60[4] = {0xc72e, 0xd7b6, 0xe83e, 0xe8c6};
#define SETTLED60 1

enum { RING60 = 0x2c, MISSION60 = 0xc2f4, PART60 = 0xc2fa, KEY60 = 0x9946, ZONE60 = 0xb954, ZSTEP60 = 8 };
#else
static const int LAYER60[4] = {0xc538, 0xd5be, 0xe644, 0xe6ca};
#define SETTLED60 0

enum { RING60 = 0x2a, MISSION60 = 0xc31e, PART60 = 0xc320, KEY60 = 0x6656, ZONE60 = 0x9204, ZSTEP60 = 10 };
#endif
extern uint8_t *bus_wram(void);

static uint16_t peek60(uint32_t a) {
    if (in60 && (a >> 16 & 255) == 0x10) {
        a &= 0xfffe;
        return (uint16_t)(ram60[a] << 8 | ram60[a + 1]);
    }
    return bus_peek16(a);
}

static uint8_t *wram60(void) { return in60 ? ram60 : bus_wram(); }

// A word of the video memory as it was at a moment, in the picture drawn again. at_clock in lspc.c does the same for
// the real one.
static uint16_t shift60(int at, uint16_t v, int e);

static uint16_t then60(unsigned h, int64_t t, uint16_t v) {
    for (uint32_t i = k60.now[h]; i && k60.pos - i < LOG60 - 4096;) {
        const write60 *w = &log60[i % LOG60];
        if (w->clock < t) break;
        v = k60.half && i > k60.start && w->nth ? shift60(w->at, w->was, w->nth - 1) : w->was;
        i = w->prev;
    }
    return v;
}

static uint16_t spr60(unsigned i, int64_t t) {
    return in60 ? SETTLED60 && k60.half && k60.listed[i & 511] ? vram60[0x8000 + i] : then60(i, t, vram60[0x8000 + i])
                : lspc_sprite_at(i, t);
}

static uint16_t fix60(unsigned i, int64_t t) {
    return in60 ? then60(0x600 + i, t, vram60[0x7000 + i]) : lspc_fix_at(i, t);
}

#define lspc_vram vram60
#define bus_peek16 peek60
#define bus_wram wram60
#define lspc_sprite_at spr60
#define lspc_fix_at fix60
static void ram60at(void);

static void pal60(int at, uint32_t now) {
    if (on60 && !in60) {
        if (k60.pals < 8192) {
            k60.pal[k60.pals].at = at;
            k60.pal[k60.pals].now = now;
        }
        k60.pals++;
    }
}

static void start60(void);
static void end60(uint32_t *last);
static void mark60(int line, int k);
#ifdef X60
static void drawn60x(int b, int slot, const unsigned *d, const unsigned *a);
#else
static void list60(int list);
static void note60(int list, int index);
static void narrow60(unsigned a1, unsigned a2);
#endif
static void side60(int list, int column);
// How wide the old picture is, in which a column of the sides may not be drawn. 0 halfway.
static int seam60(const void *column);
