/* 1, 2 and X: videos, screenshots and runs (slug_capture.h) between their frame loop, their window and their menu */
#ifndef SLUG_CAPTURE12_H
#define SLUG_CAPTURE12_H
#include <stdint.h>
#include <neogeorecomp/neogeo.h>
#ifdef __cplusplus
extern "C" {
#endif
/* The frame loop's */
void cap12_begin(const char *game); /* Before the first frame; the name the game's saves have */
void cap12_turn(ng_input_t *in);    /* Each time round: a run begun, ended or played as asked */
void cap12_before(ng_input_t *in);  /* A frame is about to be run: a run being played gives its controls */
const uint32_t *cap12_shown(
    const uint32_t *fb); /* The picture that goes on screen for it (60fps: maybe a halfway one): given back as it is */
void cap12_after(const ng_input_t *in, const uint32_t *fb, const int16_t *sound, size_t frames); /* ... and was */
void cap12_amend(const ng_input_t *in); /* The frame just run was run again with these controls (Early frame) */
int cap12_filter(void);                 /* slug_qol12.cpp's: the Sound filter as it is set */
void cap12_lost(void);                  /* A save loaded, or the board made anew: a run ends */
int cap12_end(int again); /* The game closes (`again`: to start with other settings): 1, the player's own game is back
                             on the board */
int cap12_plays(void);    /* A run is being played */
/* The window's */
void cap12_shot(const uint32_t *fb);
void cap12_run(void); /* F8 and Shift+F8 */
void cap12_play(void);
#ifdef __cplusplus
}
#endif
#endif
