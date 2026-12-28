/* From neogeorecomp by sp00nznet and Danilo P. da Silva's version of it (MIT). Modified by deaconblue5 for GunRun, December 2026. */
/*
 * lspc.c — the LSPC video controller's CPU-facing side: VRAM access
 * ports, the raster line counter, auto-animation and the timer IRQ.
 *
 *   $3C0000 VRAMADDR   (w) set address; (r) VRAM data
 *   $3C0002 VRAMRW     (rw) data; a write advances the address by MOD
 *   $3C0004 VRAMMOD    (rw) signed address increment
 *   $3C0006 LSPCMODE   (w) anim speed / timer control; (r) line counter
 *   $3C0008 TIMERHIGH, $3C000A TIMERLOW, $3C000C IRQACK, $3C000E TIMERSTOP
 *
 * VRAM is 32K words of slow VRAM (sprite tilemaps, fix map) plus 2K words
 * of fast VRAM at $8000 (SCB2-4, sprite lists). The address increment
 * wraps inside the half the address is in, keeping bit 15.
 *
 * The timer counts pixel clocks (6 MHz = two 68k clocks). It fires
 * reload+1 pixels after being loaded; the control bits decide whether it
 * raises IRQ2 and whether it reloads on TIMERLOW writes, at VBlank, or
 * when it expires.
 */
#include "ng_internal.h"
#include "60/fps60.h"
#include <neogeorecomp/cpu.h>
#include <string.h>
#include <stdio.h>

uint16_t lspc_vram[0x10000];
uint8_t  lspc_anim_counter;

static uint16_t s_addr, s_mod;
static uint8_t  s_anim_speed, s_anim_frames, s_anim_disabled;
static uint8_t  s_timer_ctrl;
static uint32_t s_timer_reload;
static int64_t  s_timer_deadline = INT64_MAX;

enum {
    TMR_IRQ_ENABLE   = 0x10,
    TMR_LOAD_ON_LOW  = 0x20,
    TMR_LOAD_VBLANK  = 0x40,
    TMR_LOAD_REPEAT  = 0x80,
};

static uint32_t vram_index(uint16_t a) {
    return (a & 0x8000) ? (0x8000u | (a & 0x07FFu)) : a;
}

/* The LSPC parses a sprite two lines before display and reads its
 * attributes one line before display. Retain earlier values without
 * delaying CPU-visible VRAM updates. Two lines fit in 1024 word
 * strobes even at double CPU speed. FIX fetches share this history with SCB2-4. */
typedef struct {
    int64_t clock;
    uint64_t prev;
    uint16_t old;
} sprite_write;
static sprite_write history[1024];
static uint64_t last_write[0xb00], serial;

static int64_t address_clock;
static void clear_history(void) {
    address_clock = INT64_MIN;
    serial = 0;
    memset(last_write, 0, sizeof last_write);
}
static uint16_t at_clock(unsigned index, int64_t clock, uint16_t value) {
    for (uint64_t i = last_write[index]; i && serial - i < 1024; ) {
        const sprite_write *w = &history[i & 1023];
        if (w->clock < clock) break;
        value = w->old;
        i = w->prev;
    }
    return value;
}

uint16_t lspc_sprite_at(unsigned index, int64_t clock) {
    return at_clock(index, clock, lspc_vram[0x8000 + index]);
}
uint16_t lspc_fix_at(unsigned offset, int64_t clock) {
    return at_clock(0x600 + offset, clock, lspc_vram[0x7000 + offset]);
}
void lspc_reset(void) {
    memset(lspc_vram, 0, sizeof(lspc_vram));
    /* The watchdog pulses RESETP on release. No rising RASTER8 edge
     * occurs during that pulse, so only cold power initializes AA. */
    s_anim_speed = 0; s_anim_frames = 255 - 8; s_anim_disabled = 0; lspc_anim_counter = 0;
    lspc_warm_reset();
}

void lspc_warm_reset(void) {
    clear_history();
    s_addr = 0; s_mod = 1;
    s_timer_ctrl = 0; s_timer_reload = 0; s_timer_deadline = INT64_MAX;
}

int lspc_state_save(FILE *f) {
    uint8_t regs[8];
    regs[0] = s_anim_speed; regs[1] = s_anim_frames; regs[2] = s_anim_disabled;
    regs[3] = lspc_anim_counter; regs[4] = s_timer_ctrl; regs[5] = ng_watchdog_edges; regs[6] = ng_watchdog_restarted; regs[7] = 0;
    if (fwrite(lspc_vram, sizeof(lspc_vram), 1, f) != 1) return -1;
    if (fwrite(&s_addr, 2, 1, f) != 1) return -1;
    if (fwrite(&s_mod, 2, 1, f) != 1) return -1;
    if (fwrite(regs, 1, 8, f) != 8) return -1;
    if (fwrite(&s_timer_reload, 4, 1, f) != 1) return -1;
    return fwrite(&s_timer_deadline, 8, 1, f) == 1 ? 0 : -1;
}

int lspc_state_load(FILE *f) {
    clear_history();
    uint8_t regs[8];
    if (fread(lspc_vram, sizeof(lspc_vram), 1, f) != 1) return -1;
    if (fread(&s_addr, 2, 1, f) != 1) return -1;
    if (fread(&s_mod, 2, 1, f) != 1) return -1;
    if (fread(regs, 1, 8, f) != 8) return -1;
    if (fread(&s_timer_reload, 4, 1, f) != 1) return -1;
    if (fread(&s_timer_deadline, 8, 1, f) != 1) return -1;
    s_anim_speed = regs[0]; s_anim_frames = regs[1]; s_anim_disabled = regs[2];
    lspc_anim_counter = regs[3]; s_timer_ctrl = regs[4]; ng_watchdog_edges = regs[5] & 15;
    ng_watchdog_restarted = regs[6] & 1;
    return 0;
}

static void timer_load(int64_t from) {
    if (s_timer_reload == 0xFFFFFFFFu) { s_timer_deadline = INT64_MAX; return; }
    s_timer_deadline = from + ((int64_t)s_timer_reload + 1) * 2 * ng_cpu_factor;
    exec_event_changed(s_timer_deadline);
}

int64_t lspc_timer_deadline(void) { return s_timer_deadline; }

void lspc_timer_fire(void) {
    int64_t at = s_timer_deadline;
    s_timer_deadline = INT64_MAX;
    if (s_timer_ctrl & TMR_IRQ_ENABLE) ng_irq_pending |= 2;
    if (s_timer_ctrl & TMR_LOAD_REPEAT) timer_load(at);
}

void lspc_vblank(int64_t reload) {
    if (s_timer_ctrl & TMR_LOAD_VBLANK) timer_load(reload);
}

/* The raster counter rolls over independently of the tile enable.
 * At cold start the board has already spent eight frames in reset. */
void lspc_frame_end(void) {
    if (s_anim_frames) s_anim_frames--;
    else {
        s_anim_frames = s_anim_speed;
        lspc_anim_counter++;
    }
}

int lspc_animation_enabled(void) {
    return !s_anim_disabled;
}

uint16_t lspc_read(uint32_t addr) {
    switch (addr & 0x6) {
    case 0x0:
    case 0x2: return lspc_vram[vram_index(s_addr)];
    case 0x4: return s_mod;
    default: {
        /* Line counter: $F8 during the top border, counting up to $1FF at
         * the bottom of the frame; low bits carry the anim counter. */
#if SLUG_GAME == SLUG_MSX
        extern int x_raster_line(void);
        int v = x_raster_line() + 0x100;
#else
        int v = ng_vpos() + 0x100;
#endif
        if (v >= 0x200) v -= NG_LINES_PER_FRAME;
        return (uint16_t)((v << 7) | (lspc_anim_counter & 7));
    }
    }
}

void lspc_write(uint32_t addr, uint16_t v) {
    switch (addr & 0xE) {
    case 0x0: address_clock = ng_cycles; s_addr = v; break;
    case 0x2: {
        unsigned index = vram_index(s_addr);
        int64_t at60 = ng_cycles;
        int fix = index >= 0x7000 && index < 0x7500;
        if ((fix || (index >= 0x8000 && index < 0x8600)) && lspc_vram[index] != v) {
            unsigned n = fix ? 0x600 + index - 0x7000 : index - 0x8000;
            ++serial;
            /* ng_w32 submits the address and data callbacks at one
             * CPU timestamp. For fast VRAM, model four CPU clocks to
             * the second word and three dots to the sprite fetch latch.
             * This is an effective display delay, not a CPU wait. */
            int64_t clock = fix ? exec_video_clock() : ng_cycles;
#if SLUG_GAME == SLUG_MS1
            if (!fix && address_clock == ng_cycles)
                clock += 4 + 6 * ng_cpu_factor;
#else
            if (!fix && address_clock == ng_cycles) {
                extern int64_t exec_sprite_pair_clock(void);
                clock = exec_sprite_pair_clock() + 4 + 6 * ng_cpu_factor;
            }
#endif
            at60 = clock;
            history[serial & 1023] = (sprite_write){clock, last_write[n], lspc_vram[index]};
            last_write[n] = serial;
        }
        address_clock = INT64_MIN;
        if (on60 && (index >= 0x8000 || lspc_vram[index] != v)) wrote60(index, lspc_vram[index], v, at60);
        lspc_vram[index] = v;
        s_addr = (uint16_t)((s_addr & 0x8000) | ((s_addr + s_mod) & 0x7FFF));
        break;
    }
    case 0x4: s_mod = v; break;
    case 0x6:
        s_anim_speed = (uint8_t)(v >> 8);
        s_anim_disabled = (v & 0x08) != 0;
        s_timer_ctrl = (uint8_t)(v & 0xF0);
        break;
    case 0x8: s_timer_reload = (s_timer_reload & 0x0000FFFFu) | ((uint32_t)v << 16); break;
    case 0xA:
        s_timer_reload = (s_timer_reload & 0xFFFF0000u) | v;
        if (s_timer_ctrl & TMR_LOAD_ON_LOW) timer_load(exec_video_clock() + NG_IRQ_SAMPLE);
        break;
    case 0xC:
        if (v & 1) ng_irq_pending &= (uint8_t)~4;
        if (v & 2) ng_irq_pending &= (uint8_t)~2;
        if (v & 4) ng_irq_pending &= (uint8_t)~1;
        exec_irq_changed();
        break;
    case 0xE: break;   /* TIMERSTOP only matters on PAL boards */
    }
}

// A save made at another speed: converts the timer to this run's clock.
void lspc_clock_changed(int64_t from, int64_t to, int made) {
    if (s_timer_deadline != INT64_MAX) s_timer_deadline = to + (s_timer_deadline - from) * ng_cpu_factor / made;
}
