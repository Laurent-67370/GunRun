/* From metalslug by sp00nznet (MIT). Modified by deaconblue5 for GunRun, December 2026. */
/*
 * recomp_main.c — mslug_recomp, the generator: reads the user's ROM files
 * and writes the recompiled C into the build tree.
 */
#include <neogeorecomp/recomp.h>
#include "game.h"

int main(int argc, char **argv) { return ng_recomp_main(argc, argv, &k_mslug); }

/* The translator has no live video output. */
void ms2_interpreted_column(unsigned pc,unsigned d1,unsigned d3,unsigned d6,unsigned a0,unsigned a1,unsigned a2){}
