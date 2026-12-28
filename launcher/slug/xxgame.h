// SPDX-License-Identifier: GPL-3.0-only
// The player's copy of Metal Slug XX, for the launcher (description.cpp) and go.cpp: finds out what a chosen file is,
// also inside a zip or 7z. The files are only read (xx/xxcopy.h).
#pragma once
#include "archive.h"
#include "xx/xxaddon.h"
#include <algorithm>
#include <cctype>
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
    bool unpacked = false;                   // the archive has the game's unpacked files, in this folder of it:
    std::string folder;
};

inline std::string Slashes(std::string name) {
    std::replace(name.begin(), name.end(), '\\', '/');
    return name;
}

// An archive with the game's unpacked files. False if it has none. Throws if it's another version.
inline bool FindUnpacked(const recomp::Archive &archive, std::string &folder) {
    const auto has = [&](const std::string &name) {
        return std::any_of(archive.entries.begin(), archive.entries.end(),
            [&](const recomp::Archive::Entry &entry) { return Slashes(entry.name) == name; });
    };
    const std::string program = "default.xex";
    for (const auto &entry : archive.entries) {
        const std::string name = Slashes(entry.name);
        if (name.size() < program.size() || name.compare(name.size() - program.size(), program.size(), program)) continue;
        folder = name.substr(0, name.size() - program.size());
        if ((!folder.empty() && folder.back() != '/') || entry.size > (64u << 20) || !has(folder + "media/__gmdat.xzp") ||
            !has(folder + "media/xui.xzp"))
            continue;
        std::vector<uint8_t> data;
        xxcopy::Need(archive.Read(entry, data), "The file is damaged.");
        data.resize(std::min<size_t>(data.size(), xxcopy::kXexStart));
        const std::string other = xxcopy::OtherVersion(data);
        xxcopy::Need(other.empty(), other.c_str());
        return true;
    }
    return false;
}

// Unpacks those files. default.xex comes last, as in Package::Unpack: a folder that has it is complete.
inline void Unpack(const fs::path &file, const std::string &folder, const fs::path &out, const xxcopy::Progress &progress) {
    recomp::Archive archive;
    xxcopy::Need(archive.Open(Utf8(file)), "Couldn't open the file.");
    uint64_t total = 1, done = 0;
    std::vector<std::pair<std::string, const recomp::Archive::Entry *>> files;
    for (const auto &entry : archive.entries) {
        const std::string name = Slashes(entry.name);
        if (name.compare(0, folder.size(), folder) || name.size() == folder.size() || name.back() == '/') continue;
        files.push_back({name.substr(folder.size()), &entry});
        total += entry.size;
    }
    xxcopy::Need(total < uint64_t(1) << 32, "The file is damaged.");
    std::stable_partition(files.begin(), files.end(), [](const auto &one) { return one.first != "default.xex"; });
    for (const auto &[name, entry] : files) {
        // Only plain names, so that nothing is written outside the folder
        fs::path target = out;
        for (size_t at = 0; at <= name.size();) {
            const size_t end = std::min(name.find('/', at), name.size());
            const std::string part = name.substr(at, end - at);
            xxcopy::Need(!part.empty() && part.back() != '.' && part.back() != ' ' &&
                    std::all_of(part.begin(), part.end(),
                        [](unsigned char c) { return c >= 32 && c < 127 && !std::strchr(":*?\"<>|", c); }),
                "The file has a name in it that is not allowed.");
            target /= part;
            at = end + 1;
        }
        std::vector<uint8_t> data;
        xxcopy::Need(archive.Read(*entry, data), "The file is damaged.");
        fs::create_directories(target.parent_path());
        xxcopy::WriteAll(target, data);
        done += entry->size;
        xxcopy::Need(!progress || progress(int(done * 100 / total)), "Cancelled.");
    }
}

// Where the game may be in a folder: under its usual names, as the console names it (40 letters and digits), as
// another file named after it, or the folder itself with the unpacked files.
inline std::vector<fs::path> Candidates(const fs::path &folder) {
    std::vector<fs::path> list = {folder / "Metal Slug XX (World) (XBLA).zip", folder / "Metal Slug XX (World) (XBLA).7z",
        folder / "mslugxx.zip", folder / "mslugxx.7z", folder / "Metal Slug XX.zip", folder / "58410972"};
    if (xxcopy::IsGameFolder(folder)) list.push_back(folder);
    const size_t usual = list.size();
    std::error_code error;
    for (const auto &entry : fs::directory_iterator(folder, fs::directory_options::skip_permission_denied, error)) {
        std::string name = Utf8(entry.path().filename());
        for (char &letter : name) letter = char(std::tolower(static_cast<unsigned char>(letter)));
        const bool console = name.size() >= 40 && name.size() <= 42 &&
            name.find_first_not_of("0123456789abcdef") == std::string::npos;
        const size_t slug = name.find("slug");
        const bool named = slug != std::string::npos && name.find("xx", slug) != std::string::npos;
        std::error_code ignored;
        if (!(console || named) || !entry.is_regular_file(ignored) || entry.file_size(ignored) < (16u << 20) ||
            std::find(list.begin(), list.end(), entry.path()) != list.end())
            continue;
        list.push_back(entry.path());
        if (list.size() == usual + 8) break;
    }
    return list;
}

// Accepts a folder with the game, a package, or an archive with the package in it.
inline Chosen Open(const fs::path &file) {
    Chosen chosen;
    std::error_code error;
    recomp::Archive archive;
    if (fs::is_directory(file, error) || !archive.Open(Utf8(file))) {
        chosen.found = xxcopy::Look(file);
        if (std::string type = Utf8(file.extension()); type == ".rar" || type == ".RAR") {
            if (chosen.found.kind == xxcopy::Kind::kNothing)
                chosen.found.text = "GunRun can't open rar files. Unpack it first, then choose what was in it.";
            return chosen;
        }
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
    try {
        if (FindUnpacked(archive, chosen.folder)) {
            chosen.unpacked = true;
            chosen.found = {xxcopy::Kind::kPackage, file, "Metal Slug XX"};
            return chosen;
        }
    } catch (const std::exception &problem) {
        chosen.found.text = problem.what();
        return chosen;
    }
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
