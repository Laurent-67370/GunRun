// SPDX-License-Identifier: GPL-3.0-only
// The shaders of all six games: one table (names, ids and files), and the way from the player's choice to the preset
// file (the list itself: slug_shader_list.h). Used by 3, 4 and 5 (port/main.cpp, runtime/features.cpp) and by 1, 2 and
// X (slug_shade.cpp). The functions are port/main.cpp's own (Tommy McLeroy, GPL-3.0-only), moved here.
#pragma once

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../recomp-common/own_shaders.h"
#include "../recomp-common/shader_params.h"
#include "shading.h"
#include "slug_shader_names.h"

namespace neogecomp {

constexpr const char *kLauncherName = "Neogecomp";

struct OwnShaderFolders {
    std::filesystem::path game, shared;
};

inline OwnShaderFolders OwnShaderFoldersOf(const std::string &settingsPath) {
    if (settingsPath.empty()) {
        return {{}, recomp::shaders::SharedFolder({}, kLauncherName)}; // RECOMP_SHADERS, if any
    }
    const std::filesystem::path folder = recomp::shaders::PathOf(settingsPath).parent_path();
    return {recomp::shaders::GameFolder(folder), recomp::shaders::SharedFolder(folder, kLauncherName)};
}

// The port's own shaders: beside the program; NEOGECOMP_SHADERS for another folder
inline std::filesystem::path BuiltInShaders() {
    namespace fs = std::filesystem;
    if (const char *folder = getenv("NEOGECOMP_SHADERS")) {
        return fs::path(folder);
    }
    const char *base = SDL_GetBasePath();
    return (base ? recomp::shaders::PathOf(base) : fs::path(".")) / "shaders";
}

// librashader's reason in fewer words, for the player (the log has all of it): the compiler's first complaint, the file
// that isn't there, or its last sentence
inline std::string ShortReason(std::string why) {
    const auto upTo = [&why](size_t from, const char *end) {
        const size_t to = why.find(end, from);
        return why.substr(from, to == std::string::npos ? to : to - from);
    };
    if (const size_t at = why.find("ERROR: "); at != std::string::npos) {
        why = upTo(at + 7, "\\n");
    } else if (const size_t file = why.find("IOError(\"");
        file != std::string::npos && why.find("NotFound", file) != std::string::npos) {
        const std::string path = upTo(file + 9, "\"");
        return recomp::i18n::TrFormat("{} wasn't found", {path.substr(path.find_last_of("/\\") + 1)});
    } else if (const size_t last = why.rfind("): "); last != std::string::npos) {
        why = why.substr(last + 3);
    }
    while (!why.empty() && (why.back() == '.' || why.back() == ' ')) {
        why.pop_back();
    }
    return why;
}
} // namespace neogecomp
