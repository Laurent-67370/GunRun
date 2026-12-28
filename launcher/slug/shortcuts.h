// SPDX-License-Identifier: GPL-3.0-only
// Puts a game on the Windows desktop and into Steam's list of games. Windows only (for Linux: steam.h). For tests,
// SLUG_TEST_DESKTOP and SLUG_TEST_STEAM name folders to use in place of the real ones, and SLUG_TEST_STEAM_RUNNING=1
// says that Steam is open.
#pragma once
#ifdef _WIN32
#include <cstdint>
#include <filesystem>
#include <string>

namespace slug {

struct Game {
    std::string id;                 // as after --play
    std::string name;               // UTF-8
    std::filesystem::path launcher; // GunRun.exe
    std::filesystem::path icon;     // an .ico, or empty: the launcher's own
    std::filesystem::path picture;  // a tall picture for Steam's library, or empty
};

std::filesystem::path this_program();

// `message` is what the player is told, either way.
bool add_desktop_shortcut(const Game &game, std::string &message);
bool add_steam_shortcut(const Game &game, std::string &message);
// Explorer, at the file's folder with the file picked. `message` is set only where it could not be shown.
bool show_in_folder(const std::filesystem::path &file, std::string &message);

// Steam's binary shortcuts.vdf with the game added, or its entry brought up to date; every other byte kept.
// False (and `out` untouched) where `in` is not a file this can read. An empty `in` is a list not made yet.
bool put_in_shortcuts(const std::string &in, const Game &game, std::string &out, uint32_t &appid);

} // namespace slug
#endif
