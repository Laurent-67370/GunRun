// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp; from cps2recomp's port/shading.h.
// Modified by deaconblue5 for GunRun, December 2026.
//
// Shaders: the picture drawn through a RetroArch shader preset (a .slangp: CRT, scanlines, xBRZ, ScaleFX and the
// rest), by librashader (https://github.com/SnowflakePowered/librashader), through OpenGL. librashader is a library
// beside the program (librashader.dylib, .so, .dll), opened when a shader is first asked for: without it, or with
// a preset it cannot make, there is no shader and the picture goes to the window as it always did.
// librashader needs the window's own OpenGL, which SDL's GPU API keeps to itself, so a window that shows a shader
// is an OpenGL window (SDL_WINDOW_OPENGL) with nothing else drawing to it: the native renderer then draws the board's
// picture with no window of its own (gpu_base.h), and it is read back and handed here.
//
// A game made for a monitor on its side is shaded one of two ways (the Scanline direction feature): its picture as
// the board makes it, the preset's drawing then turned to stand up (`turn`), so the lines run down the screen as on
// the cabinet's turned monitor; or turned first (port/main.cpp) and shaded standing, so they run across.
//
// On desktop Linux all of the window's OpenGL is on a thread of its own, which alone has the context. The game's
// picture is then shown while the game runs its next frame (ShowLater). Done on the game's thread, the wait for the GPU
// to finish the picture, the preset's drawing and the swap come one after the other between two frames, where without
// a shader the GPU works beside the game: on a Steam Deck that adds up to more than a frame with neither processor
// busy. Shown as soon as drawn, as ever, and never more than one picture under way. Every other call here waits for that
// picture first. Elsewhere all is done on the caller's thread (macOS's windows want theirs; Android's lose their surface
// when put aside). NEOGECOMP_SHADE_THREAD=0: on the caller's thread too, to measure against.
#pragma once

#include <SDL3/SDL.h>

#include "../recomp-common/shader_params.h"
#include "slug_hdr.h"

#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace port {

namespace vk {
class Drawer; // slug_shade_vk.h
}

class Shading {
public:
    ~Shading();
    // True if librashader is there to be used (it is opened the first time this is asked); false with the reason
    static bool Available(std::string &error);
    // Takes the window's OpenGL (an OpenGL window, SDL_WINDOW_OPENGL); false with the reason
    // `hdr`: the window's picture in HDR (slug_hdr.h), with these; the window is then a plain one, no OpenGL one, and
    // there may be no shaders at all (LoadList with none) `vulkan`: drawn and shown by Vulkan (slug_shade_vk.h),
    // without any OpenGL: the window is a plain one too. With both, and Vulkan can't draw it: HDR as before, the
    // drawing by OpenGL (Vulkan() is then false)
    bool Open(SDL_Window *window, std::string &error, const slughdr::Look *hdr = nullptr, bool vulkan = false);

    bool Vulkan() const { return m_vk != nullptr; }

    bool Hdr() const { return m_hdr != nullptr || m_light; }

    bool Broken(); // HDR: the screen takes it no more; Vulkan: it stopped working; the window is to be made again
    void SetLook(const slughdr::Look &look);
    // HDR, before a Show of the menu (`shade` false): the picture the menu was drawn over (as large as the menu's), and
    // the game's own with its place in the window: where the menu left `under` as it was, the game is shown as in play
    void SetUnder(const uint32_t *under, int width, int height, const uint32_t *game, int gameWidth, int gameHeight,
        const SDL_FRect &where);
    static void *Native(SDL_Window *window); // The window's own handle, slug_hdr.h's
    void Close();
    // One preset of those drawn with, one after another, each given what the one before it drew
    struct Link {
        // The host's name for it: the same key and file, and it is kept as it is, wherever it goes
        std::string key;
        std::string preset;      // The .slangp file
        // What the next one is given: 0 by the preset, n: n times what it was given itself, -1: the window's
        int size = 0;
        // found by LoadList
        std::string problem;     // why it isn't drawn with, "" when it is
        // Its passes' `#pragma parameter`s, each once, its own value as the preset sets it
        std::vector<recomp::shaders::Parameter> parameters;
        int natural = 2;         // size 0: how many times larger it draws
        double milliseconds = 0; // What a picture took (Through's; 0: not measured)
        void *chain = nullptr;   // librashader's libra_gl_filter_chain_t
        std::vector<std::pair<int, uint32_t>> made; // Its OpenGL objects
        size_t frame = 0;
        uint32_t drawn = 0, drawnFrame = 0; // What it draws into
        int width = 0, height = 0;
        uint32_t deep = 0, deepFrame = 0; // HDR: what the last one draws into, of 10 or 16 bits
        int deepWidth = 0, deepHeight = 0;
        int kind = 0;                     // slughdr::Kind: whether it makes HDR of its own
    };
    // Draws with these from now on. One that can't be loaded is left out, its `problem` says why.
    // `again`: all read again
    void LoadList(std::vector<Link> links, bool again = false);
    const std::vector<Link> &Links() const {
        return m_links;
    }
    bool Loaded() const; // At least one is drawn with
    // A parameter's value in one of them, from the next picture on
    void SetParameter(size_t link, const std::string &name, float value);
    // A picture through them all into `out` (outWidth x outHeight, its first row its top), none of it shown:
    // the menu's background
    bool Through(const uint32_t *pixels, int width, int height, int outWidth, int outHeight,
                 std::vector<uint32_t> &out);
    // The board's frames a second (the presets that move with time count them)
    float framesPerSecond = 60.0f;
    // Shows a picture (`width` x `height` pixels, each red, green, blue and a spare byte in memory) in the
    // rectangle `where` of the window, the rest black: through the preset, or (`shade` false: the menu, which is
    // drawn larger than the game's picture) only fitted, smoothly. `turn`: quarter turns clockwise, after the preset,
    // of what it drew (`where` is the turned picture's place). `overlay`: the overlay over it (SetOverlay)
    void Show(const uint32_t *pixels, int width, int height, const SDL_FRect &where, bool shade, int turn, bool overlay);
    // The same for the game's picture, through the preset and with the overlay, made ready by `picture`, which gives its
    // pixels and size (nullptr: nothing is shown) and which the shader's thread calls where there is one (Threaded); this
    // then returns at once, after any picture before it has been shown. What `picture` uses must not be touched before Wait
    void ShowLater(std::function<const uint32_t *(int &width, int &height)> picture, const SDL_FRect &where, int turn);
    bool Threaded() const {
        return m_threaded;
    }
    // Waits until what was given to ShowLater is shown
    void Wait();
    // What is laid over the picture's rectangle after it, not through the preset (the training tools' writing and the
    // hit boxes, port/hud.h): `width` x `height` pixels, red in the low byte, alpha in the high as how much shows,
    // stretched over `where`, unturned. None (nullptr) lays nothing.
    void SetOverlay(const uint32_t *pixels, int width, int height);
    // What is laid over the whole window after that (the touch controls: port/touch.h), stretched to it smoothly; the
    // same kind of pixels. None (nullptr): nothing
    void SetWindowLayer(const uint32_t *pixels, int width, int height, bool sharp = false);
    // The game's own picture, blurred and dimmed to cover the window, drawn under the picture shown by each Show after
    // this (Side art: Blurred game, port/backdrop.h): the unshaded picture made smaller and smaller and blurred in a few
    // small passes in OpenGL, never read back. Off: none
    // `strength`: Side art blur's choice (port/backdrop.h's BackdropDivisor)
    void SetBackdrop(bool on, int strength = 0) {
        if (on == m_backdrop && strength == m_backdropStrength) {
            return;
        }
        Wait();
        m_backdrop = on;
        m_backdropStrength = strength;
    }
    // Each picture shown waits for the screen's refresh (on: full screen at an arcade monitor's mode, paced by the
    // screen, recomp-common/arcade_screen.h), or (off, as Open leaves it) is shown the moment it is done
    void SetVsync(bool on);
    // For the checks (--window-shot): each picture shown kept, and the last one, its first row its top (set after Wait:
    // the shader's thread looks at it)
    bool keepLast = false;
    bool ReadBack(std::vector<uint32_t> &pixels, int &width, int &height);

private:
    // (the thread: one job at a time, `m_job` empty when there is none)
    bool m_threaded = false, m_stop = false;
    std::thread m_thread;
    std::mutex m_mutex;
    std::condition_variable m_changed;
    std::function<void()> m_job;
    void Run();
    void Give(std::function<void()> job);       // (after the one before; returns at once)
    void Do(const std::function<void()> &job);  // (done when it returns)
    bool LoadNow(Link &link, std::string &error);
    void Free(Link &link);
    void Upload(const uint32_t *pixels, int width, int height); // into m_picture
    // m_picture through them all; the texture that holds the result
    uint32_t Draw(int width, int height, bool timed, bool deep = false);
    std::vector<Link> m_links;
    void ShowNow(const uint32_t *pixels, int width, int height, const SDL_FRect &where, bool shade, int turn, bool overlay);
    void TextureNow(uint32_t &texture, int &haveWidth, int &haveHeight, const uint32_t *pixels, int width, int height, int filter);
    int m_windowWidth = 0, m_windowHeight = 0; // (the window's pixels, asked on the caller's thread for each picture)
    SDL_Window *m_window = nullptr, *m_glWindow = nullptr; // The second: OpenGL's, the same but for HDR
    // HDR
    bool OpenHdr(SDL_Window *window, const slughdr::Look &look, std::string &error);
    void CloseHdr();
    bool OpenLight(SDL_Window *window, const slughdr::Look &look, std::string &error); // All of it by Vulkan
    bool m_light = false;                                                              // It is
    void ShowHdr(const uint32_t *pixels, int width, int height, const SDL_FRect &where, bool shade, bool overlay);
    std::unique_ptr<slughdr::Presenter> m_hdr;
    slughdr::Look m_look;
    uint32_t m_canvas = 0, m_canvasFrame = 0, m_menu = 0, m_hdrProgram = 0;
    int m_canvasWidth = 0, m_canvasHeight = 0, m_menuWidth = 0, m_menuHeight = 0;
    int m_drawnWidth = 0, m_drawnHeight = 0, m_drawnKind = 0; // Draw's result
    std::vector<uint32_t> m_under, m_underGame, m_menuPixels;
    int m_underWidth = 0, m_gameWidth = 0, m_gameHeight = 0;
    SDL_FRect m_underAt{};
    SDL_GLContext m_context = nullptr;
    // Vulkan, in OpenGL's place: the textures' numbers below are then its pictures'
    std::shared_ptr<vk::Drawer> m_vk;

    bool Ready() const { return m_context || m_vk; }

    void Current(); // OpenGL's context, on the thread that draws
    void ShowVulkan(
        const uint32_t *pixels, int width, int height, const SDL_FRect &where, bool shade, int turn, bool overlay);
    bool m_vsync = false; // (SetVsync's)
    // The picture's texture, and a framebuffer for it
    uint32_t m_picture = 0, m_pictureFrame = 0;
    int m_width = 0, m_height = 0;
    std::vector<uint32_t> m_last;
    int m_lastWidth = 0, m_lastHeight = 0;
    void Keep();
    // (the backdrop: its textures with a framebuffer each, a quarter of the picture as shown, an eighth and two a sixteenth,
    // and the program that draws a pass of it)
    bool m_backdrop = false;
    int m_backdropStrength = 0;
    uint32_t m_bd[4] = {}, m_bdFrame[4] = {}, m_bdProgram = 0;
    int m_bdW[4] = {}, m_bdH[4] = {};
    void Backdrop(const SDL_FRect &where, int turn, int windowWidth, int windowHeight);
    void BackdropPass(uint32_t from, int frameIndex, int w, int h, int turn, float stepX, float stepY, float bright, const float *map);
    // (the overlay's texture, and the program that draws a texture into a rectangle of the window, turned or blended)
    uint32_t m_overlay = 0, m_layer = 0, m_program = 0, m_array = 0;
    int m_overlayWidth = 0, m_overlayHeight = 0, m_layerWidth = 0, m_layerHeight = 0;
    // (a texture of these pixels, made again at another size; none deletes it)
    void Texture(uint32_t &texture, int &haveWidth, int &haveHeight, const uint32_t *pixels, int width, int height, int filter);
    // A texture drawn into the window's rectangle at (x, y), w x h of its pixels counted from its foot, turned `turn`
    // quarter turns clockwise; blended by its alpha (not premultiplied) or not
    void Lay(uint32_t texture, int x, int y, int w, int h, int turn, bool blend);
};

} // namespace port
