// SPDX-License-Identifier: GPL-3.0-only
// The Leona add-on for Metal Slug XX, from the player's own Xbox 360 package (LIVE, PIRS or CON), as it is or in an
// archive. Only one file is copied out of it: 0.id, with the five letters the game looks for. It goes to the place
// where the game looks for add-ons. Without it Leona is locked, as on the console. The archive reader is a template
// argument (recomp::Archive), so this header does not depend on it.
#pragma once
#include <optional>

#include "xxlaunch.h"

namespace xxlaunch {
constexpr const char *kAddOnRow = "Leona add-on (optional)";
constexpr const char *kAddOnWords =
    "Lets you play as Leona. Choose your own copy of the add-on, either the Xbox 360 file or the zip it's in.";
constexpr uint64_t kAddOnMost = 8 << 20; // bytes. The real one has 57,344.

// A checked add-on, ready to be installed
struct AddOn {
    std::string id;
    xxcopy::Bytes key;
};

inline fs::path AddOnFolder(const Folders &folders) {
    return folders.player / "0000000000000000" / "58410972" / "00000002";
}

// Throws xxcopy::Error with a text for the player.
inline AddOn CheckAddOn(xxcopy::Bytes data) {
    xxcopy::Package package(std::move(data));
    xxcopy::Need(package.title() == xxcopy::kTitle, "This is an Xbox 360 package for a different game.");
    xxcopy::Need(package.type() == 2, "This is Metal Slug XX itself or something else for it, not the Leona add-on.");
    for (size_t i = 0; i < package.files.size(); ++i) {
        if (package.files[i].folder || package.PathOf(i) != "0.id") continue;
        AddOn add_on{package.id(), package.Contents(i, 64)};
        xxcopy::Need(add_on.key.size() >= 5 && !std::memcmp(add_on.key.data(), "leona", 5),
            "This is a different Metal Slug XX add-on, not Leona.");
        return add_on;
    }
    throw xxcopy::Error("This is a different Metal Slug XX add-on, not Leona.");
}

// Reads the add-on from a file the player chose.
template <class Archive> AddOn FindAddOn(const fs::path &file) {
    std::error_code error;
    xxcopy::Need(fs::is_regular_file(file, error), "Couldn't open the file.");
    const auto name = file.u8string();
    Archive archive;
    if (archive.Open(std::string(name.begin(), name.end()))) {
        std::string why = "The Leona add-on isn't in this file.";
        int tried = 0;
        for (const auto &entry : archive.entries) {
            if (entry.size < 0x2000 || entry.size > kAddOnMost || ++tried > 50) continue;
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
                return CheckAddOn(std::move(data));
            } catch (const std::exception &problem) {
                why = problem.what();
            }
        }
        throw xxcopy::Error(why);
    }
    xxcopy::Need(fs::file_size(file, error) <= kAddOnMost && !error, "This is not the Leona add-on.");
    return CheckAddOn(xxcopy::ReadAll(file));
}

inline bool HasAddOn(const Folders &folders) {
    std::error_code error;
    for (const auto &folder : fs::directory_iterator(AddOnFolder(folders), error)) {
        std::error_code ignored;
        if (fs::is_regular_file(folder.path() / "0.id", ignored)) return true;
    }
    return false;
}

inline void PutAddOn(const Folders &folders, const AddOn &add_on) {
    xxcopy::Need(add_on.id.size() == 40, "The package is damaged.");
    // The name the console gives the file.
    const fs::path target = AddOnFolder(folders) / (add_on.id + "58");
    fs::create_directories(target);
    xxcopy::WriteAll(target / "0.id", add_on.key);
}

// Removes only what PutAddOn made.
inline void RemoveAddOn(const Folders &folders) {
    std::error_code error;
    std::vector<fs::path> all;
    for (const auto &folder : fs::directory_iterator(AddOnFolder(folders), error)) all.push_back(folder.path());
    for (const auto &folder : all) {
        std::error_code ignored;
        fs::remove(folder / "0.id", ignored);
        // This only works if the folder is empty now, so nothing else gets lost.
        fs::remove(folder, ignored);
    }
}

// Looks for an add-on beside the game's file. The launcher offers it, but never adds it by itself.
template <class Archive> std::optional<fs::path> AddOnBeside(const fs::path &game) {
    std::error_code error;
    std::vector<fs::path> all;
    for (const auto &entry : fs::directory_iterator(game.parent_path(), error)) {
        std::error_code ignored;
        if (!entry.is_regular_file(ignored) || entry.path() == game || entry.file_size(ignored) < 0x800 ||
            entry.file_size(ignored) > kAddOnMost)
            continue;
        auto extension = entry.path().extension().string();
        for (char &letter : extension) letter = char(std::tolower(static_cast<unsigned char>(letter)));
        if (extension.empty() || extension == ".zip" || extension == ".7z" || extension == ".rar")
            all.push_back(entry.path());
        if (all.size() == 100) break;
    }
    std::sort(all.begin(), all.end());
    for (const auto &file : all) {
        try {
            FindAddOn<Archive>(file);
            return file;
        } catch (const std::exception &) {
        }
    }
    return std::nullopt;
}
} // namespace xxlaunch
