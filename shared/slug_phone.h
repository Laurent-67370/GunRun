// The in-game menu on a phone (docs/BUILDING.md): the rows that need a keyboard, a window or a folder the player can
// open are left out there. SLUG_PHONE is set by the app, so the same can be looked at on a computer.
#pragma once
#include "i18n.h"
#include "slug_tabs.h"
#include <cstdlib>
#include <cstring>

namespace slug {
inline bool OnPhone() {
    static const bool phone = getenv("SLUG_PHONE") != nullptr;
    return phone;
}

inline bool NotOnPhone(const std::string &title) {
    static const char *const titles[] = {
        // The app always fills the screen, with the wide picture and the arcade machine
        "Preset", "Screen shape", "Play area", "Machine", "Full screen", "V-Sync", "Shader", "Graphics driver",
        "Shader settings", "Shader list", "HDR", "HDR settings", "Border", "Brighter picture", "Arcade black bars",
        SLUG_OVERSCAN,
        // Its folder is one of the app's, too
        "Custom soundtrack",
        // Android stops the game by itself when another app is in front
        "Pause when you switch away", "Mute in the background", "Esc closes the game", "Autosave",
        // The touch controls have settings of their own, and these need keys to be used
        "Touch controls", "Touch movement", "Set up buttons", "Reset buttons", "Frame advance", "Practice point",
        "Rewind", "Countdown after rewind", "Fast forward", "Fast forward speed", "Sound in fast forward and rewind",
        "Sound while fast forwarding", "Input display"};
    for (const char *one : titles)
        if (title == one) return true;
    return false;
}

// Videos and screenshots go to a folder of the app, which no other app can open. Android has its own.
// The makers' debug menu needs a gamepad's buttons
inline bool PageNotOnPhone(const std::string &page) {
    return page == recomp::layout::kTabCapture || page == recomp::layout::kVideo || page == "Debug" ||
        NotOnPhone(page);
}

// RECOMP_I18N_MISSING lists the texts without a translation as they are shown. This shows it all of them at once.
inline void ListTexts(const recomp::MenuConfig &mc) {
    if (!getenv("RECOMP_I18N_MISSING")) return;
    const auto list = [](const std::string &text) { recomp::i18n::Tr(text.c_str()); };
    for (const recomp::MenuFeature &feature : mc.features) {
        if (feature.category == kAbsent) continue;
        list(feature.title);
        list(feature.description);
        for (const std::string &choice : feature.choices) list(choice);
    }
    for (const recomp::MenuCommand &command : mc.commands) {
        if (command.category == kAbsent) continue;
        list(command.title);
        list(command.description);
    }
    for (const recomp::MenuPage &page : mc.pages) {
        list(page.name);
        list(page.description);
    }
    for (const recomp::MenuTab &tab : mc.tabs) {
        list(tab.name);
        for (const recomp::MenuRow &row : tab.rows) {
            list(row.title);
            list(row.description);
        }
    }
}

// 3, 4 and 5 list their commands anew now and then, and call this each time
inline void PhoneCommands(recomp::MenuConfig &mc) {
    if (!OnPhone()) return;
    for (recomp::MenuCommand &command : mc.commands)
        if (NotOnPhone(command.title) || PageNotOnPhone(command.category)) command.category = kAbsent;
}

// After Tidy. The features and commands keep their places, by which their hosts know them.
inline void Phone(recomp::MenuConfig &mc) {
    if (!OnPhone()) return;
    for (recomp::MenuFeature &feature : mc.features)
        if (NotOnPhone(feature.title) || PageNotOnPhone(feature.category)) feature.category = kAbsent;
    PhoneCommands(mc);
    const auto capture_tab = [](const recomp::MenuTab &tab) { return PageNotOnPhone(tab.name); };
    mc.tabs.erase(std::remove_if(mc.tabs.begin(), mc.tabs.end(), capture_tab), mc.tabs.end());
    const auto capture_page = [](const recomp::MenuPage &page) { return PageNotOnPhone(page.name); };
    mc.pages.erase(std::remove_if(mc.pages.begin(), mc.pages.end(), capture_page), mc.pages.end());
    const auto left_out = [](const recomp::MenuRow &row) {
        return row.kind == recomp::MenuRow::Page ? PageNotOnPhone(row.title) : NotOnPhone(row.title);
    };
    for (recomp::MenuTab &tab : mc.tabs)
        tab.rows.erase(std::remove_if(tab.rows.begin(), tab.rows.end(), left_out), tab.rows.end());
    mc.hotkey = nullptr;
    ListTexts(mc);
}
} // namespace slug
