// SPDX-License-Identifier: GPL-3.0-only
// Pick a mission in the launcher: every game's missions and the parts one can start from after the beginning, in order
// ("Part 2" is the first one). A part's name is shown behind its number ("Part 2: Market"), "" shows the number alone.
// A part's place in its list is also its number for slug-go's --from.
#pragma once
#include <string>
#include <vector>

namespace slug {
struct Places {
    const char *game;
    int boss; // The boss's number for --from, 0: this game has none
    std::vector<std::vector<const char *>> missions;
};

inline const std::vector<Places> kPlaces = {
    {"mslug", 4,
        {
            {"Beach wreck", "Stilt houses", "Shipwreck"}, // Mission 1: Part 2, Part 3, Part 4
            {"Harbor bridge", "Bridge restaurant", "Rooftops"},
            {"Snowy cliffs", "Snowy village", "Tank depot"},
            {"Mansion", "Canyon", "Gun hills"},
            {"Old street", "Parked cars", "Night street"},
            {"Steel bridge", "Broken bridge", "Rocky base"},
        }},
    {"mslug2", 4,
        {
            {"Market", "Old town", "Helicopters"},
            {"Mummy ruins", "Deeper ruins", "Tomb"},
            {"Tanks on the train", "Night train", "Jets"},
            {"Bus", "Canal", "Shacks"},
            {"Rooftops", "Subway", "Sewer"},
            {"Snowy base", "Submarine dock", "Inside the base"},
        }},
    {"mslugx", 4,
        {
            {"Market", "Old town", "Helicopters"},
            {"Mummy ruins", "Deeper ruins", "Tomb"},
            {"Trucks on the train", "Town at dusk", "Jets"},
            {"Bus", "Canal", "Shacks"},
            {"Main street", "Subway", "Sewer"},
            {"Snowy base", "Submarine dock", "Inside the base"},
        }},
    {"mslug3", 4,
        {
            {"Forest", "Under the sea", "Cave"},
            {"Snowy cliffs", "Ice cave", "Night forest"},
            {"Sea floor", "Hidden dock", "Harbor"},
            {"Pyramid", "Old temple", "Mummy cave"},
            {"Forest", "Mothership", "Inside the mothership"},
        }},
    {"mslug4", 3,
        {
            {"Highway", "Canal"},
            {"Tank forest"}, // (the game's second part is the same place as its first)
            {"Snowy valley", "Snowfield"},
            {"Tomb", "Zombie town"},
            {"Below deck", "Ship's deck"},
            {"Factory", "Deep in the factory"},
        }},
    {"mslug5", 3,
        {
            {"Prison ruins", "Stairs"},
            {"Biker bridge", "Upper walkway"},
            {"Walker", "High-rise"},
            {"Under the sea", "Blue tunnel"},
            {"Subway station", "Dark stairs"},
        }},
    {"mslug6", 5,
        {
            {"Hills", "Cave"},
            {"Dark forest"},
            {"Ruined city", "Warehouse", "Sewer"},
            {"Over the sea", "Bay"},
            {"Cavern", "Tunnel", "Pink cave", "Nest"},
        }},
    {"mslugxx", 0,
        {
            {"Scrapyard", "Red scrapyard", "Scrap tunnel", "Scrap heap"},
            {"Mine", "Mine railway", "Giant robot"},
            {"Conveyor belt", "Silos", "Green sewer"},
            {"Waterfall", "Waterfall ruins", "Broken bridge"},
            {"Ruined castle", "Castle walls", "Fallen stairs", "Stone bridge", "Castle hall"},
            {"Snowfield", "Snowy forest", "Snow at sunset", "End of the snowfield"},
            {"Junk factory", "Junk conveyor", "Lava"},
        }},
};

inline const Places &PlacesOf(const std::string &game) {
    for (const Places &one : kPlaces)
        if (game == one.game) return one;
    return kPlaces.front();
}
} // namespace slug
