# Building GunRun

The [README](../README.md#building-it) has the steps for the launcher, on Windows and on Linux. This page is about the rest.

So far we build everything on Windows, the Linux programs too.

## What you need

- Python 3.12 or newer
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) 20250613, ucrt, x86_64. Unpack it next to this folder, or
  set `SLUG_LLVM` to its `bin` folder.
- SDL2 2.32, SDL3 3.4 and zlib for mingw, in a folder of their own as described below
- For Linux programs: the headers and libraries of Steam Runtime 3 "sniper" (x86-64). `SLUG_SYSROOT` says where.

## The second folder

What must not be in the repository lies in a folder named `slug-private` next to this one, or where `SLUG_PRIVATE` says:

| Folder | |
|---|---|
| `sdk/SDL2`, `sdk/SDL3`, `sdk/zlib` | the libraries: `include`, `lib` and `bin`, and for zlib `libz.a` |
| `translate/` | the program files of 3, 4 and 5, taken from your ROMs by `tools/translate/programs.py` |
| `translated/` | the games' programs as C and C++, made by `tools/translate/translate.py` |
| `patched/` | a few translated files of 3, 4 and 5 with our calls in them, made by `games345/calls.py` |
| `objects/`, `out/` | what was built. You can delete it. |
| `expected.txt` | optional: a list of checksums the finished programs are compared with |

Never put anything from there into the repository. `.gitignore` helps, but look for yourself.

## The launcher

This works with the tools above and nothing from a game:

    python tools/build_all.py launcher slug-go

It makes `GunRun.exe` and `slug-go.exe` in `slug-private/out`.

## Metal Slug 1 to 5 and X

You need your own ROMs: `FOLDER` is where `mslug.zip`, `mslug2.zip` and the others are, with `neogeo.zip`.

First the engines. The translator needs parts of them:

    python ready/objects.py neogecomp toolkit1 toolkit2 345

Metal Slug 1, 2, 2 Turbo and X (`1`, `2`, `2t` and `x`):

    python tools/translate/translate.py 1 ../slug-private/translated/1 --roms FOLDER
    python ready/objects.py 1
    python games12/build.py 1

Metal Slug 3, 4 and 5. `programs.py` takes the game's program out of your ROMs first:

    python tools/translate/programs.py FOLDER 3
    python tools/translate/translate.py 3 ../slug-private/translated/3
    python ready/objects.py 3
    python games345/build.py 3

A translator can't find every piece of code by itself, because some places are only reached while the game runs. We ran the
games for a long time and noted those places. The lists are in `tools/translate/entries`. They hold addresses and nothing
from the games. `68000-found-later.txt` has places we saw after our last translation. The programs in the download were made
without them.

Compiling all seven takes about an hour. What the translator writes is made from the game, so please don't publish it.

A few pieces of code in 2, 2 Turbo, 4 and 5 are not translated. The programs run them through a built-in 68000 emulator
(Musashi in 2, neogecomp's own in 4 and 5).

## Metal Slug 6 and XX

`ms6/` and `msxx/` hold our part and a patch for the project each is built from. Their README files say which version to
get and where to put it. Both also need the game's translated code, made from your own copy. For XX, a part of our
changes is missing here for now.

## Android: Metal Slug 1, 2 and X

This is experimental, and there is no download: you build the app from your own ROMs, for phones and tablets with
64-bit ARM and Android 10 or newer.

You need the Android NDK (26) and SDL 2, built for `arm64-v8a`. Put into `slug-private/sdk/android`:

- `SDL2/include/SDL2` and `SDL2/lib/libSDL2.so`
- `SDL2/java`: the folder `android-project/app/src/main/java` of the same SDL 2 release
- `SDL3/include`, from SDL 3's source
- For 3: `SDL3/lib/libSDL3.so` and `SDL3/java`. SDL 2 and SDL 3 have Java classes with the same names, so in SDL 3's
  source, rename the package `org.libsdl.app` to `org.libsdl3.app` first (also written `org/libsdl/app` and
  `org_libsdl_app`)

Set `SLUG_TARGET=android`, and `SLUG_LLVM` to the NDK's `toolchains/llvm/prebuilt/<host>/bin`. Translate the games
without `SLUG_TARGET`, as above. Then `ready/objects.py` and `games12/build.py` make `libmslug.so`, `libmslug2.so` and
`libmslugx.so` in `slug-private/android-arm64/out`.

Metal Slug XX is built like the Linux one ([msxx/README.md](../msxx/README.md)), then with `msxx/android/build.sh SRC OUT`,
whose head says what it needs. Put its four libraries into the same `out` folder, and the tables of its scenery into
`out/xx`.

The app is made from those that are there. This needs a JDK, Python's Pillow, and the Android SDK with its
build-tools and a platform:

    SLUG_ANDROID_HOME=<Android SDK> python tools/android_apk.py

Shaders need librashader 0.12.1, built from its source for `aarch64-linux-android` with its C API, and the NDK's
`libc++_shared.so`. Put them beside the games as `liblibrashader.so` and `libc++_shared.so`.

Without `SLUG_ANDROID_KEY` the app is signed with a test key. An update has to be signed with the same key as the app
before it, so for one you give out, set it to a folder with your `gunrun-release.keystore` (PKCS12, alias `gunrun`)
and its `password.txt`.

The settings, missions and bosses of its first screen are in `android/assets/rows.txt`, made from the PC's own lists.
After a change to one of them, make it again:

    SLUG_PC=<folder of the PC's GunRun> python tools/android_rows.py

`GunRun.apk` is then in the same folder. It holds translated code, so please keep it to yourself. On the phone, the app
asks for your ROM sets once.

The app does for the games what the launcher does on a PC (`Setup.java`, as in `launcher/slug/go.cpp`), so they open the
same menu. `SLUG_PHONE` leaves out what a phone has no use for (`shared/slug_phone.h`) and makes the menu's words fit
fingers. Set it on a PC to see the same menu there.

With `SLUG_INTERPRETED=1`, `games12/build.py 1` needs no ROMs and no translated code. The game then runs on the 68000
emulator, and Full width is the same as Widescreen.

## The same bytes again

The same sources and tools give the same programs, byte for byte. `build_all.py` says so if there is an `expected.txt`.
