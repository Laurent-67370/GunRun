// What the picture is drawn from goes through these names, so that a halfway picture can be drawn from copies.
#include <neogeorecomp/bus.h>
#include <neogeorecomp/cpu.h>
#include "../60/fps60.h"
// Where 1 keeps its four layers (first slot at +28, the map at +e, its place at +4 and +8, bit 0 of +c: it is on), its
// scene and its mission.
static const int LAYER60[4] = {0x6f6c, 0x7fe8, 0x8064, 0x80e0};
#define SETTLED60 0

enum { RING60 = 0x28, MAP60 = 0x0e, ON60 = 0x0c, MISSION60 = 0x6ece, PART60 = 0x6ed0, KEY60 = 0xc1c8 };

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
static void outer60(uint32_t *row, int line, int n);
// Pieces that have just left the picture, for the halfway one.
__attribute__((section(".p60"))) static int outs60 = 0;
#define outer60(row, line, n)                                                                                          \
    do {                                                                                                               \
        if (in60 && outs60) outer60(row, line, n);                                                                     \
    } while (0)

static int half60now(void) { return in60 && k60.half; }

static uint16_t ring60(unsigned i); // A word of a layer's ring as the game has it
