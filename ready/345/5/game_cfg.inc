R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Metal Slug 5 on the Neo Geo MVS (SNK Playmore, 2003). Per-game settings read by the
# neogecomp toolkit.

name = Metal Slug 5
title = Metal Slug 5
id = mslug5
app_id = io.github.tmcleroy.neogecomp.mslug5
disclaimer = Not affiliated with SNK or SNK Playmore.
buttons = Shot|Jump|Bomb|D

# The ROM set (MAME's mslug5, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = mslug5
rom_parent = neogeo
rom_name = Metal Slug 5 (NGM-2680)
released = 2003
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Metal Slug 5 (NGM-2680)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on
# (760: the title, just after the opening's flash)
title_frame = 760
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 860
# The sound driver
sound_program = 268-m1.m1:4a5a6e0e
# GunRun: another copy of the set, with the same 68000 program. Its pictures pass sprite_check below. Its sound driver
# (m1d) and samples (v1d, v2d) are decrypted already (machine/neogeo_cart.cpp)
rom_also = 268-c1c.c1:ab7c389a=268-c1.bin:27d59de8 268-c2c.c2:3560881b=268-c2.bin:e600dee1 268-c3c.c3:3af955ea=268-c3.bin:b650f098 268-c4c.c4:c329c373=268-c4.bin:10499589 268-c5c.c5:959c8177=268-c5.bin:19352405 268-c6c.c6:010a831b=268-c6.bin:b1531523 268-c7c.c7:6d72a969=268-c7.bin:fe2c1338 268-c8c.c8:551d720e=268-c8.bin:ecce3141 268-m1.m1:4a5a6e0e=268-m1d.bin:6866d696 268-v1c.v1:ae31d60c=268-v1d.bin:14848c5c 268-v2c.v2:c40613ed=268-v2d.bin:696cce3b

# The cartridge: SNK's NEO-PVC (the program scrambled, 8 KB of RAM at 2FE000, its own banking and a colour converter),
# CMC50 (sprites, fix tiles and the sound driver encrypted; the fix tiles not banked: the core's romsets.xml gives no cmc)
# and NEO-PCM2 (samples scrambled) (machine/neogeo_cart.cpp)
cart = mslug5
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = c91e50c9
# (two CRC-32s of the samples as they are heard, by which the PCM2's values are found at load: Pcm2Solve)
sample_check = 052acdfc,5c04243f
# (no PWAIT or ROMWAIT: the MiSTer core's romsets.xml gives mslug5 only its pvc 1)
# Checked against the MiSTer NeoGeo core (6,000 frames from power-on, through How to Play into mission 1: shooting,
# jumping and grenades, deaths, the continue, game over and the attract; the simulator with pvc 1 and pchip 2): in
# step to the end, every picture compared the same (30 of 30, every 200 frames); work RAM 5,823 of 5,992 frames the
# same outside the 68000's stack (10F200-10F2FF), none differing for more than 2 frames in a row
)cfg"
