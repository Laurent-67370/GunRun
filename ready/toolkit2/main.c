/* From metalslug by sp00nznet (MIT). Modified by deaconblue5 for GunRun, December 2026. */
/*
 * main.c — the Metal Slug player.
 *
 * Everything hardware-related lives in neogeorecomp. This file hands the
 * runtime the ROM set and the table of recompiled routines that
 * mslug_recomp generated from the user's own dump at build time (never
 * committed; see README.md). Without that table the runtime interprets.
 */
#include "game.h"

#ifdef MSLUG_HAVE_RECOMP
extern const ng_func_entry_t ng_recomp_table[];
extern const size_t ng_recomp_count;
#endif

extern void ms2_ground(void);
extern void ms2_video_profile(uint8_t *, size_t, int);
int main(int argc, char **argv) {
    ng_game_t game = k_mslug;
    game.patch = ms2_video_profile;
    game.before_frame = ms2_ground;
#ifdef MSLUG_HAVE_RECOMP
    return ng_main(argc, argv, &game, ng_recomp_table, ng_recomp_count);
#else
    return ng_main(argc, argv, &game, NULL, 0);
#endif
}
