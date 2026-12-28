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
| `translate/` | what the translator needs for each game: lists of code addresses, and for 3, 4 and 5 the program files |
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

    python tools/translate/translate.py 1 ../slug-private/translated/1 --roms FOLDER
    python ready/objects.py neogecomp toolkit1 toolkit2 345 x 1
    python games12/build.py 1

**You can't do this from the repository alone.** `translate.py` needs the lists in `slug-private/translate`. They were
collected by running each game for a long time. Some of the translator's inputs are pieces of the games, so none of it is
published. Translating and compiling all seven takes about an hour.

A few pieces of code in 2, 2 Turbo, 4 and 5 are not translated. The programs run them through a built-in 68000 emulator
(Musashi in 2, neogecomp's own in 4 and 5).

## Metal Slug 6 and XX

`ms6/` and `msxx/` hold our part and a patch for the project each is built from. Their README files say which version to
get and where to put it. Both also need the game's translated code, made from your own copy. For XX, a part of our
changes is missing here for now.

## The same bytes again

The same sources and tools give the same programs, byte for byte. `build_all.py` says so if there is an `expected.txt`.
