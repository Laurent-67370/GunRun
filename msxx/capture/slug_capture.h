/* Video, the last 30 seconds and screenshots, one piece of code for all six games (1, 2, 2 Turbo, X and 3, 4, 5).
 * No SDL and no window in it: each game hands over every frame it has run, picture and sound as the board made them, and
 * draws the sign and the notes itself. With nothing on, a call returns at once and no thread is there. */
#ifndef SLUG_CAPTURE_H
#define SLUG_CAPTURE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define SLUG_CAP_TIMES 1 /* XX: the picture comes in 1280 x 720 (the other games: 3) */ // /* each of the game's pixels is 3 x 3 in a video and in a screenshot */
/* `folder` (UTF-8) unless SLUG_CAPTURES names one; `game` begins the files' names; `red_low`: 0xAABBGGRR, else 0xAARRGGBB */
void cap_init(const char *folder, const char *game, int red_low);
void cap_wait(int on);        /* not in real time (tests): the game waits for the encoder, no picture is left out */
void cap_keep(int on);        /* the option Keep the last 30 seconds */
/* a frame was run: its picture (`stride` pixels from line to line) and its sound, two channels of 16 bits; `times`: the frames
 * run since the last call, all with this picture; `filter`: the Sound filter as it is set (0 Off, 1 Soft, 2 Softer), so a video sounds
 * as the player hears it. Volume and mute are not in it */
void cap_frame(const uint32_t *pixels, int width, int height, int stride, const int16_t *sound, size_t frames, int times, int filter);
int cap_idle(void);           /* neither a video nor the last seconds want frames */
void cap_video(void);         /* begins a video, or ends it */
int cap_recording(void);
int cap_seconds(void);        /* of the video so far */
void cap_last(void);          /* the last 30 seconds into a file */
void cap_shot(const uint32_t *pixels, int width, int height, int stride);
void cap_say(const char *words);
const char *cap_note(void);   /* words to show for a moment, once; or NULL */
int cap_writable(void);       /* a file can be made there */
const char *cap_folder(void); /* made if it isn't there; UTF-8 */
int cap_script(long turn);    /* checks (SLUG_CAP_TEST; else always 0): what SLUG_CAP_DO="100:video 700:shot" asks at this turn: 1 video,
                               * 2 last, 4 shot, 8 run, 16 play, 32 right, 64 left, 128 start */
void cap_end(void);           /* the game closes: what is being written is finished */
#ifdef __cplusplus
}
#endif
#endif
