// SPDX-License-Identifier: GPL-3.0-only
// The window of xxwait.h for Linux, drawn with the SDL 3 library beside this program. If there is no library or no
// screen, the work goes on without a window, and only stderr shows the progress.
#pragma once
#include <SDL3/SDL.h>
#ifndef _WIN32
#include <dlfcn.h>
#endif

namespace xxwait {
class Window {
public:
    // For tests: SLUG_WAIT_SHOT=<file> saves pictures of the window at 0, 50 and 99 % (<file>0.bmp...).
    explicit Window(bool full) : full_(full) {
        thread_ = std::thread([this] { Live(); });
    }

    ~Window() {
        over_ = true;
        thread_.join();
    }

    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;

    // percent: 0 to 100. Returns false when the player closed the window.
    bool Set(int percent) {
        percent_ = std::max(percent_.load(), std::clamp(percent, 0, 100));
        if (percent / 10 > said_) fprintf(stderr, "Getting Metal Slug XX ready: %d%%\n", (said_ = percent / 10) * 10);
        return !stop_;
    }

    bool stopped() const { return stop_; }

private:
    bool full_;
    int said_ = -1;
    std::atomic<bool> over_{false}, stop_{false};
    std::atomic<int> percent_{0};
    std::thread thread_;

    // Loads the library while running, so that slug-go also starts where there is none. (The Windows branch is for
    // tests.)
    static void *Library() {
#ifdef __APPLE__
        return nullptr; // A window belongs to the main thread there, and that one is at work: stderr shows the progress.
#elif defined(__linux__)
        std::error_code ignored;
        const auto beside = std::filesystem::read_symlink("/proc/self/exe", ignored).parent_path() / "libSDL3.so.0";
        void *sdl = dlopen(beside.c_str(), RTLD_NOW | RTLD_LOCAL);
        return sdl ? sdl : dlopen("libSDL3.so.0", RTLD_NOW | RTLD_LOCAL);
#else
        return reinterpret_cast<void *>(LoadLibraryW(L"SDL3.dll"));
#endif
    }

    static void *Name(void *sdl, const char *name) {
#ifndef _WIN32
        return dlsym(sdl, name);
#else
        return reinterpret_cast<void *>(GetProcAddress(static_cast<HMODULE>(sdl), name));
#endif
    }

    void Live() {
        // In tests, no window opens.
        if (const char *quiet = std::getenv("SLUG_QUIET"); quiet && *quiet) return;
        void *sdl = Library();
        if (!sdl) return;
        bool complete = true;
#define SLUG_SDL(name)                                                                                                 \
    const auto name = reinterpret_cast<decltype(&SDL_##name)>(Name(sdl, "SDL_" #name));                                \
    complete = complete && name
        SLUG_SDL(InitSubSystem);
        SLUG_SDL(QuitSubSystem);
        SLUG_SDL(CreateWindow);
        SLUG_SDL(DestroyWindow);
        SLUG_SDL(CreateRenderer);
        SLUG_SDL(DestroyRenderer);

        SLUG_SDL(PollEvent);
        SLUG_SDL(GetCurrentRenderOutputSize);
        SLUG_SDL(SetRenderDrawColor);
        SLUG_SDL(RenderClear);
        SLUG_SDL(RenderFillRect);
        SLUG_SDL(SetRenderScale);

        SLUG_SDL(RenderDebugText);
        SLUG_SDL(RenderPresent);
        SLUG_SDL(RenderReadPixels);
        SLUG_SDL(SaveBMP_IO);
        SLUG_SDL(IOFromFile);
        SLUG_SDL(DestroySurface);
        SLUG_SDL(Delay);

#undef SLUG_SDL
        if (!complete || !InitSubSystem(SDL_INIT_VIDEO)) return;
        SDL_Window *window = CreateWindow("Metal Slug XX", 960, 540, full_ ? SDL_WINDOW_FULLSCREEN : 0);
        SDL_Renderer *renderer = window ? CreateRenderer(window, nullptr) : nullptr;
        const char *shot = std::getenv("SLUG_WAIT_SHOT");
        int next = 0;
        while (renderer && !over_) {
            for (SDL_Event event; PollEvent(&event);)
                if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                    (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE))
                    stop_ = true;
            int width = 0, height = 0;
            GetCurrentRenderOutputSize(renderer, &width, &height);
            const int unit = std::max(1, std::min(width / 40, height / 22)), y = height / 2 - 5 * unit,
                      bar_width = 24 * unit, x = (width - bar_width) / 2, percent = percent_;
            const auto fill = [&](int left, int top, int rect_width, int rect_height, int r, int g, int b) {
                const SDL_FRect area{static_cast<float>(left), static_cast<float>(top), static_cast<float>(rect_width),
                    static_cast<float>(rect_height)};
                SetRenderDrawColor(renderer, static_cast<Uint8>(r), static_cast<Uint8>(g), static_cast<Uint8>(b), 255);
                RenderFillRect(renderer, &area);
            };
            // SDL's own letters are 8 x 8 pixels.
            const auto text = [&](int top, int size, int r, int g, int b, const std::string &words) {
                const float scale = static_cast<float>(std::max(1, size));
                SetRenderDrawColor(renderer, static_cast<Uint8>(r), static_cast<Uint8>(g), static_cast<Uint8>(b), 255);
                SetRenderScale(renderer, scale, scale);
                RenderDebugText(renderer,
                    static_cast<float>(static_cast<int>((width / scale - 8.0f * static_cast<float>(words.size())) / 2)),
                    static_cast<float>(top) / scale, words.c_str());
                SetRenderScale(renderer, 1, 1);
            };
            SetRenderDrawColor(renderer, 24, 25, 17, 255);
            RenderClear(renderer);
            const int small = std::max(1, unit / 12);
            text(y, small * 2, 255, 184, 46, "Getting Metal Slug XX ready");
            text(y + 3 * unit, small, 236, 234, 216, "This only happens the first time.");
            text(y + 3 * unit + 12 * small, small, 236, 234, 216, "The game starts by itself when it's done.");
            fill(x, y + 7 * unit, bar_width, unit, 62, 65, 44);
            fill(x, y + 7 * unit, bar_width * percent / 100, unit, 255, 184, 46);
            text(y + 8 * unit + unit / 2, small, 170, 170, 145, std::to_string(percent) + "%");
            constexpr int shot_at[] = {0, 50, 99, 101};
            for (; shot && percent >= shot_at[next]; next++)
                if (SDL_Surface *picture = RenderReadPixels(renderer, nullptr)) {
                    SaveBMP_IO(picture,
                        IOFromFile((std::string(shot) + std::to_string(shot_at[next]) + ".bmp").c_str(), "wb"), true);
                    DestroySurface(picture);
                }
            RenderPresent(renderer);
            Delay(15);
        }
        if (renderer) DestroyRenderer(renderer);
        if (window) DestroyWindow(window);
        QuitSubSystem(SDL_INIT_VIDEO);
    }
};
} // namespace xxwait
