// SPDX-License-Identifier: GPL-3.0-only
// The player's copy of Metal Slug XX, for the launcher (description.cpp) and go.cpp: finds out what a chosen file is,
// also inside a zip or 7z. The files are only read (xx/xxcopy.h).
#pragma once
#include "archive.h"
#include "xx/xxaddon.h"
#include <memory>

namespace xxgame {
namespace fs = std::filesystem;

inline std::string Utf8(const fs::path &path) {
    const auto text = path.u8string();
    return std::string(text.begin(), text.end());
}

struct Chosen {
    xxcopy::Found found;                     // if the kind is kNothing, found.text says why
    std::unique_ptr<xxcopy::Package> inside; // the package, when it was in an archive
};

// Accepts a folder with the game, a package, or an archive with the package in it.
inline Chosen Open(const fs::path &file) {
    Chosen chosen;
    std::error_code error;
    recomp::Archive archive;
    if (fs::is_directory(file, error) || !archive.Open(Utf8(file))) {
        chosen.found = xxcopy::Look(file);
        if (chosen.found.kind == xxcopy::Kind::kNothing && !fs::is_directory(file, error)) {
            try {
                xxlaunch::FindAddOn<recomp::Archive>(file);
                chosen.found.text = "This is the Leona add-on, not the game. Choose the game here. The add-on has its "
                                    "own row in Game settings, under Game file.";
            } catch (const std::exception &) {
            }
        }
        return chosen;
    }
    std::string why = "Metal Slug XX isn't in this file. Choose the game's Xbox 360 file, or the zip it's in.";
    int tried = 0;
    for (const auto &entry : archive.entries) {
        // The game's package is about 100 MB.
        if (entry.size < (16u << 20) || entry.size > (1024u << 20) || ++tried > 5) continue;
        std::vector<uint8_t> data;
        if (!archive.Read(entry, data)) {
            why = "The file is damaged.";
            continue;
        }
        if (data.size() < 4 ||
            (std::memcmp(data.data(), "LIVE", 4) && std::memcmp(data.data(), "PIRS", 4) &&
                std::memcmp(data.data(), "CON ", 4)))
            continue;
        try {
            auto package = std::make_unique<xxcopy::Package>(std::move(data));
            xxcopy::Need(package->title() == xxcopy::kTitle, "This is an Xbox 360 package for a different game.");
            bool has_game = false;
            for (size_t i = 0; i < package->files.size(); ++i) has_game |= package->PathOf(i) == "default.xex";
            xxcopy::Need(has_game, "The game isn't in this package.");
            const std::string other = package->OtherGame();
            xxcopy::Need(other.empty(), other.c_str());
            chosen.inside = std::move(package);
            chosen.found = {xxcopy::Kind::kPackage, file, "Metal Slug XX"};
            return chosen;
        } catch (const std::exception &problem) {
            why = problem.what();
        }
    }
    try {
        xxlaunch::FindAddOn<recomp::Archive>(file);
        why = "This is the Leona add-on, not the game. Choose the game here. The add-on has its own row in Game "
              "settings, under Game file.";
    } catch (const std::exception &) {
    }
    chosen.found.text = why;
    return chosen;
}

// folder: the player's folder for this game. engine: the folder of the games' programs.
inline xxlaunch::Folders FoldersOf(const fs::path &folder, const fs::path &engine = {}) {
    xxlaunch::Folders folders;
    folders.program = engine;
    folders.tables = engine / "xx";
    folders.game = folder / "game";
    // Also options.txt, score_attack.txt and the scenery in wide/.
    folders.player = folder / "saves";
    return folders;
}

// The mission the player reached, from the game's own save. 0 means no save, or nothing finished yet. The byte at 48 is
// the number of finished missions. The first word is a checksum over all the others.
inline int LastMission(const fs::path &folder) {
    std::ifstream file(folder / "saves" / xxcopy::kOptionsFile, std::ios::binary);
    std::vector<unsigned char> data(1617);
    file.read(reinterpret_cast<char *>(data.data()), static_cast<std::streamsize>(data.size()));
    if (file.gcount() != 1616) return 0;
    const auto word = [&](size_t at) {
        return uint32_t(data[at]) << 24 | uint32_t(data[at + 1]) << 16 | uint32_t(data[at + 2]) << 8 | data[at + 3];
    };
    uint32_t sum = 0;
    for (size_t at = 4; at < 1616; at += 4) sum += word(at);
    if (word(0) != ~sum || data[48] < 1 || data[48] > 7) return 0;
    return std::min(data[48] + 1, 7);
}
} // namespace xxgame
