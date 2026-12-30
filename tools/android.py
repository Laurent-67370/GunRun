"""android.py: what slugbuild.py needs to build for Android on 64-bit ARM (SLUG_TARGET=android). The games become shared libraries,
lib<program>.so, which the app's activity (android/) loads with SDL 2's own (libSDL2.so) and calls the main of.
The compiler is the NDK's clang: SLUG_LLVM is its bin folder (toolchains/llvm/prebuilt/<host>/bin). SDL comes from SLUG_ANDROID_SDK, else
slug-private/sdk/android: SDL2/ (include/SDL2 and lib/libSDL2.so, built for arm64-v8a) and SDL3/ (its headers only: what the shared menu
files take from SDL 3).
The objects are ELF, as Linux's: the section steps are linux.py's. Three things differ from Linux:
- Android 10 (API 29) at least: below it the NDK makes thread_local variables "emulated" (__emutls_v.*), which have no .tdata/.tbss section
  for the steps to find (slugtls, games345/slug_one_copy.h).
- No a*b+c in one step and no merged globals, as on the Mac (tools/mac.py): the sums stay the PC's, and each variable stays a section of
  its own for the steps.
- Every object is position-independent (a shared library), and the library's calls of its own functions stay inside it (-Bsymbolic)."""
import os
from pathlib import Path
import linux
API='29'
TARGET=['--target=aarch64-linux-android'+API]
SDK=Path(os.environ['SLUG_ANDROID_SDK']).resolve() if os.environ.get('SLUG_ANDROID_SDK') else None
FOLDERS=[SDK] if SDK else []
COMPILE=[*TARGET,'-fPIC','-fdata-sections','-ffp-contract=off','-mno-global-merge','-fno-emulated-tls','-DSLUG_ANDROID=1']
def folder(slug_private):return SDK or Path(slug_private)/'sdk/android'
def link(obj):
    return [*TARGET,'-shared','-fuse-ld=lld','-static-libstdc++','-Wl,-Bsymbolic','-Wl,--build-id=none','-Wl,-z,relro','-Wl,-z,max-page-size=16384',
            '-Wl,-s' if os.environ.get('SLUG_STRIP') else '-Wl,--strip-debug','-llog','-landroid','-Wl,--no-undefined']
KEEP_DATA,KEEP_BSS,KEEP_TLS,OWN=linux.KEEP_DATA,linux.KEEP_BSS,linux.KEEP_TLS,linux.OWN
STEPS=linux.STEPS
