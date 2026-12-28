/* From neogecomp by Tommy McLeroy (GPL-3.0). Modified by deaconblue5 for GunRun, December 2026. */
// SPDX-License-Identifier: GPL-3.0-only
// SDL 3's SDL.h for port/shading.cpp on SDL 2: recomp-common/sdl2's, and the few calls the shaders need besides
#pragma once
#include "sdl2/sdl3_on_sdl2.h" // recomp-common on the include path
typedef void SDL_SharedObject;

inline bool SDL_GL_DestroyContext(SDL_GLContext context) {
    SDL_GL_DeleteContext(context);
    return true;
}
