<p align="center"><img src="docs/logo.png" alt="GunRun" width="420"></p>

<h1 align="center">GunRun</h1>

<p align="center"><b>A free fan project that recompiles the Metal Slug games and adds quality of life improvements, all in one
launcher. Metal Slug 1, 2, 2 Turbo, X, 3, 4, 5, 6 and XX as native PC programs, with real widescreen, 60fps, HDR,
shaders, training tools and Score attack.</b></p>

<p align="center">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-blue"></a>
  <img alt="Platforms" src="https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20x86--64-informational">
</p>

<p align="center">
  <a href="../../releases">Download</a> ·
  <a href="https://youtu.be/s2hAoyg3i1Y">Trailer</a> ·
  <a href="#getting-started">Getting started</a> ·
  <a href="#the-games">Games</a> ·
  <a href="#widescreen">Widescreen</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#menu">Menu</a> ·
  <a href="#how-it-works">How it works</a> ·
  <a href="#roadmap">Roadmap</a> ·
  <a href="../../issues">Report a bug</a>
</p>

<p align="center">
  <a href="https://youtu.be/s2hAoyg3i1Y"><img src="https://img.youtube.com/vi/s2hAoyg3i1Y/maxresdefault.jpg" alt="Watch the trailer" width="560"></a>
  <br><sub>Trailer (click to watch on YouTube)</sub>
</p>

This isn't a remake in a new engine. GunRun runs the games' own original code, recompiled into native PC code.

> [!IMPORTANT]
> **No game files are included.** You need your own ROM sets, and we can't help you find them. GunRun only reads them.
> This is an unofficial fan project. It isn't made, approved or supported by SNK, Sega or anyone else who owns the games.

## Getting started

1. Download GunRun for your system from [Releases](../../releases) and unpack it into a new folder.
2. Start `GunRun.exe`, or `gunrun.sh` on Linux.
3. Choose the folder with your ROM sets. GunRun finds the games in it and tells you if something is missing.
4. Pick a game and press Play. The default settings are fine, just play.

<p align="center"><img src="docs/launcher.png" alt="The launcher, with all eight games to choose from" width="800"></p>

## The games

| Game | From | Files you need |
| --- | --- | --- |
| Metal Slug | Neo Geo, 1996 | `mslug.zip` |
| Metal Slug 2 | Neo Geo, 1998 | `mslug2.zip` |
| Metal Slug 2 Turbo | hack of 2 with much less slowdown | `mslug2t.zip` |
| Metal Slug X | Neo Geo, 1999 | `mslugx.zip` |
| Metal Slug 3 | Neo Geo, 2000 | `mslug3.zip` |
| Metal Slug 4 | Neo Geo, 2002 | `mslug4.zip` |
| Metal Slug 5 | Neo Geo, 2003 | `mslug5.zip` |
| Metal Slug 6 | Atomiswave, 2006 | `mslug6.zip`, and `awbios.zip` if `bios0.ic23` isn't in it |
| Metal Slug XX | Xbox 360 download version | `Metal Slug XX (World) (XBLA).zip` |

The Neo Geo games also need **`neogeo.zip`**, the system's own files, in the same folder. The names are those MAME uses.
If you have both versions of 2, you choose in the launcher. We recommend Turbo. Leona in XX is a separate add-on: use Add
in XX's Game settings, under Game file.

## Status

| Area | State |
| --- | --- |
| Metal Slug 1, 2, 2 Turbo, X, 3, 4, 5 | Working |
| Metal Slug 6 | Working |
| Metal Slug XX | Working |
| Widescreen, 16:9 and 16:10 | Working in every game. You may still see small faults at the sides |
| Walking and shooting across the whole wide picture | Working in every game |
| 60fps | Working in every game, experimental: short stretches can still run without the extra pictures |
| HDR | Working, tested on the Steam Deck OLED |
| Shaders and borders | Working in every game |
| Save states | Working in 1 to 6. XX has its own save |
| Windows 10 and 11 | Tested the most |
| Linux, x86-64 | New, with much less testing than Windows |
| Mac | In work |
| Online play | Coming soon, see the [Roadmap](#roadmap) |

Please report anything that looks or plays wrong in [Issues](../../issues). Say which game and mission it was, and add the
log: it's in `user/GunRun/Games/<game>/logs`.

## Widescreen

<p align="center"><img src="docs/widescreen.png" alt="Six of the games in widescreen: Metal Slug, 2 Turbo, 3, 4, 5 and 6" width="960"></p>

The arcade games are 4:3. GunRun shows more of the level instead of stretching the picture. The sides are filled with the
level's own scenery, taken from your copy of the game. Where a game never had anything there, the scenery is continued.

- **Screen shape:** 16:9, 16:10 or the original 4:3.
- **Play area, Full width:** you walk and shoot across the whole wide picture. Enemies still come at the moment and place
  they did in the arcade, so they can pop in at the sides.
- **Play area, Original:** the same wide picture, but you can only go as far as in the arcade.
- **Demos** play exactly as they were recorded.

## What else it adds

- **60fps (experimental):** an extra picture between every two of the game's own, so everything moves more smoothly. The
  game itself plays the same.
- **Speed, 1 to 5 and X:** Optimized gets rid of most of the original slowdown. Arcade keeps it.
- **Less input lag:** several options, with a readout that shows what they do.
- **Pick a mission:** start any mission, at its beginning or at a later part such as "Part 2: Market". In 1 to 6 you can
  also start right at the boss.
- **Score attack** with a score table for each game.
- **Training:** practice point, rewind (1 to 5 and X), fast forward, input display and hit boxes.
- **Cheats:** first weapon, infinite ammo, grenades, lives, time and vehicle armor, invincibility, and calling in a Slug
  (not in 6). All off unless you turn them on.
- **Capture:** screenshots, videos, and the last 30 seconds as a video.
- **The picture:** RetroArch's shaders with their settings, your own shader presets, borders for 4:3, HDR.
- **Comfort:** autosave at each mission, rapid fire, controller rumble, Vulcan Fix, a softer sound filter, blood color,
  game language, straight to the title.

Not every game has every option. The launcher says which games a setting is for.

## Download

| System | What to get |
| --- | --- |
| Windows 10 or 11, 64 bit | `GunRun-v1.0.0-Windows-x64.zip` |
| Linux, x86-64 | `GunRun-v1.0.0-Linux-x64.tar.gz` |

**Windows:** unpack it anywhere except Program Files, and start `GunRun.exe`. The programs aren't signed. If Windows warns
you, choose More info, then Run anyway.

**Linux:** unpack it on the computer it will run on, because copying through Windows or a USB stick can lose the files'
permissions. Double-click `gunrun.sh` and choose Execute, or type `bash gunrun.sh`. It's a native program, you don't need
Proton. On a Steam Deck, do this in Desktop Mode, then use Add to Steam in the launcher to get the games into Game Mode.

**RecompLauncher:** both downloads carry the file [RecompLauncher](https://github.com/elripalda/RecompLauncher) needs to
start each game by itself. Settings and saves then go into the folder it chooses.

**What your computer needs:** a 64 bit system. XX is the heaviest and needs Direct3D 12 on Windows or Vulkan on Linux. We
haven't measured a minimum for each game, so please tell us how yours runs.

The first start of Metal Slug 6 takes about half a minute. The first start of XX unpacks the game and makes the scenery for
the sides, which can take a few minutes. Both happen only once.

### Settings, Steam and starting a game directly

You can start a game from the launcher, from Steam, from a desktop shortcut or with its own program, such as `mslug.exe`.
They all use the same settings and saves, in the folder `user` next to the program.

- **Global settings** in the launcher apply to every game.
- **Game settings**, and what you change in a game's own menu, apply only to that game. "Use global settings" on the
  game's page takes that back.
- **Buttons** are shared by all games, also when you change them in a game's menu. To give one game its own, use the
  Controllers page.
- **Add to Steam** and **Add shortcut** start the game through GunRun without opening the launcher's window. If you move
  the folder, add them again.
- Some settings count from the next start of the game. The menu says so where that is the case.
- **A newer version:** unpack it over the old folder. Settings and saves stay.
- Don't start the programs in the folder `engine` yourself. They need the launcher to tell them where your files are.

## Controls

Change them on the launcher's Controllers page or in a game's menu.

| Action | Player 1 | Player 2 | Gamepad (Xbox names) |
| --- | --- | --- | --- |
| Move | <kbd>↑</kbd> <kbd>↓</kbd> <kbd>←</kbd> <kbd>→</kbd> | <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | D-pad or left stick |
| Shoot | <kbd>Z</kbd> | <kbd>G</kbd> | X |
| Jump | <kbd>X</kbd> | <kbd>H</kbd> | A |
| Grenade | <kbd>C</kbd> | <kbd>J</kbd> | B |
| D (1 to 5 and X) | <kbd>V</kbd> | <kbd>K</kbd> | Y |
| Change weapon (6 and XX) | <kbd>V</kbd> | <kbd>K</kbd> | RB |
| Slug attack (6), Special / Frontal attack (XX) | <kbd>B</kbd> | <kbd>L</kbd> | LB |
| Special action (XX) | <kbd>N</kbd> | <kbd>Y</kbd> | Y |
| Throw weapon (XX) | <kbd>M</kbd> | <kbd>U</kbd> | LT |
| Special melee attack (XX) | <kbd>,</kbd> | <kbd>I</kbd> | RT |
| Start | <kbd>1</kbd> | <kbd>2</kbd> | Start |
| Coin (with Free play off) | <kbd>5</kbd> | <kbd>6</kbd> | Select / Back |

| Key | Does |
| --- | --- |
| <kbd>Esc</kbd>, or the gamepad's Guide button | The menu |
| <kbd>F11</kbd> or <kbd>Alt</kbd>+<kbd>Enter</kbd> | Full screen |
| <kbd>F12</kbd> | A screenshot |
| <kbd>F5</kbd> / <kbd>F9</kbd> (3 to 6) | Save state / load state. In 1, 2 and X, use the menu |
| <kbd>Tab</kbd> (held, with Fast forward on) | Fast forward |
| <kbd>R</kbd> (held, with Rewind on) | Rewind |

## Menu

Every game has the same menu. A game leaves out what it doesn't have.

- **Game:** screen shape, play area, speed, difficulty, lives, time limit, continues, free play, blood, game language,
  arcade (MVS) or home console (AES), and more.
- **Display:** picture size, borders, shaders, HDR, 60fps, input lag readout.
- **Audio:** volume, sound filter, mute in the background.
- **Controls:** buttons, rapid fire, rumble, less input lag.
- **System:** autosave, pause when you switch away.
- **Training, Cheats, Capture:** see [above](#what-else-it-adds).

## How it works

### The recompilation

The arcade games are 68000 machine code. A translator goes through that code and writes C and C++ that does the same thing,
and a normal compiler turns the result into a PC program. It's called static recompilation, and it all happens before you
download anything. The translated code can be entered at about 34,000 places in Metal Slug 1, 50,000 in 2 and 64,000 in X.
6 was SH-4 code for the Atomiswave, and XX was PowerPC code for the Xbox 360.

Your ROM set still supplies the graphics, the sound and the game's other data. The rest of the hardware is done by software
written for that:

- **1, 2, 2 Turbo and X** stand on [neogeorecomp](https://github.com/sp00nznet/neogeorecomp).
- **3, 4 and 5**, the launcher and all the menus stand on [neogecomp](https://github.com/tmcleroy/neogecomp) and
  recomp-common.
- **6** uses parts of [Flycast](https://github.com/flyinghead/flycast) for graphics and sound, by way of
  [Dolphin Blue - Recomp](https://github.com/PocketLucho/Dolphin-Blue---Recomp).
- **XX** runs on [ReXGlue](https://github.com/rexglue/rexglue-sdk) and started from
  [FluffyQuack's port](https://github.com/FluffyQuack/rexglue-MetalSlugXX).

A few small pieces of 2, 2 Turbo, 4 and 5 still run through a built-in emulator of the original processor.

### Making a 4:3 game wide

The Neo Geo draws a picture of 320x224 pixels. We draw 400x224 for 16:9, which adds 40 pixels on each side (360x224 for
16:10).

The Neo Geo has no background layers. Apart from the text on top, everything you see is made of sprites, backgrounds
included. The console can show 381 of them, with at most 96 on one line, and the game only sets up the ones that fit its
4:3 screen. If we asked it for more, it would run out. So we leave its list alone, look up the level's map, work out which
columns come next, and draw those ourselves with the tiles in your ROM. The game never knows they're there.

That works as long as the level goes on past the old screen, and mostly it does. In some places, boss rooms for example, the
artists stopped at the edge. There we continue or mirror what they drew, one scene at a time.

Walking and shooting is a separate job, because the games keep you inside the old screen and remove your shots at its edge.
With Full width we move those limits for you. Enemies keep theirs, so they still show up where and when they did in the
arcade.

6 and XX were made for bigger screens, but the idea is the same: draw the background and the characters that the game leaves
out because they're off its 4:3 screen.

### 60fps

The Neo Geo's screen refreshes about 59 times a second, but Metal Slug mostly moves things on every second refresh. With
60fps on, we keep the last two pictures' worth of sprites and backgrounds, match them up, and draw one more picture with
everything halfway between.

The game never sees that picture. Its logic, timing and difficulty stay as they were. It costs one picture of delay, about
17 milliseconds. If the extra picture isn't ready in time, or the match looks wrong, we show the game's own picture instead.

### How close to the arcade?

**Closest to the arcade:** Play area Original and Speed Arcade. We don't claim that it is exact.

## Roadmap

Plans, not promises. There are no dates, and the order can change.

**Coming soon**

- **Online play**
- **Mac version**, for Apple silicon first, then Intel

**Planned for 1.1**

- **Close to arcade-perfect, 1 to 5 and X:** with every setting on arcade original, we'll compare the games side by side with
  the [Neo Geo core for MiSTer](https://github.com/MiSTer-devel/NeoGeo_MiSTer) and work through the differences we find.
- **Boss Rush** and a **boss health bar**, which is off unless you turn it on.
- **Pictures of the starting places** in Pick a mission, so you see where you'll begin.
- **One shared engine for 1 to 5 and X:** you won't see it, but new features and fixes reach all of them at once.

**Later**

- **Linux on ARM**, probably without XX.
- **MiSTer:** we're looking into it.

Missing something? Suggest it in [Issues](../../issues).

## Repository layout

| Path | Contents |
| --- | --- |
| `games12/` | Metal Slug 1, 2, 2 Turbo and X |
| `games345/` | Metal Slug 3, 4 and 5 |
| `ms6/` | our part of Metal Slug 6, and our changes to Flycast |
| `msxx/` | our part of Metal Slug XX, and our changes to ReXGlue |
| `shared/` | what the games share: menu, shaders, recording, training, wide picture |
| `launcher/` | the launcher, and `slug-go`, which starts the games |
| `lib/` | other people's code, with our changes in it |
| `ready/`, `tools/`, `tests/` | building and checking |
| `docs/` | building instructions |

## Building it

[docs/BUILDING.md](docs/BUILDING.md) has the steps. In short:

- The launcher and the small program that starts the games can be built from this repository and free tools.
- **The games can't be built from this repository alone.** Their translated code is made from the ROMs, so it is not in
  here, and neither are the lists of code addresses that were collected by running the games. The translator is.
- For XX, a part of our changes is missing, too, until its licence is cleared up: see [msxx/README.md](msxx/README.md).

## How it's made

Made with the help of AI coding tools. New builds are compared with earlier ones on recorded runs, picture by picture and
with the game's memory, so that an option that is off changes nothing.

## Credits

GunRun stands on other people's work:

- [neogecomp](https://github.com/tmcleroy/neogecomp), [cps2recomp](https://github.com/tmcleroy/cps2recomp) and
  [recomp-common](https://github.com/tmcleroy/recomp-common) by Tommy McLeroy: the base of 3, 4 and 5, of the launcher
  and of all the menus
- [neogeorecomp](https://github.com/sp00nznet/neogeorecomp) by sp00nznet: the base of 1, 2 and X
- [Flycast](https://github.com/flyinghead/flycast) by flyinghead and its contributors, and
  [Dolphin Blue - Recomp](https://github.com/PocketLucho/Dolphin-Blue---Recomp) by PocketLucho: the base of 6
- [ReXGlue](https://github.com/rexglue/rexglue-sdk) by Tom Clay, which comes from [Xenia](https://xenia.jp), and
  [FluffyQuack's Metal Slug XX port](https://github.com/FluffyQuack/rexglue-MetalSlugXX): the base of XX
- [MAME](https://www.mamedev.org), [Neo Geo Launcher](https://github.com/vornoff/neogeo-launcher) and the MiSTer cores:
  how the machines work
- [Musashi](https://github.com/kstenerud/Musashi), [z80](https://github.com/superzazu/z80) and
  [ymfm](https://github.com/aaronsgiles/ymfm): the processors and the sound chip
- [librashader](https://github.com/SnowflakePowered/librashader) and RetroArch's
  [slang-shaders](https://github.com/libretro/slang-shaders)
- [SDL](https://www.libsdl.org), [Dear ImGui](https://github.com/ocornut/imgui), [Inter](https://rsms.me/inter/),
  [stb](https://github.com/nothings/stb), [FAAC](https://github.com/knik0/faac),
  [minih264](https://github.com/lieff/minih264), [minimp4](https://github.com/lieff/minimp4),
  [Switchres](https://github.com/antonioginer/switchres), FFmpeg, libmspack, zlib and the LZMA SDK

The details and licence texts are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and beside each project's code.

Metal Slug is a trademark of SNK. This project is not affiliated with or endorsed by SNK, Sega or anyone else who owns the
games.

## License

Our own code is under the [GNU GPL, version 3](LICENSE). Code from other projects keeps its own licence: see the notices,
[ms6/README.md](ms6/README.md) and [msxx/README.md](msxx/README.md). The licence covers the code here, not the games.
