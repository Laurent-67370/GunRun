// SPDX-License-Identifier: GPL-3.0-only
/* A game's window opens as large as the player left it: 1 to 5 and X, 6 (SDL 2 or 3, C or C++; include it after SDL).
 * The size is in the game's folder, "width height shape", in the file the starter names in SLUG_WINDOW. It counts only
 * for the picture's shape it was made for (SLUG_WINDOW_SHAPE). Without those, as in tests, nothing is read or written. */
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Uint32 slug_winsize_new; /* the window that has another size, not written yet */
static unsigned slug_winsize_when;

static inline FILE *slug_winsize_file(int write) {
#ifdef _WIN32
    const wchar_t *name = _wgetenv(L"SLUG_WINDOW");
    return name && *name ? _wfopen(name, write ? L"w" : L"r") : NULL;
#else
    const char *name = getenv("SLUG_WINDOW");
    return name && *name ? fopen(name, write ? "w" : "r") : NULL;
#endif
}

static inline int slug_winsize_shape(void) {
    const char *shape = getenv("SLUG_WINDOW_SHAPE");
    return shape ? atoi(shape) : 0;
}

/* The last size into w and h, no larger than the screen has room for; both stay if there is none. */
static inline void slug_winsize_read(int *w, int *h) {
    int nw = 0, nh = 0, shape = -1;
    SDL_Rect room = {0, 0, 0, 0};
    FILE *f = slug_winsize_file(0);
    if (!f) return;
    if (fscanf(f, "%d %d %d", &nw, &nh, &shape) != 3) shape = -1;
    fclose(f);
    if (shape != slug_winsize_shape() || nw < 160 || nh < 120) return;
#if SDL_MAJOR_VERSION >= 3
    SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &room);
#else
    SDL_GetDisplayUsableBounds(0, &room);
#endif
    if (room.w > 0 && nw > room.w) nw = room.w;
    if (room.h > 0 && nh > room.h) nh = room.h;
    *w = nw;
    *h = nh;
}

/* Sees every event. A new size is written at the first event of another kind half a second later, not for each step of
 * a window being dragged; only then does it say whether it is maximized. Full screen, maximized, minimized, borderless
 * and hidden windows don't count. */
#if SDL_MAJOR_VERSION >= 3
static inline bool SDLCALL slug_winsize_event(void *, SDL_Event *e) {
    const bool sized = e->type == SDL_EVENT_WINDOW_RESIZED, quits = e->type == SDL_EVENT_QUIT;
    const SDL_WindowFlags out = SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED | SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIDDEN;
#else
static inline int SDLCALL slug_winsize_event(void *own, SDL_Event *e) {
    const int sized = e->type == SDL_WINDOWEVENT && e->window.event == SDL_WINDOWEVENT_RESIZED, quits = e->type == SDL_QUIT;
    const Uint32 out = SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED | SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIDDEN;
    (void)own;
#endif
    if (sized) {
        slug_winsize_new = e->window.windowID;
        slug_winsize_when = (unsigned)SDL_GetTicks();
    } else if (slug_winsize_new && (quits || (unsigned)SDL_GetTicks() - slug_winsize_when > 500)) {
        SDL_Window *window = SDL_GetWindowFromID(slug_winsize_new);
        slug_winsize_new = 0;
        if (window && !(SDL_GetWindowFlags(window) & out)) {
            int w = 0, h = 0;
            FILE *f = slug_winsize_file(1);
            SDL_GetWindowSize(window, &w, &h);
            if (f) {
                fprintf(f, "%d %d %d\n", w, h, slug_winsize_shape());
                fclose(f);
            }
        }
    }
    return 1;
}

/* Once, after SDL_Init. */
static inline void slug_winsize_start(void) {
    SDL_AddEventWatch(slug_winsize_event, NULL);
}
