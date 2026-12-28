// SPDX-License-Identifier: GPL-3.0-only
// The window with a progress bar that is shown while Metal Slug XX is prepared for the first time (goxx.h). Closing it,
// or Esc, stops the work. Nothing half done is kept, so the next start begins again.
#pragma once
#include <algorithm>
#include <atomic>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#ifndef _WIN32
#include "xxwait_linux.h"
#else
namespace xxwait {
class Window {
public:
    // For tests: MSXX_HIDDEN keeps the window hidden. SLUG_WAIT_SHOT=<file> saves pictures of it at 0, 50 and 99 %
    // (<file>0.bmp...).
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
        return !stop_;
    }

    bool stopped() const { return stop_; }

private:
    bool full_;
    std::atomic<bool> over_{false}, stop_{false};
    std::atomic<int> percent_{0};
    std::thread thread_;

    static LRESULT CALLBACK Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
        auto *self = reinterpret_cast<Window *>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (message == WM_CLOSE || (message == WM_KEYDOWN && wparam == VK_ESCAPE)) {
            if (self) self->stop_ = true;
            return 0;
        }
        if (message == WM_ERASEBKGND) return 1;
        if (message == WM_PAINT && self) {
            PAINTSTRUCT paint;
            HDC target = BeginPaint(window, &paint);
            RECT area;
            GetClientRect(window, &area);
            self->Draw(target, area.right, area.bottom);
            EndPaint(window, &paint);
            return 0;
        }
        return DefWindowProcW(window, message, wparam, lparam);
    }

    static void Fill(HDC dc, int x, int y, int w, int h, COLORREF colour) {
        const RECT area{x, y, x + w, y + h};
        const HBRUSH brush = CreateSolidBrush(colour);
        FillRect(dc, &area, brush);
        DeleteObject(brush);
    }

    static void Text(HDC dc, int width, int y, int height, int weight, COLORREF colour, const wchar_t *text) {
        const HFONT font =
            CreateFontW(-height, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        const HGDIOBJ old_font = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, colour);
        RECT area{0, y, width, y + height * 2};
        DrawTextW(dc, text, -1, &area, DT_CENTER | DT_TOP | DT_SINGLELINE);
        SelectObject(dc, old_font);
        DeleteObject(font);
    }

    // Draws into a bitmap first, so that the window doesn't flicker.
    void Draw(HDC target, int w, int h) {
        if (w < 1 || h < 1) return;
        const HDC dc = CreateCompatibleDC(target);
        const HBITMAP bitmap = CreateCompatibleBitmap(target, w, h);
        const HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
        const int unit = std::max(1, std::min(w / 40, h / 22)), y = h / 2 - 5 * unit, bar_width = 24 * unit,
                  x = (w - bar_width) / 2, percent = percent_;
        Fill(dc, 0, 0, w, h, RGB(24, 25, 17));
        Text(dc, w, y, unit * 5 / 3, FW_BOLD, RGB(255, 184, 46), L"Getting Metal Slug XX ready");
        Text(dc, w, y + 3 * unit, unit * 9 / 10, FW_NORMAL, RGB(236, 234, 216),
            L"This only happens the first time. The game starts by itself when it's done.");
        Fill(dc, x, y + 6 * unit, bar_width, unit, RGB(62, 65, 44));
        Fill(dc, x, y + 6 * unit, bar_width * percent / 100, unit, RGB(255, 184, 46));
        Text(dc, w, y + 7 * unit + unit / 2, unit * 9 / 10, FW_NORMAL, RGB(170, 170, 145),
            (std::to_wstring(percent) + L"%").c_str());
        BitBlt(target, 0, 0, w, h, dc, 0, 0, SRCCOPY);
        SelectObject(dc, old_bitmap);
        DeleteObject(bitmap);
        DeleteDC(dc);
    }

    // Only for tests: saves a picture of the window.
    void Shot(const std::wstring &file) {
        const int w = 1280, h = 720;
        BITMAPINFO info{};
        info.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        void *bits = nullptr;
        const HDC dc = CreateCompatibleDC(nullptr);
        const HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        const HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
        Draw(dc, w, h);
        GdiFlush();
        BITMAPFILEHEADER header{};
        header.bfType = 0x4D42;
        header.bfOffBits = sizeof header + sizeof info.bmiHeader;
        header.bfSize = header.bfOffBits + w * h * 4;
        std::ofstream out(std::filesystem::path(file), std::ios::binary);
        out.write(reinterpret_cast<const char *>(&header), sizeof header)
            .write(reinterpret_cast<const char *>(&info.bmiHeader), sizeof info.bmiHeader)
            .write(static_cast<const char *>(bits), w * h * 4);
        SelectObject(dc, old_bitmap);
        DeleteObject(bitmap);
        DeleteDC(dc);
    }

    void Live() {
        const HINSTANCE self = GetModuleHandleW(nullptr);
        WNDCLASSW window_class{};
        window_class.lpfnWndProc = Proc;
        window_class.hInstance = self;
        window_class.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW));
        window_class.hIcon = LoadIconW(self, MAKEINTRESOURCEW(1));
        window_class.lpszClassName = L"SlugXXWait";
        RegisterClassW(&window_class);
        const int screen_width = GetSystemMetrics(SM_CXSCREEN), screen_height = GetSystemMetrics(SM_CYSCREEN);
        const int width = full_ ? screen_width : std::min(960, screen_width),
                  height = full_ ? screen_height : std::min(540, screen_height);
        const HWND window = CreateWindowExW(0, window_class.lpszClassName, L"Metal Slug XX",
            full_ ? WS_POPUP : WS_CAPTION | WS_SYSMENU, (screen_width - width) / 2, (screen_height - height) / 2, width,
            height, nullptr, nullptr, self, nullptr);
        // The work goes on without a window.
        if (!window) return;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        if (!GetEnvironmentVariableW(L"MSXX_HIDDEN", nullptr, 0))
            ShowWindow(window, SW_SHOW), SetForegroundWindow(window);
        wchar_t shot[1024] = {};
        GetEnvironmentVariableW(L"SLUG_WAIT_SHOT", shot, 1024);
        int shown = -1, next = 0;
        while (!over_) {
            MSG message;
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
                TranslateMessage(&message), DispatchMessageW(&message);
            const int percent = percent_;
            if (percent != shown) InvalidateRect(window, nullptr, FALSE), shown = percent;
            constexpr int shot_at[] = {0, 50, 99, 101};
            for (; *shot && percent >= shot_at[next]; next++)
                Shot(std::wstring(shot) + std::to_wstring(shot_at[next]) + L".bmp");
            Sleep(15);
        }
        DestroyWindow(window);
    }
};
} // namespace xxwait
#endif
