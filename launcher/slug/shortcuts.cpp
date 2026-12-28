// SPDX-License-Identifier: GPL-3.0-only
#include "shortcuts.h"
#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <objbase.h>
#include <shlobj.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

namespace fs = std::filesystem;

namespace slug {
namespace {

std::string lower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

fs::path from_env(const char *name) {
    wchar_t wide[64];
    size_t n = 0;
    for (; name[n] && n < 63; n++) wide[n] = static_cast<wchar_t>(name[n]);
    wide[n] = 0;
    const wchar_t *value = _wgetenv(wide);
    return value && *value ? fs::path(value) : fs::path();
}

std::string read_all(const fs::path &path, bool &ok) {
    std::ifstream in(path, std::ios::binary);
    ok = static_cast<bool>(in);
    std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    ok = ok && !in.bad();
    return data;
}

std::wstring wide(const std::string &s) { return fs::u8path(s).wstring(); }

// ---- the desktop -------------------------------------------------------------------------

fs::path desktop_folder() {
    if (fs::path test = from_env("SLUG_TEST_DESKTOP"); !test.empty()) return test;
    PWSTR found = nullptr;
    fs::path desktop;
    // Ask Windows, because OneDrive or the player may have moved it.
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &found))) desktop = found;
    CoTaskMemFree(found);
    return desktop;
}

struct Link {
    std::wstring target, arguments;
};

bool read_link(const fs::path &path, Link &link) {
    IShellLinkW *shell = nullptr;
    IPersistFile *file = nullptr;
    bool ok = false;
    if (SUCCEEDED(CoCreateInstance(
            CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, reinterpret_cast<void **>(&shell))) &&
        SUCCEEDED(shell->QueryInterface(IID_IPersistFile, reinterpret_cast<void **>(&file))) &&
        SUCCEEDED(file->Load(path.c_str(), STGM_READ))) {
        wchar_t text[2048] = {};
        if (SUCCEEDED(shell->GetPath(text, 2048, nullptr, SLGP_RAWPATH))) link.target = text;
        text[0] = 0;
        if (SUCCEEDED(shell->GetArguments(text, 2048))) link.arguments = text;
        ok = true;
    }
    if (file) file->Release();
    if (shell) shell->Release();
    return ok;
}

bool write_link(const fs::path &path, const Game &game, const std::wstring &arguments) {
    IShellLinkW *shell = nullptr;
    IPersistFile *file = nullptr;
    bool ok = false;
    if (SUCCEEDED(CoCreateInstance(
            CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, reinterpret_cast<void **>(&shell)))) {
        const fs::path icon = game.icon.empty() ? game.launcher : game.icon;
        ok = SUCCEEDED(shell->SetPath(game.launcher.c_str())) && SUCCEEDED(shell->SetArguments(arguments.c_str())) &&
            SUCCEEDED(shell->SetWorkingDirectory(game.launcher.parent_path().c_str())) &&
            SUCCEEDED(shell->SetIconLocation(icon.c_str(), 0)) &&
            SUCCEEDED(shell->SetDescription(wide("Play " + game.name).c_str())) &&
            SUCCEEDED(shell->QueryInterface(IID_IPersistFile, reinterpret_cast<void **>(&file))) &&
            SUCCEEDED(file->Save(path.c_str(), TRUE));
    }
    if (file) file->Release();
    if (shell) shell->Release();
    return ok;
}

// ---- Steam's binary lists ----------------------------------------------------------------

struct Field {
    std::string key;
    uint8_t type = 0;
    size_t start = 0, value = 0, end = 0; // the type byte; the value; one past it
};

// Reads the field at `at`, and everything inside it if it is a map. Returns false if the bytes are not a field.
bool field(const std::string &data, size_t &at, Field &out, int depth) {
    out.start = at;
    if (at >= data.size() || depth > 16) return false;
    out.type = static_cast<uint8_t>(data[at++]);
    const size_t name_end = data.find('\0', at);
    if (name_end == std::string::npos) return false;
    out.key = data.substr(at, name_end - at);
    at = out.value = name_end + 1;
    switch (out.type) {
    case 0x00: {
        while (at < data.size() && data[at] != '\x08') {
            Field inner;
            if (!field(data, at, inner, depth + 1)) return false;
        }
        if (at >= data.size()) return false;
        at++;
        break;
    }
    case 0x01: {
        const size_t end = data.find('\0', at);
        if (end == std::string::npos) return false;
        at = end + 1;
        break;
    }
    case 0x02:
    case 0x03:
    case 0x04:
    case 0x06:
        at += 4;
        break;
    case 0x07:
    case 0x0A:
        at += 8;
        break;
    default:
        return false;
    }
    out.end = at;
    return at <= data.size();
}

std::vector<Field> children(const std::string &data, const Field &map) {
    std::vector<Field> list;
    size_t at = map.value;
    while (at < map.end - 1) {
        Field one;
        if (!field(data, at, one, 1)) break;
        list.push_back(one);
    }
    return list;
}

std::string text_field(const std::string &key, const std::string &value) {
    return std::string(1, '\x01') + key + '\0' + value + '\0';
}

std::string number_field(const std::string &key, uint32_t value) {
    std::string out = std::string(1, '\x02') + key + '\0';
    for (int i = 0; i < 4; i++) out += static_cast<char>((value >> (8 * i)) & 0xff);
    return out;
}

uint32_t crc32(const std::string &data) {
    uint32_t crc = 0xffffffffu;
    for (unsigned char byte : data) {
        crc ^= byte;
        for (int i = 0; i < 8; i++) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

bool is_launcher(std::string exe) {
    exe.erase(std::remove(exe.begin(), exe.end(), '"'), exe.end());
    const size_t slash = exe.find_last_of("/\\");
    const std::string name = lower(slash == std::string::npos ? exe : exe.substr(slash + 1));
    return name == "gunrun.exe" || name == "slug-launcher.exe";  // (its name in earlier versions)
}

// ---- where Steam is ----------------------------------------------------------------------

std::wstring registry_text(HKEY root, const wchar_t *key, const wchar_t *name) {
    wchar_t text[1024] = {};
    DWORD size = sizeof(text) - sizeof(wchar_t);
    if (RegGetValueW(root, key, name, RRF_RT_REG_SZ, nullptr, text, &size) != ERROR_SUCCESS) return {};
    return text;
}

fs::path steam_folder() {
    std::error_code error;
    if (fs::path test = from_env("SLUG_TEST_STEAM"); !test.empty())
        return fs::is_directory(test, error) ? test : fs::path();
    fs::path folder = registry_text(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath");
    if (folder.empty() || !fs::is_directory(folder, error)) {
        folder = registry_text(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath");
    }
    if (folder.empty()) folder = registry_text(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath");
    return !folder.empty() && fs::is_directory(folder, error) ? folder.make_preferred() : fs::path();
}

bool steam_running() {
    if (!from_env("SLUG_TEST_STEAM").empty()) return from_env("SLUG_TEST_STEAM_RUNNING") == fs::path("1");
    const HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (list == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W one = {};
    one.dwSize = sizeof(one);
    bool found = false;
    for (BOOL more = Process32FirstW(list, &one); more && !found; more = Process32NextW(list, &one)) {
        found = _wcsicmp(one.szExeFile, L"steam.exe") == 0;
    }
    CloseHandle(list);
    return found;
}

// Splits a text .vdf file into its quoted strings and braces.
std::vector<std::string> words(const std::string &text) {
    std::vector<std::string> out;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '{' || text[i] == '}') {
            out.emplace_back(1, text[i]);
        } else if (text[i] == '"') {
            std::string word;
            for (i++; i < text.size() && text[i] != '"'; i++) {
                if (text[i] == '\\' && i + 1 < text.size()) i++;
                word += text[i];
            }
            out.push_back(word);
        }
    }
    return out;
}

// The userdata folder of the player who signed in last. Empty if that isn't known.
fs::path steam_user(const fs::path &steam) {
    std::error_code error;
    const fs::path users = steam / "userdata";
    bool ok = false;
    const std::vector<std::string> login = words(read_all(steam / "config" / "loginusers.vdf", ok));
    std::string id, recent;
    for (size_t i = 0; i + 1 < login.size(); i++) {
        if (login[i + 1] == "{" && login[i].size() == 17 &&
            login[i].find_first_not_of("0123456789") == std::string::npos) {
            id = login[i];
        } else if (lower(login[i]) == "mostrecent" && login[i + 1] == "1") {
            recent = id;
        }
    }
    if (!recent.empty()) {
        const unsigned long long full = std::strtoull(recent.c_str(), nullptr, 10);
        if (full > 76561197960265728ull) {
            const fs::path user = users / std::to_string(full - 76561197960265728ull);
            if (fs::is_directory(user, error)) return user;
        }
    }
    if (from_env("SLUG_TEST_STEAM").empty()) {
        DWORD active = 0, size = sizeof(active);
        if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\ActiveProcess", L"ActiveUser", RRF_RT_REG_DWORD,
                nullptr, &active, &size) == ERROR_SUCCESS &&
            active && fs::is_directory(users / std::to_string(active), error)) {
            return users / std::to_string(active);
        }
    }
    // Only this player's folder.
    fs::path only;
    int count = 0;
    for (const fs::directory_entry &entry : fs::directory_iterator(users, error)) {
        const std::string name = entry.path().filename().string();
        if (entry.is_directory(error) && name != "0" && name.find_first_not_of("0123456789") == std::string::npos) {
            only = entry.path();
            count++;
        }
    }
    return count == 1 ? only : fs::path();
}

} // namespace

fs::path this_program() {
    std::wstring path(32768, L'\0');
    path.resize(GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size())));
    return path;
}

bool add_desktop_shortcut(const Game &game, std::string &message) {
    message = "The shortcut couldn't be made.";
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const fs::path desktop = desktop_folder();
    std::error_code error;
    bool ok = false;
    if (!desktop.empty() && fs::is_directory(desktop, error)) {
        std::string name = game.name;
        for (char &c : name) {
            if (std::strchr("<>:\"/\\|?*", c)) c = ' ';
        }
        const std::wstring arguments = wide("--play " + game.id);
        for (int n = 1; n < 100; n++) {
            const fs::path path =
                desktop / wide(name + (n > 1 ? " (" + std::to_string(n) + ")" : std::string()) + ".lnk");
            Link old;
            // Replace a shortcut of the same name only if it is ours: from this launcher, or for this game in another
            // copy of it.
            if (fs::exists(path, error)) {
                if (!read_link(path, old)) continue;
                const bool ours = _wcsicmp(old.target.c_str(), game.launcher.c_str()) == 0 ||
                    (is_launcher(fs::path(old.target).u8string()) && old.arguments == arguments);
                if (!ours) continue;
            }
            ok = write_link(path, game, arguments);
            break;
        }
    }
    if (SUCCEEDED(com)) CoUninitialize();
    if (ok) message = "Added to your desktop.";
    return ok;
}

bool put_in_shortcuts(const std::string &in, const Game &game, std::string &out, uint32_t &appid) {
    const std::string data = in.empty() ? std::string("\0shortcuts\0\x08\x08", 13) : in;
    size_t at = 0;
    Field root;
    if (!field(data, at, root, 0) || root.type != 0x00 || lower(root.key) != "shortcuts" || data.size() != at + 1 ||
        data[at] != '\x08')
        return false;

    const std::string exe = "\"" + game.launcher.u8string() + "\"";
    const std::string start = "\"" + game.launcher.parent_path().u8string() + "\"";
    const std::string icon = (game.icon.empty() ? game.launcher : game.icon).u8string();
    const std::string options = "--play " + game.id;

    long next = 0;
    for (const Field &entry : children(data, root)) {
        next = std::max(next, std::strtol(entry.key.c_str(), nullptr, 10) + 1);
        if (entry.type != 0x00) return false;
        const std::vector<Field> fields = children(data, entry);
        std::string their_exe, their_options;
        uint32_t their_id = 0;
        for (const Field &one : fields) {
            const std::string key = lower(one.key);
            if (one.type == 0x01 && key == "exe") their_exe = data.substr(one.value, one.end - 1 - one.value);
            if (one.type == 0x01 && key == "launchoptions")
                their_options = data.substr(one.value, one.end - 1 - one.value);
            if (one.type == 0x02 && key == "appid") std::memcpy(&their_id, data.data() + one.value, 4);
        }
        if (their_options != options || !is_launcher(their_exe)) continue;
        // The entry is there already. Update where the launcher is and the icon. The name, the tags and the rest stay
        // as the player has them.
        out = data.substr(0, entry.value);
        bool has_exe = false, has_start = false, has_icon = false;
        for (const Field &one : fields) {
            const std::string key = lower(one.key);
            if (one.type == 0x01 && key == "exe") {
                out += text_field(one.key, exe);
                has_exe = true;
            } else if (one.type == 0x01 && key == "startdir") {
                out += text_field(one.key, start);
                has_start = true;
            } else if (one.type == 0x01 && key == "icon") {
                out += text_field(one.key, icon);
                has_icon = true;
            } else {
                out.append(data, one.start, one.end - one.start);
            }
        }
        if (!has_exe) out += text_field("Exe", exe);
        if (!has_start) out += text_field("StartDir", start);
        if (!has_icon) out += text_field("icon", icon);
        out.append(data, entry.end - 1, std::string::npos);
        appid = their_id ? their_id : (crc32(their_exe + game.name) | 0x80000000u);
        return true;
    }

    appid = crc32(exe + game.name) | 0x80000000u;
    std::string entry = std::string(1, '\0') + std::to_string(next) + '\0';
    entry += number_field("appid", appid) + text_field("AppName", game.name) + text_field("Exe", exe) +
        text_field("StartDir", start) + text_field("icon", icon) + text_field("ShortcutPath", "") +
        text_field("LaunchOptions", options) + number_field("IsHidden", 0) + number_field("AllowDesktopConfig", 1) +
        number_field("AllowOverlay", 1) + number_field("OpenVR", 0) + number_field("Devkit", 0) +
        text_field("DevkitGameID", "") + number_field("DevkitOverrideAppID", 0) + number_field("LastPlayTime", 0) +
        text_field("FlatpakAppID", "") + std::string(1, '\0') + "tags" + '\0' + "\x08\x08";
    out = data.substr(0, root.end - 1) + entry + data.substr(root.end - 1);
    return true;
}

bool show_in_folder(const fs::path &file, std::string &message) {
    std::error_code error;
    if (!fs::exists(file, error)) {
        message = "That file isn't there anymore.";
        return false;
    }
    fs::path whole = fs::absolute(file, error);
    whole.make_preferred();
    // In tests, no window opens.
    if (fs::path test = from_env("SLUG_TEST_DESKTOP"); !test.empty()) {
        std::ofstream(test / "shown.txt", std::ios::binary) << whole.u8string();
        return true;
    }
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool shown = false;
    PIDLIST_ABSOLUTE item = nullptr;
    if (SUCCEEDED(SHParseDisplayName(whole.c_str(), nullptr, &item, 0, nullptr))) {
        shown = SUCCEEDED(SHOpenFolderAndSelectItems(item, 0, nullptr, 0));
        CoTaskMemFree(item);
    }
    if (SUCCEEDED(com)) CoUninitialize();
    if (!shown) message = "The folder couldn't be opened.";
    return shown;
}

bool add_steam_shortcut(const Game &game, std::string &message) {
    const fs::path steam = steam_folder();
    if (steam.empty()) {
        message = "Steam isn't installed on this PC.";
        return false;
    }
    // Steam keeps its list in memory and writes it when it closes. A change made while Steam is open would be lost.
    if (steam_running()) {
        message = "Close Steam first, then try again.";
        return false;
    }
    const fs::path user = steam_user(steam);
    if (user.empty()) {
        message = "Sign in to Steam once, close it, then try again.";
        return false;
    }
    const fs::path config = user / "config", file = config / "shortcuts.vdf";
    std::error_code error;
    fs::create_directories(config, error);
    std::string in, out;
    bool ok = true;
    const bool there = fs::exists(file, error);
    if (there) in = read_all(file, ok);
    uint32_t appid = 0;
    if (error || !ok || !put_in_shortcuts(in, game, out, appid)) {
        message = "Steam's list of games couldn't be read, so nothing was changed.";
        return false;
    }
    message = "Steam's list of games couldn't be saved.";
    if (there && !fs::copy_file(file, config / "shortcuts.vdf.bak", fs::copy_options::overwrite_existing, error))
        return false;
    const fs::path fresh = config / "shortcuts.vdf.new";
    {
        std::ofstream write(fresh, std::ios::binary | std::ios::trunc);
        write.write(out.data(), static_cast<std::streamsize>(out.size()));
        write.close();
        if (!write) {
            fs::remove(fresh, error);
            return false;
        }
    }
    if (!MoveFileExW(fresh.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        fs::remove(fresh, error);
        return false;
    }
    // The tall picture for Steam's library, if there isn't one yet.
    if (!game.picture.empty()) {
        fs::create_directories(config / "grid", error);
        fs::copy_file(
            game.picture, config / "grid" / (std::to_string(appid) + "p.png"), fs::copy_options::skip_existing, error);
    }
    message = "Added to Steam. Open Steam to see it.";
    return true;
}

} // namespace slug
#endif
