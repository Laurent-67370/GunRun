/* From neogeorecomp by sp00nznet and Danilo P. da Silva's version of it (MIT). Modified by deaconblue5 for GunRun, December 2026. */
/*
 * musashi_glue.c — the few Musashi internals the runtime needs, kept in
 * one file so m68kcpu.h's macro namespace (REG_PC, FLAG_Z, ...) stays out
 * of the rest of the runtime.
 */
#include "m68kcpu.h"
#include "musashi_glue.h"

int  mus_stopped(void) { return CPU_STOPPED != 0; }
void mus_clear_stopped(void) { CPU_STOPPED = 0; }
void mus_set_stopped(void) { CPU_STOPPED = STOP_LEVEL_STOP; }
/* Base costs measured from steady-state fx68k program fetches.
 * Keep effective-address costs for memory forms. Never edit the
 * shared Musashi tables, which can be reused after a warm reset. */
static unsigned char neo_cycles[65536];
static unsigned neo_cost(unsigned op) {
    if ((op & 0xfff8) == 0x0280) return 16; /* ANDI.L #imm,Dn */
    unsigned key = op & 0xf1c0, ea = op & 63;
    if ((op & 0xf0f8) == 0x5048) return 8; /* ADDQ/SUBQ.W to An */
    if (key == 0xd0c0 || key == 0x90c0) { /* ADDA/SUBA.W */
        if (ea == 60) return 12;
    }
    if (key == 0xd080 || key == 0x9080 || key == 0xd1c0 || key == 0x91c0 ||
        key == 0xc080 || key == 0x8080) {
        if (ea < 16) return 8; /* long register arithmetic and AND/OR */
        if (ea == 60) return 16;
    }
    return CYC_INSTRUCTION[op];
}
void mus_use_neo_cycles(void) {
    for (unsigned op = 0; op < 65536; ++op)
        neo_cycles[op] = (unsigned char)neo_cost(op);
    CYC_INSTRUCTION = neo_cycles;
}
int mus_base_cycles(unsigned opcode) {
    return (int)neo_cost(opcode & 0xffff);
}

/* 68000 divide timing (Jorge Cwik). Return the adjustment to the
 * Musashi worst-case table. Both execution engines call this helper. */
int ng_div_adjust(unsigned d, unsigned operand, int signed_op) {
    unsigned v = operand & 65535u;
    if (!v) return 0;
    if (signed_op) {
        int negative = d >> 31;
        unsigned mag = negative ? 0u - d : d;
        unsigned divisor = v >= 32768 ? 65536 - v : v;
        if ((mag >> 16) >= divisor) return 16 + 2 * negative - 158;
        int delta = -6 + 2 * negative;
        if (v < 32768) delta += negative ? 2 : -2;
        unsigned bits = (mag / divisor) >> 1;
        while (bits) { delta -= 2; bits &= bits - 1; }
        return delta;
    }
    if ((d >> 16) >= v) return 10 - 140;
    int delta = -4;
    for (int bit = 15; bit > 0; --bit) {
        unsigned rem = d >> bit;
        if (rem >= v) {
            delta -= rem >= 65536 ? 4 : 2;
            d -= v << bit;
        }
    }
    return delta;
}
