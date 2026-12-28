#include <neogeorecomp/neogeo.h>
static const uint32_t ms2_live[]={0x30d6,0x30e6,0x30fa,0x310a,0x318e,0x3196,0x31a2,0x31aa,0x898da,0x898de,0x89a88,0x89a8c,0xc0270,0xc0274,
    /* shots: the vehicle gun's window and the laser's two edge stops (bounds2.inc) */
    0x4ff8,0x4ffc,0x8d64,0x8d6e,0};
const ng_game_t k_mslug={
.live_words=ms2_live,
.name="mslug2",.title="Metal Slug 2",.prom_size=0x300000,
.prom={{"241-p1.p1",0,0,0x100000,1},{"241-p2.sp2",0,0x100000,0x200000,1}},
.crom_size=0x2000000,.crom_pairs={{"241-c1.c1","241-c2.c2"},{"241-c3.c3","241-c4.c4"}},
.srom="241-s1.s1",.m1="241-m1.m1",.vrom={"241-v1.v1","241-v2.v2"}};
