// The few things the game's own files (xx/game) ask Windows for, answered on Linux under the same names, so that those files are
// the same on both. Only for the Linux build: this folder comes first where the compiler looks for headers.
#pragma once
#include <cstdint>
#include <string>

constexpr int MAX_PATH = 4096;
enum { VK_BACK = 0x08, VK_TAB = 0x09, VK_RETURN = 0x0D, VK_SHIFT = 0x10, VK_CONTROL = 0x11, VK_MENU = 0x12, VK_ESCAPE = 0x1B, VK_SPACE = 0x20,
       VK_LEFT = 0x25, VK_UP = 0x26, VK_RIGHT = 0x27, VK_DOWN = 0x28, VK_DELETE = 0x2E, VK_F12 = 0x7B };
int GetAsyncKeyState(int key);  // what the window knows (window_gtk.cpp); nothing while another window has the keys
int GetSystemMetrics(int what);  // the screen's size, as when the window was opened
constexpr int SM_CXSCREEN = 0, SM_CYSCREEN = 1;
int _putenv_s(const char* name, const char* value);
bool SetEnvironmentVariableA(const char* name, const char* value);
unsigned GetCurrentProcessId();

unsigned GetModuleFileNameW(void*, wchar_t* name, unsigned size);  // only of this program itself
int MultiByteToWideChar(unsigned, unsigned, const char* from, int, wchar_t* to, int size);  // only a whole UTF-8 text
unsigned GetFullPathNameW(const wchar_t* name, unsigned size, wchar_t* full, wchar_t**);
void* ShellExecuteW(void*, const wchar_t*, const wchar_t* folder, const wchar_t*, const wchar_t*, int);  // only: opens a folder
constexpr unsigned CP_UTF8 = 65001;
constexpr int SW_SHOWNORMAL = 1;

using HANDLE = void*;
using DWORD = unsigned;
constexpr bool FALSE = false;
constexpr DWORD SYNCHRONIZE = 0x100000;
struct STARTUPINFOW { size_t size; };
struct PROCESS_INFORMATION { HANDLE hProcess, hThread; };
const wchar_t* GetCommandLineW();
bool CreateProcessW(const wchar_t*, wchar_t*, void*, void*, bool, DWORD, void*, const wchar_t*, STARTUPINFOW*, PROCESS_INFORMATION*);  // only: this program once more, with the same words after its name
HANDLE OpenProcess(DWORD, bool, DWORD process);
DWORD WaitForSingleObject(HANDLE process, DWORD ms);
bool CloseHandle(HANDLE);
