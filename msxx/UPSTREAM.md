# Repairs taken over from rexglue-sdk

From https://github.com/rexglue/rexglue-sdk, read as single web pages on 27 December 2026. Our base is its version 0.8.0.
Licence, read at the newest version and at every commit named here: BSD 3-Clause, "Copyright (c) 2026, Tom Clay" and
"Copyright (c) 2022, Ben Vanik and Xenia project contributors", the same text as our `LICENSE`, which stays with the source and the program.
All of them are in files that only Linux or the Vulkan half uses. The changes were written by hand from the pages, not copied as files.

| Commit | Author | Where here | What |
|---|---|---|---|
| 96bee61 (#387) | Azkali | src/core/threading_posix.cpp | a thread created suspended counts as suspended from the start: a wake-up in between was lost |
| d48a36c (#719) | dwreckgg, tomcl7 | src/core/threading_posix.cpp | no wake-up left over from a thread created suspended; a failed suspension is taken back |
| 6734827 (#733) | Graine25, tomcl7 | include/rex/graphics/pipeline/shader/spirv_translator.h | shader constants lie at multiples of 16 bytes |
| bc57536 | Graine25 | src/graphics/pipeline/shader/spirv_translator_alu.cpp | the result of a kill instruction |
| 02f0093 | Graine25 | src/graphics/pipeline/shader/spirv_translator.cpp | a loop with a count of 0 leaves the loop stacks alone |
| (0.14.0 notes) | | CMakeLists.txt, cmake/rexglue_helpers.cmake | medium instead of large code model on Linux |

Ours, after a line in the notes of 0.13.0 (its code was not read): vulkan_presenter.cpp, one semaphore per picture of the swapchain.

Looked at and left out: f504ff6 (#732, limits for relative indices) as long as no shader of the game is seen to need it;
98d64e9 (#772, pads and window thread) because here the events are already read on the window's thread and nobody waits for it;
the red and blue order (a9c371e) and 10 bit render targets, unless our picture shows such a fault.

## Our own repairs, Linux half (27 December 2026)

- src/core/filesystem_posix.cpp: a file opened for reading and writing was opened for writing only, so nothing could be read.
- src/core/memory_posix.cpp: the shared memory's name goes at once; a game ended from outside left its memory in /dev/shm.
- src/core/exception_handler_posix.cpp: a fault nobody handles ends the program instead of repeating for ever.
