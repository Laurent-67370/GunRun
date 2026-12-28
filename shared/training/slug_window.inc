/* The window's side of the training tools (appended to the players' window.c): the tools' buttons, the overlay over
 * the picture. The pause menu is launcher/shared's. */
#include "slug_training.h"

enum { T_REWIND = 1 << 10, T_BACK = 1 << 11, T_SET = 1 << 12, T_FAST = 1 << 13, T_REPLAY = 1 << 14 }; /* bindings.h's */

static const uint32_t t_bit[5] = {T_REWIND, T_BACK, T_SET, T_FAST, T_REPLAY};

static const char *t_bind(int tool, int pad, int player) { /* Set up buttons may have changed it since the start */
    const char *n = slug_buttons_bind(tool, pad, player);
    return n ? n : slug_bind(tool, pad, player);
}

static SDL_Scancode t_key(int tool, int player) {
    static const SDL_Scancode usual[5] = {
        SDL_SCANCODE_R, SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_BACKSLASH, SDL_SCANCODE_TAB, SDL_SCANCODE_RIGHTBRACKET};
    const char *n = t_bind(tool, 0, player);
    if (!*n) return player ? SDL_SCANCODE_UNKNOWN : usual[tool];
    return SDL_GetScancodeFromName(n);
}

static int t_pad(SDL_GameController *c, int tool, int player) {
    static const char *const usual[5] = {"lefttrigger", "leftshoulder", "rightshoulder", "righttrigger", "rightstick"};
    const char *n = t_bind(tool, 1, player);
    if (!*n) n = usual[tool];
    const SDL_GameControllerButton b = SDL_GameControllerGetButtonFromString(n);
    if (b != SDL_CONTROLLER_BUTTON_INVALID) return SDL_GameControllerGetButton(c, b);
    const SDL_GameControllerAxis a = SDL_GameControllerGetAxisFromString(n);
    return a != SDL_CONTROLLER_AXIS_INVALID && SDL_GameControllerGetAxis(c, a) > 16000;
}

/* A key a tool that is on has is not also the game's (R is player 2's usual up) */
static int slug_key_taken(SDL_Scancode k) {
    for (int t = 0; t < 5; t++)
        if (slug_training_uses(t_bit[t]) && t_key(t, 0) == k) return 1;
    return 0;
}

static uint32_t slug_tools(const ng_input_t *in) {
    (void)in;
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    uint32_t bits = 0;
    for (int t = 0; t < 5; t++) {
        if (!slug_training_uses(t_bit[t])) continue;
        for (int p = 0; p < 2; p++) {
            const SDL_Scancode key = t_key(t, p);
            if ((key != SDL_SCANCODE_UNKNOWN && k[key]) || (s_pad[p] && t_pad(s_pad[p], t, p))) bits |= t_bit[t];
        }
    }
    /* Frame advance's keys (and fast forward's, while stopped) */
    if (k[SDL_SCANCODE_P]) bits |= 1u << 15;
    if (k[SDL_SCANCODE_O]) bits |= 1u << 16;
    if (k[SDL_SCANCODE_RETURN]) bits |= 1u << 20; /* Score attack's box */
    if (slug_train_stopped() && (k[t_key(3, 0)] || (s_pad[0] && t_pad(s_pad[0], 3, 0)))) bits |= T_FAST;
    return bits;
}

static void slug_clear_audio(void) {
    if (s_audio) SDL_ClearQueuedAudio(s_audio);
}

void slug_window_init(void) {
    static const slug_window w = {slug_tools, slug_clear_audio};
    slug_train_window(&w);
}

/* A picture with red in the low byte over, or in place of, the game's */
static void slug_blit(const uint32_t *px, int w, int h, SDL_Rect dst, int blend) {
    static SDL_Texture *tex;
    static int tw, th;
    if (!tex || tw != w || th != h) {
        if (tex) SDL_DestroyTexture(tex);
        tex = SDL_CreateTexture(s_ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, w, h);
        tw = w;
        th = h;
    }
    SDL_SetTextureBlendMode(tex, blend ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    SDL_UpdateTexture(tex, NULL, px, w * 4);
    SDL_RenderCopy(s_ren, tex, NULL, &dst);
}

static int s_chord_wait; /* The menu has just closed: not again before Start is let go (Start alone closes it) */

static int t_chord(void) { /* Start and Back together */
    static int held;
    int both = 0, start = 0;
    for (int i = 0; i < 2; i++) start |= s_pad[i] && SDL_GameControllerGetButton(s_pad[i], SDL_CONTROLLER_BUTTON_START);
    if (!start) s_chord_wait = 0;
    for (int i = 0; i < 2; i++)
        both |= s_pad[i] && SDL_GameControllerGetButton(s_pad[i], SDL_CONTROLLER_BUTTON_START) &&
            SDL_GameControllerGetButton(s_pad[i], SDL_CONTROLLER_BUTTON_BACK);
    const int now = both && !held && !s_chord_wait;
    held = both;
    return now;
}
