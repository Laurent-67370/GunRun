// SPDX-License-Identifier: GPL-3.0-only
// What the shared launcher (recomp-common/launcher/src/launcher.h) has to know about the eight games: their files, how
// to check them and how to start them. Online play, updates, messages and cover downloads are not used, so it never
// asks a server for anything.
#include "launcher.h"
#include "../assets/icon/icon_png.h"
#include "../assets/logo/logo_png.h"
#include "../port/bindings.h"
#include "../port/i18n.h"
#include "../runtime/own_shader.h"
#include "../runtime/romset.h"
#include "../runtime/romset_more.h"
#include "../recomp-common/folders.h"
#include "archive.h"
#include "buttons.h"
#include "newbuttons.h"
#include "xxgame.h"
#include <deque>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace fs = std::filesystem;

namespace {
constexpr uint32_t kTurbo = 0xdf5d6fbc, kOriginal2 = 0x2a53c5da;

bool Holds(const fs::path &file, uint32_t crc) {
    std::error_code error;
    recomp::Archive archive;
    if (!fs::is_regular_file(file, error) || !archive.Open(file.u8string())) return false;
    for (const auto &entry : archive.entries)
        if (entry.hasCrc && entry.crc == crc) return true;
    return false;
}

// The folder of the ROM sets. The launcher gives either a set or the folder itself.
fs::path SetsFolder(const fs::path &chosen) {
    std::error_code error;
    return fs::is_directory(chosen, error) ? chosen : chosen.parent_path();
}

// Whether the archive has files with all these checksums.
bool Holds6(const fs::path &file, const std::vector<uint32_t> &all) {
    std::error_code error;
    recomp::Archive archive;
    if (!fs::is_regular_file(file, error) || !archive.Open(file.u8string())) return false;
    for (const uint32_t crc : all) {
        bool found = false;
        for (const auto &entry : archive.entries) found = found || (entry.hasCrc && entry.crc == crc);
        if (!found) return false;
    }
    return true;
}

// neogeo.zip: what 1 to 5 and X need besides their own set
const std::vector<uint32_t> kNeogeo = {0x9036d879, 0xc2ea0cfd, 0x94416d67, 0x5a86cff2};

// GunRun's own roms folder
fs::path RomsFolder() {
    const char *base = SDL_GetBasePath();
    return recomp::InstallFolder(fs::u8path(base ? base : "")) / "roms";
}

// neogeo.zip (or .7z) in the first of the folders that has it. One that is complete comes before one that isn't.
fs::path FindNeogeo(const std::vector<fs::path> &folders) {
    std::error_code error;
    fs::path some;
    for (const fs::path &folder : folders)
        for (const char *name : {"neogeo.zip", "neogeo.7z"}) {
            const fs::path file = folder / name;
            if (!fs::is_regular_file(file, error)) continue;
            if (Holds6(file, kNeogeo)) return file;
            if (some.empty()) some = file;
        }
    return some;
}

std::string AddNeogeo(const std::string &path, const fs::path &roms) {
    const fs::path from = fs::u8path(path);
    if (!Holds6(from, kNeogeo))
        return "That isn't a complete neogeo.zip, so nothing was added. It needs the one MAME and FinalBurn Neo use.";
    std::error_code error;
    recomp::Archive archive;
    char start[2] = {};
    std::ifstream(from, std::ios::binary).read(start, 2);
    const fs::path to = roms / (start[0] == 'P' && start[1] == 'K' ? "neogeo.zip" : "neogeo.7z");
    if (fs::equivalent(from, to, error)) return "";
    fs::create_directories(roms, error);
    const fs::path part = fs::u8path(to.u8string() + ".part");
    // The one that is there is only replaced once the new one is complete.
    if (!fs::copy_file(from, part, fs::copy_options::overwrite_existing, error) || !Holds6(part, kNeogeo)) {
        fs::remove(part, error);
        return "Couldn't copy it to " + roms.u8string() + ".";
    }
    fs::rename(part, to, error);
    if (error) {
        fs::remove(part, error);
        return "Couldn't copy it to " + roms.u8string() + ".";
    }
    return "";
}

// Metal Slug 6 (Atomiswave, not a Neo Geo): one zip. The board's own program is in it, or in awbios.zip beside it.
void Six(launcher::Description &game) {
    game.file_intro =
        "Your own copy of the game: mslug6.zip, the arcade (Atomiswave) set, with awbios.zip next to it if the board's "
        "program isn't inside. Your files stay where they are. The launcher only reads them.";
    game.file_filter = {"ROM set (zip)", "zip"};
    game.check = [](const std::string &path) {
        launcher::FileCheck result;
        std::error_code error;
        // The path is a set, or the folder it is in.
        const fs::path given = fs::u8path(path), file = fs::is_directory(given, error) ? given / "mslug6.zip" : given;
        if (path.empty() || !fs::exists(file, error))
            result.message = "mslug6.zip isn't where it was. It may have been moved or deleted, or its drive isn't "
                             "connected. Choose it again.";
        else if (!Holds6(file, {0xe56417ee, 0xaf67dbce, 0x1be3bbc1, 0x4fe37370, 0x2f4c4c6f, 0x0b9939e9}))
            result.message = "This isn't a complete mslug6.zip, or it's a different version of the game. It needs the "
                             "arcade (Atomiswave) set.";
        else if (!Holds6(file, {0x719b2b0b}) && !Holds6(file.parent_path() / "awbios.zip", {0x719b2b0b}))
            result.message = "bios0.ic23 is missing. It's the Atomiswave's own program. It needs to be inside "
                             "mslug6.zip, or in awbios.zip next to it.";
        else {
            result.result = launcher::FileCheck::Result::Good;
            result.message = "Metal Slug 6";
        }
        return result;
    };
    game.candidates = [](const fs::path &folder) { return std::vector<fs::path>{folder / "mslug6.zip"}; };
}

// Metal Slug XX (Xbox 360): the player's own package, as it is or in a zip or 7z, or a folder with the unpacked game.
// Also the Leona add-on, if the player has it (xxgame.h).
void DoubleX(launcher::Description &game) {
    game.original = "on the console";
    game.file_heading = "GAME FILE";
    game.file_intro = "Your own copy of the game from the Xbox 360, either the console's file or the zip it's in. Your "
                      "files stay where they are, and the launcher only reads them. The first start takes a little "
                      "longer, because the game is unpacked then.";
    game.file_empty = "None chosen. Drop the game's file here, or choose it.";
    game.file_not_set_up = "The game isn't set up yet. Open the launcher once to choose your copy of the game.";
    game.file_filter = {"All files", "*"};
    game.pad_setup_buttons = {
        {"x", "Shoot"}, {"a", "Jump"}, {"b", "Grenade"}, {"y", "D"}, {"start", "Start"}, {"back", "Back"}};
    game.check = [](const std::string &path) {
        launcher::FileCheck result;
        std::error_code error;
        const fs::path file = fs::u8path(path);
        if (path.empty() || !fs::exists(file, error)) {
            result.message = "The game's file isn't where it was. It may have been moved or deleted, or its drive "
                             "isn't connected. Choose it again.";
            return result;
        }
        const xxgame::Chosen chosen = xxgame::Open(file);
        if (chosen.found.kind == xxcopy::Kind::kNothing)
            result.message = chosen.found.text;
        else {
            result.result = launcher::FileCheck::Result::Good;
            result.message = "Metal Slug XX";
        }
        return result;
    };
    game.candidates = [](const fs::path &folder) {
        return std::vector<fs::path>{
            folder / "Metal Slug XX (World) (XBLA).zip", folder / "Metal Slug XX (World) (XBLA).7z",
            folder / "mslugxx.zip", folder / "mslugxx.7z", folder / "Metal Slug XX.zip", folder / "58410972"};
    };
    game.find_beside = nullptr;
    game.arguments = [](const launcher::Launch &launch) {
        std::vector<std::string> arguments = {"--rom", launch.file, "--folder", launch.folder.u8string()};
        if (launch.on("fullscreen")) arguments.push_back("--fullscreen");
        return arguments;
    };
    game.last_mission = xxgame::LastMission;
    // In 4:3 the game draws a border of its own.
    game.own_border = "The game's own";
    game.add_on.title = xxlaunch::kAddOnRow;
    game.add_on.detail = xxlaunch::kAddOnWords;
    game.add_on.added = "Added. You'll find Leona where you pick your soldier.";
    game.add_on.has = [](const fs::path &folder) { return xxlaunch::HasAddOn(xxgame::FoldersOf(folder)); };
    game.add_on.put = [](const std::string &file, const fs::path &folder) -> std::string {
        try {
            xxlaunch::PutAddOn(xxgame::FoldersOf(folder), xxlaunch::FindAddOn<recomp::Archive>(fs::u8path(file)));
        } catch (const std::exception &problem) {
            return problem.what();
        }
        return "";
    };
    game.add_on.remove = [](const fs::path &folder) { xxlaunch::RemoveAddOn(xxgame::FoldersOf(folder)); };
    game.add_on.beside = [](const std::string &game_file) -> std::string {
        try {
            if (const auto add_on = xxlaunch::AddOnBeside<recomp::Archive>(fs::u8path(game_file)))
                return xxgame::Utf8(*add_on);
        } catch (const std::exception &) {
        }
        return "";
    };
    game.controls = {{"Keys", "Esc opens the in-game menu (settings, controls, quit).   F11 is full screen."},
        {"Gamepad",
            "Choose your buttons on the Controllers page, or with Set up buttons in the in-game menu. They count instead "
            "of the game's own Controls page, which is greyed out."}};
}

launcher::Description Describe(const std::string &id, const char *config) {
    static std::deque<std::string> words;
    auto keep = [](std::string text) { return words.emplace_back(std::move(text)).c_str(); };
    const std::string set = neogecomp::GameConfigValueIn(config, "rom_set"),
                      name = neogecomp::GameConfigValueIn(config, "name");
    const bool two = id == "mslug2";
    launcher::Description game;
    game.original = "in the arcade";
    game.icon_png = kIconPng;
    game.icon_png_size = kIconPngSize;
    for (const LogoPicture &one : kLogos) game.logos.push_back({one.width, one.height, one.png, one.size});
    game.launcher_features_only = true;
    game.presets = false;
    game.features_name = "Global settings";
    game.features_intro = "";
    game.board_category = "Game";
    game.layout = launcher::Description::Layout::Tabs;
    game.pad_setup_buttons = {
        {"x", "Shoot"}, {"a", "Jump"}, {"b", "Grenade"}, {"y", "D"}, {"start", "Start"}, {"back", "Select (coin)"}};
    game.file_heading = "ROM SET";
    game.file_intro = keep("Your own copy of the game: " + set + ".zip" + (two ? " or mslug2t.zip (Turbo)" : "") +
        ". It also needs neogeo.zip, see Global settings. Your files stay where they are. The launcher only reads them.");
    game.file_empty = keep("None chosen. Drop " + set + ".zip here, or choose it.");
    game.file_not_set_up = "The game isn't set up yet. Open the launcher once to choose your ROM set.";
    game.file_filter = {"ROM set (zip, 7z)", "zip;7z"};
    game.file_key = "rom";
    game.check = [config, set, name, two](const std::string &path) {
        launcher::FileCheck result;
        std::error_code error;
        if (path.empty() || !fs::exists(fs::u8path(path), error)) {
            result.message = set +
                ".zip isn't where it was. It may have been moved or deleted, or its drive isn't connected. Choose it "
                "again.";
            return result;
        }
        // The game's own set is there: then only neogeo.zip may be missing.
        const auto own_set = [&](const fs::path &file) {
            std::string stem = file.stem().u8string();
            for (char &letter : stem) letter = static_cast<char>(tolower(static_cast<unsigned char>(letter)));
            return fs::is_regular_file(file, error) && (stem == set || (two && stem == "mslug2t"));
        };
        const auto has_own_set = [&] {
            const fs::path given = fs::u8path(path);
            if (!fs::is_directory(given, error)) return own_set(given);
            for (const std::string &one : {set, two ? std::string("mslug2t") : set})
                if (own_set(given / (one + ".zip")) || own_set(given / (one + ".7z"))) return true;
            return false;
        };
        std::string why;
        bool turbo = false, original = true;
        if (two) {
            const fs::path file = fs::u8path(path), beside = SetsFolder(file);
            turbo = Holds(file, kTurbo) || Holds(beside / "mslug2t.zip", kTurbo);
            original = Holds(file, kOriginal2) || Holds(beside / "mslug2.zip", kOriginal2);
        }
        if (!neogecomp::CheckSetFor(config, path, why) && !(turbo && !original)) {
            const fs::path folder = SetsFolder(fs::u8path(path));
            const bool no_neogeo = FindNeogeo({folder, RomsFolder()}).empty();
            const bool only_neogeo = no_neogeo && has_own_set();
            if (only_neogeo) result.missing = "No neogeo.zip";
            result.message = only_neogeo
                ? "neogeo.zip is missing. Metal Slug 1 to 5 and X need it. Put it next to this game's file, or in "
                  "GunRun's roms folder."
                : "This isn't a complete " + set +
                    ".zip, or it's a different version of the game. It needs the arcade set that MAME and FinalBurn "
                    "Neo use.";
            return result;
        }
        result.result = launcher::FileCheck::Result::Good;
        result.carries = FindNeogeo({SetsFolder(fs::u8path(path)), RomsFolder()}).empty();
        result.message = name;
        // Turbo comes first: it is the one that is played when both are there.
        if (turbo) result.versions.push_back({"turbo", original ? "Turbo (recommended)" : "Turbo", ""});
        if (turbo && original) result.versions.push_back({"original", "Original", ""});
        if (turbo) result.message = name + (original ? ": Turbo and original found" : ": Turbo found");
        return result;
    };
    game.check_on_thread = true;
    game.candidates = [set, two](const fs::path &folder) {
        std::vector<fs::path> list;
        if (two) list = {folder / "mslug2t.zip", folder / "mslug2t.7z"};
        list.push_back(folder / (set + ".zip"));
        list.push_back(folder / (set + ".7z"));
        return list;
    };
    game.find_beside = [set, two](const fs::path &install) {
        std::vector<fs::path> list;
        if (two) list.push_back(install / "roms" / "mslug2t.zip");
        list.push_back(install / "roms" / (set + ".zip"));
        return list;
    };
    game.arguments = [two](const launcher::Launch &launch) {
        std::vector<std::string> arguments = {"--rom", launch.file, "--folder", launch.folder.u8string()};
        if (two) {
            const fs::path file = fs::u8path(launch.file);
            const bool turbo = launch.file_version != "original" &&
                (Holds(file, kTurbo) || Holds(SetsFolder(file) / "mslug2t.zip", kTurbo));
            arguments.push_back("--version");
            arguments.push_back(turbo ? "turbo" : "original");
        }
        if (launch.on("fullscreen")) arguments.push_back("--fullscreen");
        return arguments;
    };
    game.saves_folder = true;
    game.display = {{"fullscreen", "Full screen",
        "Borderless, so switching to another window is quick. F11 turns it on or off while you play.", true, nullptr,
        true}};
    game.bindings = port::MakeBoundTable(2, "Shoot|Jump|Grenade|D").table;
    game.own_shaders = {"shader", neogecomp::kYourOwnShader};
    game.controls_heading = "WHILE PLAYING";
    game.controls = {{"Keys", "Esc opens the in-game menu (saves, controls, quit).   F11 is full screen."}};
    if (id == "mslug6" || id == "mslugxx") game.bindings = slug::OwnTable(id == "mslugxx");
    if (id == "mslug6") Six(game);
    if (id == "mslugxx") DoubleX(game);
    return game;
}
} // namespace

const launcher::Description &launcher::describe() {
    static const Description about = Describe("mslug3", neogecomp::BuiltInGameConfigText());
    return about;
}

const launcher::Collection &launcher::describe_collection() {
    static const Collection about = [] {
        port::AddTranslations();
        Collection collection;
        collection.subtitle = "Eight Metal Slug games in widescreen";
        collection.intro = "You need your own copy (ROM set) of each game. Show the launcher the folder you keep them "
                           "in. Your files stay where they are. The launcher only reads them.";
        collection.find_title = "Folder with your ROM sets";
        collection.find_detail = "Looks for mslug, mslug2, mslug2t (Turbo), mslugx, mslug3, mslug4 and mslug5, with "
                                 "neogeo.zip next to them, and for mslug6 and mslugxx.";
        static std::deque<std::string> words;
        for (const char *id : {"mslug", "mslug2", "mslugx", "mslug3", "mslug4", "mslug5", "mslug6", "mslugxx"})
            for (const neogecomp::GameEntry &game : neogecomp::AllGames()) {
                if (std::string(game.id) != id) continue;
                const auto value = [&](const char *key) {
                    return words.emplace_back(neogecomp::GameConfigValueIn(game.config, key)).c_str();
                };
                std::string env = std::string(id) + "_HOME";
                for (char &letter : env) letter = static_cast<char>(toupper(static_cast<unsigned char>(letter)));
                CollectionGame entry{game.id, value("name"), game.id, words.emplace_back(env).c_str(),
                    Describe(id, game.config), nullptr};
                // Only the year.
                entry.released = words.emplace_back(std::string(value("released")).substr(0, 4)).c_str();
                collection.games.push_back(std::move(entry));
            }
        collection.bindings = slug::SharedTable();
        for (const slug::Extra &extra : slug::Extras()) {
            if (extra.six) collection.game_actions.push_back({extra.action, "mslug6", extra.six});
            if (extra.xx) collection.game_actions.push_back({extra.action, "mslugxx", extra.xx});
        }
        neogecomp::romset::more_parents = RomsFolder().u8string();
        collection.shared_file.name = "neogeo.zip";
        collection.shared_file.title = "neogeo.zip is missing";
        collection.shared_file.notice =
            "Metal Slug 1 to 5 and X need it. Put it next to your other ROMs, or in GunRun's roms folder.";
        collection.shared_file.step = "Add neogeo.zip";
        collection.shared_file.choose = "Add neogeo.zip…";
        collection.shared_file.ask = "Metal Slug 1 to 5 and X need this file. Metal Slug 6 and XX don't.";
        collection.shared_file.found_many =
            "Found {} games, but neogeo.zip is missing. Put it in the same folder and try again.";
        collection.shared_file.found_one =
            "Found 1 game, but neogeo.zip is missing. Put it in the same folder and try again.";
        collection.shared_file.find = FindNeogeo;
        collection.shared_file.add = AddNeogeo;
        collection.bindings_note = "In Metal Slug 6, a practice tool moves to another gamepad button if a move already "
                                   "uses its button.";
        collection.settle = [](const std::string &id, recomp::Ini &settings) { return slug::NewButtons(id, settings); };
        collection.file_name = "ROM set";
        // The Library looks like a character select screen.
        collection.default_pictures = "scene";
        return collection;
    }();
    return about;
}
