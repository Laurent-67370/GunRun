/* 1, 2 and X: Run-ahead, Early frame, One frame less and the readouts (slug_lag.h) between their frame loop (neogeo.c),
 * their window (window.c), their menu and their Display page. With all of them off nothing here touches the game. */
#ifndef SLUG_LAG12_H
#define SLUG_LAG12_H
#include <stdint.h>
#include <neogeorecomp/neogeo.h>
#ifdef __cplusplus
extern "C" {
#endif
/* ---- the frame loop's (neogeo.c) */
/* What it gives: one frame of the game with these controls, unseen and unheard; short_: only up to the vertical blank,
 * where its picture is complete. And its own variables outside the block (tools/sections.py) that a frame changes */
typedef struct {
    void (*run)(const ng_input_t *in, int short_);
    uint32_t *picture;
    void *own[5];
    unsigned own_size[5];
    int *sixty;
} slug_lag_board; /* sixty: 60fps's switch as it stands (fps60.c), or NULL */

void lag_init(const slug_lag_board *);
void lag_sixty(void);                             /* Before begin60(): no 60fps while one of the options is on */
void lag_options_off(void);                       /* 60fps was turned on */
void lag_before(const ng_input_t *in);            /* A frame is about to be run with these controls */
void lag_after(const ng_input_t *in, int quiet);  /* ... it was run and its sound taken; quiet: fast forward */
void lag_idle(void);                              /* The training tools took this frame's place */
const uint32_t *lag_out(const uint32_t *picture); /* tests write down what goes to the window */
const uint32_t *lag_shown(void);                  /* The picture to show: the game's own, or the one ahead */
void lag_lost(void);                              /* The game is somewhere else now: a save loaded, a reset, the menu */
extern int lag_speed_wanted;                      /* The game's speed is on show: the frame loop calls lag_line */
void lag_line(int last); /* The 68000 at the end of line 238 (0) and 239 (1), as 3, 4 and 5 look at it */
int slug_sound_state(
    uint8_t *to, const uint8_t *from, unsigned size); /* ym2610.cpp's: its size; kept in `to`, or put back */
/* ---- the window's */
int lag_on(void);    /* One of the three options is on: the controls are read after the wait, not before */
int lag_watch(void); /* The wait looks at the controls: Early frame, or the readout needs the time of a press */

enum { LAG_WAIT, LAG_AGAIN, LAG_START };

int lag_look(const ng_input_t *held,
    int due); /* In the wait: go on waiting, run the last frame again (lag_again), start the next one now */
const uint32_t *lag_again(const ng_input_t *held); /* The picture to show in place of the last */
void lag_settle(void);                             /* The wait is over */
void lag_awake(void);                              /* A frame's work begins */
void lag_presented(void);                          /* ... and its picture was handed to the screen */
void lag_press(double ms); /* A button or key went down: from then to its picture, handed to the screen */
/* ---- the Display page's (slug_shade.cpp) */
int lag_late(void);          /* The frames of the last 60 in which the game had nothing new */
const char *lag_note(void);  /* A note for a few seconds: an option turned itself down (NULL: none) */
const char *lag_words(void); /* The input lag readout; NULL: off */
#ifdef __cplusplus
}
#endif
#endif
