# Read by build.sh with SYSTEM=linux: Linux x86-64 (Steam Deck), built here with the same clang. Nothing newer than glibc 2.31 is asked for; the C++ library is linked in.
export SLUG_SYSROOT=${SLUG_SYSROOT:-../linux-sdk/sniper}
SO=so; EXE=; GAMELIB=libms6_game.so; HIDE_PATHS=1
TMP=${TMPDIR6:-$MS6/obj6l}; mkdir -p "$TMP/gcc"
CXX=$TOOLS/bin/clang++.exe; TOOLCHAIN=-DCMAKE_TOOLCHAIN_FILE=$HERE/linux.cmake
G14=$SLUG_SYSROOT/usr/lib/gcc-14/lib/gcc/x86_64-linux-gnu/14
TARGET="--target=x86_64-linux-gnu --sysroot=$SLUG_SYSROOT --gcc-install-dir=$G14"
cp "$SLUG_SYSROOT/lib/x86_64-linux-gnu/libgcc_s.so.1" "$TMP/gcc/libgcc_s.so"	# (missing in gcc 14's folder)
LINK="$TARGET -fuse-ld=lld -L$TMP/gcc -static-libstdc++ -Wl,-rpath,\$ORIGIN -Wl,--as-needed -Wl,-z,relro -Wl,-z,defs -Wl,--build-id=none"
export CFLAGS="--gcc-install-dir=$G14" CXXFLAGS="--gcc-install-dir=$G14"
export LDFLAGS="${LINK#*--gcc-install-dir=$G14 }"	# (cmake adds the target and the gcc folder itself)
GAMEOPT="$TARGET -fPIC -fvisibility=hidden"; GAMELINK="$LINK -Wl,-Bsymbolic -s"; PLAYLINK="$LINK -s"
SDL=$SLUG_SYSROOT/usr; SDLLIB=$SLUG_SYSROOT/usr/lib/x86_64-linux-gnu/libSDL3.so.0; SYSLIBS="-lpthread -ldl -lm"
ZLIBINC=$SLUG_SYSROOT/usr/include; ZLIBLIB=$SLUG_SYSROOT/usr/lib/x86_64-linux-gnu/libz.so
# The video encoders as the port has built them
ENCODERS=${ENCODERS:-$P/port/made2/linux/objects/neogecomp/libvideo_encoders.a}
LIBRASHADER=${LIBRASHADER:-../linux-sdk/librashader-new/x/librashader.so}
