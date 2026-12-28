// SPDX-License-Identifier: GPL-3.0-only
// The few Windows functions that go.cpp, go6.h and goxx.h use, for Linux and under the same names. So those files are
// the same on both. Texts are converted to UTF-8 and back. A started program ends when this one ends, like with the job
// object on Windows (PR_SET_PDEATHSIG).
#pragma once
#ifndef __linux__
#error "Linux only"
#endif
#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <fcntl.h>
#include <filesystem>
#include <string>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

using DWORD = uint32_t;
using HANDLE = void *;
constexpr int TRUE = 1, FALSE = 0;
constexpr DWORD INFINITE = ~0u, MB_ICONERROR = 0x10, CREATE_NO_WINDOW = 0x08000000, CREATE_SUSPENDED = 4,
                STARTF_USESTDHANDLES = 0x100;
constexpr DWORD STD_INPUT_HANDLE = 0, STD_OUTPUT_HANDLE = 1, STD_ERROR_HANDLE = 2,
                JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE = 0x2000;

enum { JobObjectExtendedLimitInformation = 9 };

struct STARTUPINFOW {
    DWORD cb, dwFlags;
    HANDLE hStdInput, hStdOutput, hStdError;
};

struct PROCESS_INFORMATION {
    HANDLE hProcess = nullptr, hThread = nullptr;
    DWORD dwProcessId = 0;
};

struct JOBOBJECT_EXTENDED_LIMIT_INFORMATION {
    struct {
        DWORD LimitFlags;
    } BasicLimitInformation;
};

namespace golinux {
inline std::string Text(const wchar_t *text) {
    return std::filesystem::path(text).string();
    // libstdc++ always uses UTF-8 here, whatever the system's language is.
}

inline std::wstring Wide(const std::string &text) { return std::filesystem::path(text).wstring(); }

struct Child {
    pid_t id;
    int code = -1;
};

inline std::string Self() {
    std::error_code error;
    return std::filesystem::read_symlink("/proc/self/exe", error).string();
}

// Splits a command line into its arguments again (go.cpp's Quote made it), by the rules of CommandLineToArgvW.
inline std::vector<std::string> Apart(const std::wstring &line) {
    std::vector<std::string> list;
    std::wstring argument;
    bool quoted = false, any = false;
    for (size_t i = 0; i <= line.size(); i++) {
        const wchar_t c = i < line.size() ? line[i] : L' ';
        if (i == line.size() || ((c == L' ' || c == L'\t') && !quoted)) {
            if (any) list.push_back(Text(argument.c_str()));
            argument.clear();
            any = false;
            continue;
        }
        any = true;
        if (c == L'\\') {
            size_t slashes = 0;
            while (i < line.size() && line[i] == L'\\') slashes++, i++;
            const bool before_quote = i < line.size() && line[i] == L'"';
            argument.append(before_quote ? slashes / 2 : slashes, L'\\');
            if (before_quote && slashes % 2)
                argument += L'"';
            else
                i--;
        } else if (c == L'"')
            quoted = !quoted;
        else
            argument += c;
    }
    return list;
}
} // namespace golinux

inline DWORD GetModuleFileNameW(void *, wchar_t *to, DWORD room) {
    const std::wstring self = golinux::Wide(golinux::Self());
    const size_t length = std::min<size_t>(self.size(), room - 1);
    std::copy_n(self.data(), length, to);
    to[length] = 0;
    return static_cast<DWORD>(length);
}

inline int SetEnvironmentVariableA(const char *name, const char *value) {
    return (value ? setenv(name, value, 1) : unsetenv(name)) == 0;
}

inline int SetEnvironmentVariableW(const wchar_t *name, const wchar_t *value) {
    return SetEnvironmentVariableA(golinux::Text(name).c_str(), value ? golinux::Text(value).c_str() : nullptr);
}

inline int SetEnvironmentVariableW(const wchar_t *name, const char *value) {
    return SetEnvironmentVariableA(golinux::Text(name).c_str(), value);
    // For the c_str() of a path, which is char on Linux.
}

// Only used to ask whether the variable is set.
inline DWORD GetEnvironmentVariableA(const char *name, char *, DWORD) {
    const char *value = getenv(name);
    return value && *value ? static_cast<DWORD>(strlen(value)) : 0;
}

inline const wchar_t *GetCommandLineW() { return nullptr; }

inline wchar_t **CommandLineToArgvW(const wchar_t *, int *count) {
    static std::vector<std::wstring> list;
    static std::vector<wchar_t *> at;
    if (FILE *file = fopen("/proc/self/cmdline", "rb")) {
        std::string argument;
        for (int c; (c = fgetc(file)) != EOF;) {
            if (c)
                argument += static_cast<char>(c);
            else {
                list.push_back(golinux::Wide(argument));
                argument.clear();
            }
        }
        fclose(file);
    }
    for (std::wstring &argument : list) at.push_back(argument.data());
    at.push_back(nullptr);
    *count = static_cast<int>(list.size());
    return at.data();
}

// Uses SDL's message box, if its library is beside this program (it is in the package). go.cpp also writes the text to
// stderr.
inline int MessageBoxW(void *, const wchar_t *words, const wchar_t *title, DWORD) {
    const std::string beside = (std::filesystem::path(golinux::Self()).parent_path() / "libSDL3.so.0").string();
    void *sdl = dlopen(beside.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!sdl) sdl = dlopen("libSDL3.so.0", RTLD_NOW | RTLD_LOCAL);
    const auto show = sdl ? reinterpret_cast<bool (*)(uint32_t, const char *, const char *, void *)>(
                                dlsym(sdl, "SDL_ShowSimpleMessageBox"))
                          : nullptr;
    if (show) show(MB_ICONERROR, golinux::Text(title).c_str(), golinux::Text(words).c_str(), nullptr);
    return 1;
}

inline HANDLE GetStdHandle(DWORD which) { return reinterpret_cast<HANDLE>(static_cast<intptr_t>(which)); }

inline HANDLE CreateJobObjectW(void *, void *) { return nullptr; }

inline int SetInformationJobObject(HANDLE, int, const void *, size_t) { return 1; }

inline int AssignProcessToJobObject(HANDLE, HANDLE) { return 1; }

inline int AllowSetForegroundWindow(DWORD) { return 1; }

inline DWORD ResumeThread(HANDLE) { return 0; }

inline int CloseHandle(HANDLE) { return 1; }

template <class Folder>
int CreateProcessW(const char *program, const wchar_t *line, void *, void *, int, DWORD, void *, const Folder *folder,
    const STARTUPINFOW *, PROCESS_INFORMATION *process) {
    const std::vector<std::string> list = golinux::Apart(line);
    const std::string in = std::filesystem::path(folder).string();
    std::vector<char *> args;
    for (const std::string &argument : list) args.push_back(const_cast<char *>(argument.c_str()));
    args.push_back(nullptr);
    // The child writes the error into this pipe if the program can't be started.
    int error_pipe[2];
    if (pipe2(error_pipe, O_CLOEXEC) != 0) return 0;
    fflush(nullptr);
    const pid_t parent = getpid(), child = fork();
    if (child == 0) {
        prctl(PR_SET_PDEATHSIG, SIGTERM);
        if (getppid() == parent && chdir(in.c_str()) == 0) execv(program, args.data());
        const int error = errno;
        [[maybe_unused]] const ssize_t length = write(error_pipe[1], &error, sizeof error);
        _exit(127);
    }
    close(error_pipe[1]);
    int error = 0;
    ssize_t length = 0;
    while (child > 0 && (length = read(error_pipe[0], &error, sizeof error)) < 0 && errno == EINTR) {
    }
    close(error_pipe[0]);
    if (child < 0) return 0;
    if (length > 0) {
        fprintf(stderr, "%s: %s\n", program, strerror(error));
        waitpid(child, nullptr, 0);
        return 0;
    }
    process->hProcess = new golinux::Child{child};
    process->dwProcessId = static_cast<DWORD>(child);
    return 1;
}

inline DWORD WaitForSingleObject(HANDLE process, DWORD) {
    auto *child = static_cast<golinux::Child *>(process);
    int status = 0;
    while (waitpid(child->id, &status, 0) < 0 && errno == EINTR) {
    }
    child->code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + (WIFSIGNALED(status) ? WTERMSIG(status) : 0);
    return 0;
}

inline int GetExitCodeProcess(HANDLE process, DWORD *code) {
    *code = static_cast<DWORD>(static_cast<golinux::Child *>(process)->code);
    return 1;
}
