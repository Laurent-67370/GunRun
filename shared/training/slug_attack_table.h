// Score attack's table: one file a game, <game's folder>/saves/score_attack.txt, for every way of playing it (2 and 2
// Turbo share it). Written by the players (training/slug_attack.cpp), read by them and by the launcher. A line for each
// score, the best first: "123400 2026-12-25 Marco area=full shape=16:9 machine=arcade version=turbo speed=optimized
// rapid_fire=0 vulcan_fix=0". Words that are not there are not known: a line of the first tables, "arcade 123400
// 2026-12-25", reads too.
#pragma once
#include <algorithm>
#include <cstdint>
#include <istream>
#include <sstream>
#include <string>
#include <vector>

namespace slugtable {
constexpr int kKept = 10; // places in it

struct Score {
    uint32_t points = 0;
    std::string when, soldier, with; // "" not known; with: the words "name=value" as they are in the file
};

inline std::string Value(const Score &score, const std::string &name) {
    std::istringstream in(score.with);
    for (std::string w; in >> w;) {
        if (w.size() > name.size() && w[name.size()] == '=' && w.compare(0, name.size(), name) == 0)
            return w.substr(name.size() + 1);
    }
    return {};
}

inline bool Digits(const std::string &w) {
    return !w.empty() && w.size() < 10 && std::all_of(w.begin(), w.end(), [](char c) { return c >= '0' && c <= '9'; });
}

inline std::vector<Score> Read(std::istream &in) {
    std::vector<Score> list;
    for (std::string line; std::getline(in, line);) {
        std::istringstream words(line);
        Score s;
        std::string w;
        if (!(words >> w)) continue;
        if (w == "arcade" || w == "optimized") {
            s.with = "speed=" + w;
            if (!(words >> w)) continue;
        }
        if (!Digits(w)) continue;
        s.points = static_cast<uint32_t>(std::stoul(w));
        while (words >> w) {
            if (w.find('=') != std::string::npos)
                s.with += (s.with.empty() ? "" : " ") + w;
            else if (s.when.empty())
                s.when = w;
            else if (s.soldier.empty())
                s.soldier = w;
        }
        if (s.points) list.push_back(s);
    }
    std::stable_sort(list.begin(), list.end(), [](const Score &a, const Score &b) { return a.points > b.points; });
    if (list.size() > static_cast<size_t>(kKept)) list.resize(kKept);
    return list;
}

inline std::string Line(const Score &score) {
    return std::to_string(score.points) + " " + (score.when.empty() ? "-" : score.when) +
        (score.soldier.empty() ? "" : " " + score.soldier) + (score.with.empty() ? "" : " " + score.with);
}

// What was other than usual (Full width, Optimized, Arcade, no Rapid fire or Vulcan Fix, Turbo for 2): short, for the
// screen
inline std::vector<const char *> Differs(const Score &score) {
    std::vector<const char *> d;
    if (Value(score, "area") == "original") d.push_back("Original");
    if (Value(score, "speed") == "arcade") d.push_back("Arcade speed");
    if (Value(score, "machine") == "console") d.push_back("Home console");
    if (Value(score, "version") == "original") d.push_back("Not Turbo");
    if (Value(score, "rapid_fire") == "1") d.push_back("Rapid fire");
    if (Value(score, "vulcan_fix") == "1") d.push_back("Vulcan Fix");
    return d;
}

template <class Translate> std::string Label(const Score &score, Translate tr) {
    std::string out;
    for (const char *w : Differs(score)) out += (out.empty() ? "" : ", ") + std::string(tr(w));
    return out;
}
} // namespace slugtable
