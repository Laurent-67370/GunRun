// The MVS settings, in the order the launcher keeps them.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int freeplay, level, lives, cont, time, show;
} slug_dips;

extern slug_dips slug_settings;

static inline int slug_read(const char *str, slug_dips *out) {
    int a, b, c, d, e, f = 0; // f is optional: 1 shows the level at the foot of the picture
    if (!str || sscanf(str, "%1d %1d %1d %1d %2d %1d", &a, &b, &c, &d, &e, &f) < 5 || (unsigned)f > 1 ||
        (unsigned)a > 1 || b < 1 || b > 8 || c < 1 || c > 9 || (unsigned)d > 1 || e < 60 || e > 90 || e % 10)
        return 0;
    *out = (slug_dips){a, b, c, d, e, f};
    return 1;
}

// SLUG_DIPS_MORE="demo manual blood language", each a number, or - for the cartridge's own setting. demo: sound in the
// demo. manual: How to Play. blood: 0 off, 1 on. language: 0 Japanese, 1 English, 2 Portuguese, 3 Spanish. 1 has the
// last three in its European table, and its Japanese only on a Japanese machine (slug_country1). Numbers a game doesn't
// have are ignored.
static inline void slug_more(uint8_t *t, int id) {
    const char *e = getenv("SLUG_DIPS_MORE");
    char w[4][4] = {"-", "-", "-", "-"};
    if (!e || sscanf(e, "%3s %3s %3s %3s", w[0], w[1], w[2], w[3]) != 4) return;
    int at[4] = {25, 26, 27, 30};
    for (int i = 0; i < 4; i++) {
        int v = w[i][0] >= '0' && w[i][0] <= '9' && !w[i][1] ? w[i][0] - '0' : -1;
        // 1's own list starts with English.
        if (i == 3 && id == 0x201) v--;
        if (v >= 0 && v < (t[at[i]] & 15)) t[at[i]] = (uint8_t)((t[at[i]] & 15) | (v << 4));
    }
}

// Metal Slug 1 in Japanese: the game asks for the country in the system ROM (C00401: 0 Japan, 1 USA, 2 Europe), so it
// is set to Japan.
static inline void slug_country1(uint8_t *bios, size_t n) {
    const char *e = getenv("SLUG_DIPS_MORE");
    char w[4][4];
    if (e && n > 0x401 && sscanf(e, "%3s %3s %3s %3s", w[0], w[1], w[2], w[3]) == 4 && !strcmp(w[3], "0") &&
        bios[0x401] <= 2) {
        // The system ROM's checksum over the bytes from C00082 on, which it checks at power-on.
        bios[0x80] = (uint8_t)(bios[0x80] - bios[0x401]);
        bios[0x401] = 0;
    }
}

// Metal Slug 1 on the home console starts from its own 3 lives and level 3 (099AE2, before its Options screen) and
// forgets the table. What the player chose is written there instead. With 3 lives or level 4 chosen, the console's own
// value stays. This routine is run from the cartridge, not as translated code.
static inline void slug_console1(uint8_t *rom, size_t n) {
    uint32_t h = 2166136261u; // The two instructions must be the expected ones
    if (n < 0x99AF2) return;
    for (int i = 0x99AE2; i < 0x99AF2; i++) h = (h ^ rom[i]) * 16777619u;
    if (h != 0x12fadf87u) return;
    if (slug_settings.lives != 3) rom[0x99AE5] = (uint8_t)slug_settings.lives;
    if (slug_settings.level != 4) rom[0x99AED] = (uint8_t)(slug_settings.level - 1);
}

// What a change in the test menu goes back to when the game goes on: the table's settings, as the BIOS hands them to the
// game in its RAM (10FD84-10FD93). One for each country. FF: the game doesn't have this one.
extern uint8_t slug_kept[3][16];
extern int slug_country;

static inline void slug_keep(uint8_t *ram) {
    const uint8_t *kept = slug_kept[slug_country];
    uint8_t *p = ram + 0xFD84;
    // Not kept (home console), or the BIOS hasn't filled the place
    if (!kept[4] || memcmp(p, kept, 4) || p[4] < 1 || p[4] > 99 || p[6] > 1 || p[7] > 7 || p[8] > 3) return;
    p[4] = kept[4];
    for (int i = 6; i < 16; i++)
        if (kept[i] != 0xFF) p[i] = kept[i];
}

static inline int slug_apply(uint8_t *rom, size_t n) {
    if (n < 0x122) return 0;
    int id = rom[0x108] * 256 + rom[0x109];
    // 0x941 is Metal Slug 2 Turbo.
    if (id != 0x201 && id != 0x241 && id != 0x941) return 0;
    // The BIOS reads a regional table during cold boot. Metal Slug 1 points into bank 0.
    for (int i = 0x116; i < 0x122; i += 4) {
        unsigned off = (rom[i + 1] << 16) | (rom[i + 2] << 8) | rom[i + 3];
        if (id == 0x201 && off >= 0x200000) off -= 0x100000;
        if (off + 32 > n) return 0;
        uint8_t *t = rom + off;
        if ((t[22] & 15) != 2 || (t[23] & 15) != 8 || (t[24] & 15) != 4) return 0;
        t[20] = slug_settings.lives;
        t[22] = 2 + (slug_settings.cont << 4);
        t[23] = 8 + ((slug_settings.level - 1) << 4);
        t[24] = 4 + (((slug_settings.time - 60) / 10) << 4);
        // The game's own CREDIT/LEVEL item: ON/ON instead of ON/OFF.
        if (slug_settings.show && t[29] == 0x24) t[29] = 0x34;
        // 1 shows both from the start, because its list begins with ON/ON. There the setting takes the level away with
        // ON/OFF.
        if (slug_settings.show && id == 0x201 && t[29] == 0x04) t[29] = 0x14;
        slug_more(t, id);
        for (int k = 0; k < 16; k++)
            slug_kept[(i - 0x116) / 4][k] = k < 6 ? t[16 + k] : t[16 + k] & 15 ? t[16 + k] >> 4 : 0xFF;
    }
    if (id == 0x201) slug_console1(rom, n);
    return 1;
}
