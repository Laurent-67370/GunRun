# Metal Slug 6 on Android (experimental)

A small player (`ms6android.cpp`) that runs GunRun's Metal Slug 6 core with OpenGL ES 3 and touch controls. It has a
small menu of its own with saves,
60 fps, difficulty, lives and training, but not GunRun's own menu.

The steps, with the Android NDK, your own `mslug6.zip` and `awbios.zip`:

1. Clone the Flycast fork named in `../flycast.patch` at its commit. Apply that patch, then `generator.patch`, and put
   a copy of `ms6` in the clone.
2. Build the libretro core with CMake for the PC and for `arm64-v8a`: `-DLIBRETRO=ON -DMS6_MINIMAL=ON -DMS6_DSP_CODE=OFF`.
3. Translate the game on the PC: run the PC core in the clone's headless player (`vnba/host/lr_headless.cpp`) with
   `VNBA_BIOS_BOOT=1 VNBA_AOT=1 VNBA_GENERATE=<folder> VNBA_AOT_DUMP=<folder>/dump.cpp VNBA_AOT_STATIC=seeds.txt
   VNBA_AOT_STATIC_PTR=1 VNBA_AOT_STATIC_SZ1=1 MS6_CODE_END=8c1e0000`. It writes C++ and ends.
4. Compile that C++ and `core/hw/sh4/aot/aot_dll_shim.cpp` for `arm64-v8a` into `libms6_game.so`.
5. Compile `ms6android.cpp` with SDL 3 into `libmslug6.so`, and name the core `libms6core.so`.
6. Put the three libraries beside the others and run `tools/android_apk.py`.

The translated code is made from your ROMs: keep it, and the app, to yourself.
