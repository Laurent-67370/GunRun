{"androdun", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Andro Dunos on the Neo Geo MVS (Visco, 1992). Per-game settings read by the neogecomp toolkit.

name = Andro Dunos
title = Andro Dunos
id = androdun
app_id = io.github.tmcleroy.neogecomp.androdun
disclaimer = Not affiliated with Visco or SNK.
# (A shoots; B changes the weapon type; C and D do nothing)
buttons = Shot|Type change|C|D

# The ROM set (MAME's androdun, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no protection chip, no PWAIT (nothing in the MiSTer core's romsets.xml)
rom_set = androdun
rom_parent = neogeo
rom_name = Andro Dunos (NGM-049)(NGH-049)
released = 1992
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Andro Dunos (NGM-049)(NGH-049)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, Visco's coming)
title_frame = 750
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 2680
fix = 049-s1.s1:6349de5d
# The sound driver (SNK's)
sound_program = 049-m1.m1:edd2acf4
)cfg"},
{"aof3", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Art of Fighting 3 on the Neo Geo MVS (SNK, 1996). Per-game settings read by the neogecomp toolkit.

name = Art of Fighting 3
title = Art of Fighting 3: The Path of the Warrior
id = aof3
app_id = io.github.tmcleroy.neogecomp.aof3
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's aof3, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no PWAIT (nothing but its name in the MiSTer core's romsets.xml); its second program
# ROM is banked the ordinary way
rom_set = aof3
rom_parent = neogeo
rom_name = Art of Fighting 3 - The Path of the Warrior _ Art of Fighting - Ryuuko no Ken Gaiden
released = 1996
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-13
cover = Art of Fighting 3 - The Path of the Warrior _ Art of Fighting - Ryuuko no Ken Gaiden
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, SNK's coming)
title_frame = 715
# The title picture: the logo whole, with its copyright line (from a board never set up, with free play: 2480 to 2560 and on)
title_screen = 2520
# The fix layer's tiles and the sound driver
fix = 096-s1.s1:cc7fd344
sound_program = 096-m1.m1:cb07b659
)cfg"},
{"blazstar", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Blazing Star on the Neo Geo MVS (Yumekobo, 1998). Per-game settings read by the neogecomp toolkit.

name = Blazing Star
title = Blazing Star
id = blazstar
app_id = io.github.tmcleroy.neogecomp.blazstar
disclaimer = Not affiliated with Yumekobo or SNK.
# (A held charges a shot; B, pressed while the charged shot is out, makes it burst; C and D do nothing)
buttons = Shot|Burst|C|D

# The ROM set (MAME's blazstar, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no protection chip, no PWAIT (nothing in the MiSTer core's romsets.xml)
rom_set = blazstar
rom_parent = neogeo
rom_name = Blazing Star
released = 1998-01-19
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-15
cover = Blazing Star
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, Yumekobo's coming)
title_frame = 750
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo
# with no input (between two flashes of its PRESS START)
title_screen = 4800
fix = 239-s1.s1:d56cb498
# The sound driver (SNK's, as Yumekobo had it: "Ver 2.0")
sound_program = 239-m1.m1:d31a3aea
)cfg"},
{"breakers", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Breakers on the Neo Geo MVS (Visco, 1996). Per-game settings read by the neogecomp toolkit.

name = Breakers
title = Breakers
id = breakers
app_id = io.github.tmcleroy.neogecomp.breakers
disclaimer = Not affiliated with SNK or Visco.
buttons = A|B|C|D

# The ROM set (MAME's breakers, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = breakers
rom_parent = neogeo
rom_name = Breakers
released = 1996
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Breakers
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, the NEO-GEO logo coming)
title_frame = 280
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 2350
# The fix layer's tiles and the sound driver
fix = 230-s1.s1:076fb64c
sound_program = 230-m1.m1:3951a1c1
# (plain cartridge, no PWAIT or ROMWAIT: in step with the MiSTer core for 5,000 frames, 4,986 of 4,992 frames' work
# RAM the same, every picture compared (16) the same: docs/ACCURACY.md)
)cfg"},
{"breakrev", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Breakers Revenge on the Neo Geo MVS (Visco, 1998). Per-game settings read by the neogecomp toolkit.

name = Breakers Revenge
title = Breakers Revenge
id = breakrev
app_id = io.github.tmcleroy.neogecomp.breakrev
disclaimer = Not affiliated with SNK or Visco.
buttons = A|B|C|D

# The ROM set (MAME's breakrev, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = breakrev
rom_parent = neogeo
rom_name = Breakers Revenge
released = 1998
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-08
cover = Breakers Revenge
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, Visco's logo coming)
title_frame = 290
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 1970
# The fix layer's tiles and the sound driver
fix = 245-s1.s1:e7660a5d
sound_program = 245-m1.m1:00f31c66
)cfg"},
{"fatfursp", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy

name = Fatal Fury Special
title = Fatal Fury Special
id = fatfursp
app_id = io.github.tmcleroy.neogecomp.fatfursp
series = Fatal Fury
disclaimer = Not affiliated with SNK.
buttons = Light punch|Light kick|Strong punch|Strong kick
rom_set = fatfursp
rom_parent = neogeo
rom_name = Fatal Fury Special _ Garou Densetsu Special (set 1)(NGM-058)(NGH-058)
released = 1993-09-16
added = 2026-12-20
cover = Fatal Fury Special _ Garou Densetsu Special (set 1)(NGM-058)(NGH-058)
hardware = neogeo
title_frame = 1500
title_screen = 1500
fix = 058-s1.s1:2df03197
sound_program = 058-m1.m1:ccc5186e
)cfg"},
{"fatfury3", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy

name = Fatal Fury 3
title = Fatal Fury 3: Road to the Final Victory
id = fatfury3
app_id = io.github.tmcleroy.neogecomp.fatfury3
series = Fatal Fury
disclaimer = Not affiliated with SNK.
buttons = Light punch|Light kick|Strong punch|Strong kick
rom_set = fatfury3
rom_parent = neogeo
rom_name = Fatal Fury 3 - Road to the Final Victory _ Garou Densetsu 3 - haruka-naru tatakai (NGM-069)(NGH-069)
released = 1995-03-27
added = 2026-12-20
cover = Fatal Fury 3 - Road to the Final Victory _ Garou Densetsu 3 - haruka-naru tatakai (NGM-069)(NGH-069)
hardware = neogeo
title_frame = 1500
title_screen = 3400
fix = 069-s1.s1:0b33a800
sound_program = 069-m1.m1:fce72926
port_wait = 1
)cfg"},
{"garou", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Garou: Mark of the Wolves on the Neo Geo MVS (SNK, 1999). Per-game settings read by the neogecomp toolkit.

name = Garou: Mark of the Wolves
title = Garou: Mark of the Wolves
id = garou
app_id = io.github.tmcleroy.neogecomp.garou
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's garou, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = garou
rom_parent = neogeo
rom_name = Garou - Mark of the Wolves (NGM-2530)
released = 1999
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-08
cover = Garou - Mark of the Wolves (NGM-2530)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, the game's own opening coming)
title_frame = 540
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3000
sound_program = 253-m1.m1:36a806be

# The cartridge: SNK's CMC42 (sprites and fix tiles encrypted) and the SMA chip (program scrambled, its own banks)
cart = garou
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = 3562907e
)cfg"},
{"goalx3", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy

name = Goal! Goal! Goal!
title = Goal! Goal! Goal!
id = goalx3
app_id = io.github.tmcleroy.neogecomp.goalx3
disclaimer = Not affiliated with Visco.
buttons = Shoot / Slide|Pass / Tackle|Short kick|D

rom_set = goalx3
rom_parent = neogeo
rom_name = Goal! Goal! Goal!
released = 1995
added = 2026-12-19
cover = Goal! Goal! Goal!
hardware = neogeo
title_frame = 800
title_screen = 1900
fix = 209-s1.s1:c0eaad86
sound_program = 209-m1.m1:cd758325
)cfg"},
{"kizuna", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Kizuna Encounter: Super Tag Battle on the Neo Geo MVS (SNK, 1996). Per-game settings read by the neogecomp toolkit.

name = Kizuna Encounter
title = Kizuna Encounter: Super Tag Battle
id = kizuna
app_id = io.github.tmcleroy.neogecomp.kizuna
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's kizuna, every file found by its checksum, some of them Savage Reign's; the board's own files from
# the neogeo set beside it). A plain cartridge: no encryption, no PWAIT (nothing but its name in the MiSTer core's
# romsets.xml)
rom_set = kizuna
rom_parent = neogeo
rom_name = Kizuna Encounter - Super Tag Battle _ Fu'un Super Tag Battle
released = 1996-09-20
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-14
cover = Kizuna Encounter - Super Tag Battle _ Fu'un Super Tag Battle
hardware = neogeo
# Accuracy: against the MiSTer core (simulated), 5,000 frames from power-on into a two-player fight: in step to the end, all
# 25 pictures compared the same; 4,945 of 4,992 frames' work RAM the same, none differing for more than 4 frames in a row
# The fix layer's tiles and the sound driver
fix = 216-s1.s1:efdc72d7
sound_program = 216-m1.m1:1b096820
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, the opening coming;
# the very first power-on, with nothing saved, shows the logo first)
title_frame = 715
# The title picture: the logo whole (from a board never set up, with free play)
title_screen = 2700
)cfg"},
{"kof2000", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters 2000 on the Neo Geo MVS (SNK, 2000). Per-game settings read by the neogecomp
# toolkit.

name = The King of Fighters 2000
title = The King of Fighters 2000
id = kof2000
app_id = io.github.tmcleroy.neogecomp.kof2000
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's kof2000, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = kof2000
rom_parent = neogeo
rom_name = The King of Fighters 2000 (NGM-262?)
released = 2000-07-26
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-15
cover = The King of Fighters 2000 (NGM-2570) (NGH-2570)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, the
# game's own start: its screen goes black at 540, the attract coming after)
title_frame = 540
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title
# logo with no input
title_screen = 1900
# The sound driver (encrypted: the CMC50 decrypts it; the fix tiles are cut from the sprites' end)
sound_program = 257-m1.m1:4b749113

# The cartridge: SNK's SMA (the program encrypted, its banks switched, a random-number source) and CMC50 (sprites and the
# sound driver encrypted, the fix tiles the sprites' last 512 KB, banked as KOF 2003's) (machine/neogeo_cart.cpp)
cart = kof2000
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = 3388ed35
# (PWAIT 1, as the MiSTer core's romsets.xml has it for kof2000)
port_wait = 1
)cfg"},
{"kof2001", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters 2001 on the Neo Geo MVS (Eolith / SNK, 2001). Per-game settings read by the neogecomp
# toolkit.

name = The King of Fighters 2001
title = The King of Fighters 2001
id = kof2001
app_id = io.github.tmcleroy.neogecomp.kof2001
disclaimer = Not affiliated with SNK or Eolith.
buttons = A|B|C|D

# The ROM set (MAME's kof2001, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = kof2001
rom_parent = neogeo
rom_name = The King of Fighters 2001 (NGM-262?)
released = 2001-11-15
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-14
cover = The King of Fighters 2001 (NGM-262_)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, the game's
# logo coming: it fades in from 350. The very first power-on, with nothing saved, resets itself once, as KOF '96's does, and
# is some 290 frames behind)
title_frame = 345
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on, with nothing saved, that
# shows the title logo with no input
title_screen = 3280
# The sound driver (encrypted: the CMC50 decrypts it; the fix tiles are cut from the sprites' end)
sound_program = 265-262-m1.m1:a7f8119f

# The cartridge: SNK's CMC50 (sprites and the sound driver encrypted, the fix tiles the sprites' last 128 KB); its program
# and its samples are plain (machine/neogeo_cart.cpp)
cart = cmc50
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = 32a443d0
# (no PWAIT: none in the MiSTer core's romsets.xml for kof2001)
)cfg"},
{"kof2002", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters 2002 on the Neo Geo MVS (Eolith / Playmore, 2002). Per-game settings read by the neogecomp
# toolkit.

name = The King of Fighters 2002
title = The King of Fighters 2002
id = kof2002
app_id = io.github.tmcleroy.neogecomp.kof2002
disclaimer = Not affiliated with SNK, Playmore or Eolith.
buttons = A|B|C|D

# The ROM set (MAME's kof2002, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = kof2002
rom_parent = neogeo
rom_name = The King of Fighters 2002 (NGM-2650)(NGH-2650)
released = 2002-10-10
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-08
cover = The King of Fighters 2002 (NGM-2650)(NGH-2650)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, Playmore's
# logo coming: it fades in from 365)
title_frame = 360
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 2940
# The sound driver (encrypted: the CMC50 decrypts it; the fix tiles are cut from the sprites' end)
sound_program = 265-m1.m1:85aaa632

# The cartridge: SNK's CMC50 (sprites, fix tiles and the sound driver encrypted), the NEO-PCM2 (samples scrambled) and
# its program's parts out of order, as Matrimelee's with KOF 2002's own values (machine/neogeo_cart.cpp)
cart = kof2002
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = a8b7be02
# (no PWAIT: none in the MiSTer core's romsets.xml for kof2002, and the board sim's fight run (6000 frames, --pwait 0) is
# in step with the port's without one: no port_wait here)
)cfg"},
{"kof2003", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters 2003 on the Neo Geo MVS (SNK Playmore, 2003). Per-game settings read by the neogecomp toolkit.

name = The King of Fighters 2003
title = The King of Fighters 2003
id = kof2003
app_id = io.github.tmcleroy.neogecomp.kof2003
disclaimer = Not affiliated with SNK or SNK Playmore.
buttons = A|B|C|D

# The ROM set (MAME's kof2003, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = kof2003
rom_parent = neogeo
rom_name = The King of Fighters 2003 (NGM-2710, Export)
released = 2003-12-12
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-14
cover = The King of Fighters 2003 (NGM-2710, Export)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, SNK
# Playmore's logo coming: it fades in from 310)
title_frame = 308
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
# (it comes at the end of the opening)
title_screen = 3960
# The sound driver (encrypted: the CMC50 decrypts it; the fix tiles are cut from the sprites' end)
sound_program = 271-m1c.m1:f5515629

# The cartridge: SNK's NEO-PVC (the program scrambled, 8 KB of RAM at 2FE000, its own banking and a colour converter),
# CMC50 (sprites, fix tiles and the sound driver encrypted) and NEO-PCM2 (samples scrambled) (machine/neogeo_cart.cpp)
cart = kof2003
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = 656c183f
# (two CRC-32s of the samples as they are heard, by which the PCM2's values are found at load: Pcm2Solve)
sample_check = e3a8f5c9,59a447df
# (no PWAIT or ROMWAIT: the MiSTer core's romsets.xml gives kof2003 only its cmc 2 and pvc 1, and the
# board sim's fight run (5,000 frames, with neither) is in step with the port's: docs/ACCURACY.md)
)cfg"},
{"kof94", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters '94 on the Neo Geo MVS (SNK, 1994). Per-game settings read by the neogecomp toolkit.

name = The King of Fighters '94
title = The King of Fighters '94
id = kof94
app_id = io.github.tmcleroy.neogecomp.kof94
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's kof94, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = kof94
rom_parent = neogeo
rom_name = The King of Fighters '94 (NGM-055)(NGH-055)
released = 1994-08-25
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-13
cover = The King of Fighters '94 (NGM-055)(NGH-055)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, the opening's letter coming)
title_frame = 745
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3060
# The fix layer's tiles and the sound driver
fix = 055-s1.s1:825976c1
sound_program = 055-m1.m1:f6e77cf5
# The cartridge's waits: one cycle on each word read from its program at 000000-0FFFFF, the code's own words too
# (ROMWAIT), and one on each access to 200000-2FFFFF (PWAIT), as the MiSTer core's romsets.xml has them
rom_wait = 1
port_wait = 1
# Accuracy: against the MiSTer core (simulated), 5,000 frames from power-on into a fight: in step to the end, all 25
# pictures compared the same; 4,819 of 4,992 frames' work RAM the same, none differing for more than 4 frames in a row
)cfg"},
{"kof94te", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters '94: Team Edit Edition, Matt Greer's (city41) hack of KOF '94 that adds custom teams. A mod of
# kof94, played from the player's own kof94te set (version 1.4.2, KOF '95 style portraits: FBNeo's kof94te) beside their
# kof94 set: nothing of either is in this repository. Per-game settings read by the neogecomp toolkit.

name = The King of Fighters '94: Team Edit Edition
title = The King of Fighters '94: Team Edit Edition
id = kof94te
app_id = io.github.tmcleroy.neogecomp.kof94te
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The launcher: a mod of kof94 (kept with it, not in its place), by Matt Greer
mod_of = kof94
mod_author = Matt Greer (city41)
mod_url = https://github.com/city41/kof94te

# The ROM set: FBNeo's kof94te (version 1.4.2), a split set whose other files are kof94's (every file found by its
# checksum). It loads as kof94 does (rom_base), with its own file in the place of each it changed (rom_changed)
rom_set = kof94te
rom_parent = kof94 neogeo
rom_base = kof94
rom_changed = 055-p1.p1:f10a2042=055-p1te.p1:e4d3e394 055-c1.c1:b96ef460=055-c1te.c1:daf4f5d5 055-c2.c2:15e096a7=055-c2te.c2:849bdfba 055-c7.c7:62f66888=055-c7te.c7:78bf6367 055-c8.c8:fe0a235d=055-c8te.c8:7f680a75
# (kept in save states and replays: those made with the patch's 1.2.4, which this game took first, are not loaded)
set_version = 1.4.2
rom_how = It is the hack's version 1.4.2 with KOF '95 style portraits, as FBNeo has it.
rom_name = The King of Fighters '94: Team Edit Edition
released = 2024-06-03
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = The King of Fighters '94 (NGM-055)(NGH-055)
hardware = neogeo
title_frame = 745
title_screen = 3060
# The fix layer's tiles and the sound driver
fix = 055-s1te.s1:dcd024d2
sound_program = 055-m1.m1:f6e77cf5
# The cartridge's waits, KOF '94's own (the hack's 1.2.4 did not run with them: its team select never answered the controls.
# 1.4.2's does, through the select and into the fights)
rom_wait = 1
port_wait = 1
# Accuracy: against the MiSTer core (simulated, the same waits), 4,800 frames from power-on through the select into a fight:
# in step to the end, the pictures compared (every 200 frames) the same; 4,535 of 4,792 frames' work RAM the same, none
# differing for more than 3 frames in a row. (The hack's own code runs in 200000-2FFFFF, where its words wait too)
)cfg"},
{"kof95", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters '95 on the Neo Geo MVS (SNK, 1995). Per-game settings read by the neogecomp toolkit.

name = The King of Fighters '95
title = The King of Fighters '95
id = kof95
app_id = io.github.tmcleroy.neogecomp.kof95
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's kof95, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = kof95
rom_parent = neogeo
rom_name = The King of Fighters '95 (NGM-084)
released = 1995-07-25
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-13
cover = The King of Fighters '95 (NGM-084)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, SNK PRESENTS coming; the
# very first power-on, with nothing saved, shows the logo's end)
title_frame = 715
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3700
# The fix layer's tiles and the sound driver
fix = 084-s1.s1:de716f8a
sound_program = 084-m1.m1:6f2d7429
# Accuracy: against the MiSTer core (simulated), 5,000 frames from power-on into a fight: in step to the end, all 25
# pictures compared the same; 4,880 of 4,992 frames' work RAM the same, none differing for more than 4 frames in a row
)cfg"},
{"kof96", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters '96 on the Neo Geo MVS (SNK, 1996). Per-game settings read by the neogecomp toolkit.

name = The King of Fighters '96
title = The King of Fighters '96
id = kof96
app_id = io.github.tmcleroy.neogecomp.kof96
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's kof96, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = kof96
rom_parent = neogeo
rom_name = The King of Fighters '96 (NGM-214)
released = 1996-07-30
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-13
cover = The King of Fighters '96 (NGM-214)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, SNK PRESENTS coming; the
# very first power-on, with nothing saved, resets itself once and shows the logo's end)
title_frame = 715
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3630
# The fix layer's tiles and the sound driver
fix = 214-s1.s1:1254cbdb
sound_program = 214-m1.m1:dabc427c
# Accuracy: against the MiSTer core (simulated), 5,000 frames from power-on into a fight: in step to the end, all 25
# pictures compared the same; 4,746 of 4,992 frames' work RAM the same, none differing for more than 7 frames in a row
)cfg"},
{"kof97", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters '97 on the Neo Geo MVS (SNK, 1997). Per-game settings read by the neogecomp toolkit.

name = The King of Fighters '97
title = The King of Fighters '97
id = kof97
app_id = io.github.tmcleroy.neogecomp.kof97
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's kof97, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = kof97
rom_parent = neogeo
rom_name = The King of Fighters '97 (NGM-2320)
released = 1997-07-28
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-08
cover = The King of Fighters '97 (NGM-2320)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, its rankings coming)
title_frame = 1005
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 4185
# The fix layer's tiles and the sound driver
fix = 232-s1.s1:8514ecf5
sound_program = 232-m1.m1:45348747
# The cartridge's PWAIT: one wait cycle on each access to 200000-2FFFFF (the MiSTer core's romsets.xml; the board sim's
# fight run matches only with it)
port_wait = 1
)cfg"},
{"kof98", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters '98 on the Neo Geo MVS (SNK, 1998). Per-game settings read by the neogecomp toolkit.

name = The King of Fighters '98
title = The King of Fighters '98
id = kof98
app_id = io.github.tmcleroy.neogecomp.kof98
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's kof98, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = kof98
rom_parent = neogeo
rom_name = The King of Fighters '98 - The Slugfest _ King of Fighters '98 - dream match never ends (NGM-2420)
released = 1998-07-23
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-08
cover = The King of Fighters '98 - The Slugfest _ King of Fighters '98 - dream match never ends (NGM-2420)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, the
# game's own opening coming)
title_frame = 555
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3255
# The fix layer's tiles and the sound driver
fix = 242-s1.s1:7f7b4805
sound_program = 242-m1.m1:4ef7016b

# The cartridge's PWAIT: none (the MiSTer core's romsets.xml gives kof98 no p_wait, its loader's default 0; kof98h has
# 1), and the board sim's fight run is in step with the port's without one: no port_wait here
# The cartridge: its program scrambled, and the ALTERA chip's overlay at 000100 (machine/neogeo_cart.cpp)
cart = kof98
)cfg"},
{"kof99", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The King of Fighters '99 on the Neo Geo MVS (SNK, 1999). Per-game settings read by the neogecomp
# toolkit.

name = The King of Fighters '99
title = The King of Fighters '99
id = kof99
app_id = io.github.tmcleroy.neogecomp.kof99
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's kof99, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = kof99
rom_parent = neogeo
rom_name = The King of Fighters '99 - Millennium Battle (NGM-2510)
released = 1999-07-22
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-14
cover = The King of Fighters '99 - Millennium Battle (NGM-2510)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, the
# game's own opening coming: it begins at 540)
title_frame = 535
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title
# logo with no input
title_screen = 1900
# The sound driver (plain; the same driver as KOF '98's up to its song table)
sound_program = 251-m1.m1:5e74539c

# The cartridge: SNK's SMA (the program encrypted, its banks and random numbers the chip's) and CMC42 (the sprites
# encrypted, the fix tiles the sprites' last 128 KB, not banked); its sound driver and samples are plain
# (machine/neogeo_cart.cpp)
cart = kof99
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = 13b700e6
# (PWAIT 1, as the MiSTer core's romsets.xml has it for kof99)
port_wait = 1
)cfg"},
{"lastblad", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The Last Blade on the Neo Geo MVS (SNK, 1997). Per-game settings read by the neogecomp toolkit.

name = The Last Blade
title = The Last Blade
id = lastblad
app_id = io.github.tmcleroy.neogecomp.lastblad
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's lastblad, every file found by its checksum; the board's own files from the neogeo set beside it). A
# plain cartridge: no encryption, no PWAIT or ROMWAIT (nothing but its name in the MiSTer core's romsets.xml)
rom_set = lastblad
rom_parent = neogeo
rom_name = The Last Blade _ Bakumatsu Roman - Gekka no Kenshi (NGM-2340)
released = 1997
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-14
cover = The Last Blade _ Bakumatsu Roman - Gekka no Kenshi (NGM-2340)
hardware = neogeo
# The fix layer's tiles and the sound driver
fix = 234-s1.s1:95561412
sound_program = 234-m1.m1:087628ea
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, the opening coming;
# the very first power-on, with nothing saved, shows the logo first)
title_frame = 720
# The title picture: the logo whole, before its PRESS START (from a board never set up, with free play)
title_screen = 5640
)cfg"},
{"lastbld2", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The Last Blade 2 on the Neo Geo MVS (SNK, 1998). Per-game settings read by the neogecomp toolkit.

name = The Last Blade 2
title = The Last Blade 2
id = lastbld2
app_id = io.github.tmcleroy.neogecomp.lastbld2
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's lastbld2, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = lastbld2
rom_parent = neogeo
rom_name = The Last Blade 2 (NGM-2430 ~ NGH-2430)
released = 1998
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-08
cover = The Last Blade 2 _ Bakumatsu Roman - Dai Ni Maku Gekka no Kenshi (NGM-2430)(NGH-2430)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, the game's own opening coming)
title_frame = 540
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3420
# The fix layer's tiles and the sound driver
fix = 243-s1.s1:c9cd2298
sound_program = 243-m1.m1:acf12d10
)cfg"},
{"magdrop3", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Magical Drop III on the Neo Geo MVS (Data East, 1997). Per-game settings read by the neogecomp toolkit.

name = Magical Drop III
title = Magical Drop III
id = magdrop3
app_id = io.github.tmcleroy.neogecomp.magdrop3
disclaimer = Not affiliated with Data East or SNK.
buttons = Pull|Throw|Add a line|D

# The ROM set (MAME's magdrop3, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no protection chip, no PWAIT (nothing in the MiSTer core's romsets.xml)
rom_set = magdrop3
rom_parent = neogeo
rom_name = Magical Drop III
released = 1997
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-13
cover = Magical Drop III
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, Data East's logo coming)
title_frame = 760
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input (its PUSH START blinked off)
title_screen = 3560
# The fix layer's tiles and the sound driver
fix = 233-s1.s1:7399e68a
sound_program = 233-m1.m1:5beaf34e
)cfg"},
{"matrim", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Power Instinct Matrimelee on the Neo Geo MVS (Noise Factory / Atlus, 2002). Per-game settings read by the neogecomp
# toolkit.

name = Power Instinct Matrimelee
title = Power Instinct Matrimelee
id = matrim
app_id = io.github.tmcleroy.neogecomp.matrim
disclaimer = Not affiliated with SNK, Atlus or Noise Factory.
buttons = A|B|C|D

# The ROM set (MAME's matrim, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = matrim
rom_parent = neogeo
rom_name = Matrimelee / Shin Gouketsuji Ichizoku Toukon
released = 2002
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-08
cover = Matrimelee _ Shin Gouketsuji Ichizoku Toukon (NGM-2660) (NGH-2660)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, Playmore's logo coming)
title_frame = 540
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 2460
# The sound driver (encrypted: the CMC50 decrypts it; the fix tiles are cut from the sprites' end)
sound_program = 266-m1.m1:456c3e6c

# The cartridge: SNK's CMC50 (sprites, fix tiles and the sound driver encrypted), the NEO-PCM2 (samples scrambled) and
# its program's parts out of order (machine/neogeo_cart.cpp)
cart = matrim
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = c91e50c9
# (no PWAIT: no wait cycles at 200000-2FFFFF, as the MiSTer core's romsets.xml has it and the board sim's fight run
# agrees)
)cfg"},
{"mslug", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Metal Slug: Super Vehicle-001 on the Neo Geo MVS (Nazca, 1996). Per-game settings read by the neogecomp toolkit.

name = Metal Slug
title = Metal Slug: Super Vehicle-001
id = mslug
app_id = io.github.tmcleroy.neogecomp.mslug
disclaimer = Not affiliated with Nazca or SNK.
buttons = Shot|Jump|Bomb|D

# The ROM set (MAME's mslug, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = mslug
rom_parent = neogeo
rom_name = Metal Slug - Super Vehicle-001
released = 1996-04-19
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-14
cover = Metal Slug - Super Vehicle-001
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on
# (752 to 763 are black, between the SNK logo and the opening)
title_frame = 762
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 1540
# The fix layer's tiles and the sound driver
fix = 201-s1.s1:2f55958d
sound_program = 201-m1.m1:c28b3253

# The cartridge: a plain one, nothing to undo (its 2 MB program has its first megabyte in the file's second half, which
# the set's layout table knows). No PWAIT: none in the MiSTer core's romsets.xml for mslug
# Checked against the MiSTer NeoGeo core (3,500 frames from power-on, into mission 1, shooting, grenades and lost lives):
# 0 pixels differing in the 17 pictures compared (every 200 frames), and work RAM in step to the end: 2,308 of the last
# 2,592 frames the same below 10F300, the others by a few bytes of the stack and of counters that never part
)cfg"},
{"mslug2", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Metal Slug 2: Super Vehicle-001/II on the Neo Geo MVS (SNK, 1998). Per-game settings read by the neogecomp toolkit.

name = Metal Slug 2
title = Metal Slug 2: Super Vehicle-001/II
id = mslug2
app_id = io.github.tmcleroy.neogecomp.mslug2
disclaimer = Not affiliated with SNK.
buttons = Shot|Jump|Bomb|D

# The ROM set (MAME's mslug2, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = mslug2
rom_parent = neogeo
rom_name = Metal Slug 2 - Super Vehicle-001-II
released = 1998-04-02
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-15
cover = Metal Slug 2 - Super Vehicle-001_II (NGM-2410) (NGH-2410)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on
# (1004 to 1021 are black, between the SNK logo and the opening)
title_frame = 1020
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 1400
# The fix layer's tiles and the sound driver
fix = 241-s1.s1:f3d32f0f
sound_program = 241-m1.m1:94520ebd

# The cartridge: a plain one, nothing to undo (a 1 MB program and a 2 MB second one banked in at 200000). No PWAIT: none
# in the MiSTer core's romsets.xml for mslug2
# Checked against the MiSTer NeoGeo core (6,000 frames from power-on, through the Soldier Select into mission 1,
# shooting, jumping, grenades and the Camel Slug): 0 pixels differing in the 30 pictures compared (every 200 frames), and
# work RAM in step to the end: 5,888 of the 5,992 frames the same below 10F200, the others by a byte or a few for one
# frame each, never two in a row; from frame 3,520 four bytes of old stack words at 10F230 sit shifted, unread
)cfg"},
{"mslug3", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Metal Slug 3 on the Neo Geo MVS (SNK, 2000). Per-game settings read by the neogecomp toolkit.

name = Metal Slug 3
title = Metal Slug 3
id = mslug3
app_id = io.github.tmcleroy.neogecomp.mslug3
disclaimer = Not affiliated with SNK.
buttons = Shot|Jump|Bomb|D

# The ROM set (MAME's mslug3, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = mslug3
rom_parent = neogeo
rom_name = Metal Slug 3 (NGM-2560)
released = 2000
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Metal Slug 3 (NGM-2560)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on
# (540 to 555 are black, between the screen the game fills as it starts and its title)
title_frame = 545
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 700
# The sound driver
sound_program = 256-m1.m1:eaeec116

# The cartridge: SNK's CMC42 (sprites and fix tiles encrypted) and the SMA chip (program scrambled, its own banks at
# 2FFFE4, no random number generator), as Garou's (machine/neogeo_cart.cpp)
cart = mslug3
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = 1f67b939@20000
# Checked against the MiSTer NeoGeo core (6,000 frames from power-on into mission 1: shooting, jumping and
# grenades, deaths and the continue; the simulator with pchip 6 (its SMA chip) and cmc 1): in step to the end, every
# picture compared the same (30 of 30, every 200 frames); work RAM 5,826 of 5,992 frames the same outside the 68000's
# stack (10F200-10F2FF), none differing for more than 4 frames in a row
)cfg"},
{"mslug4", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Metal Slug 4 on the Neo Geo MVS (Mega and Noise Factory, for Playmore, 2002). Per-game settings read by the
# neogecomp toolkit.

name = Metal Slug 4
title = Metal Slug 4
id = mslug4
app_id = io.github.tmcleroy.neogecomp.mslug4
disclaimer = Not affiliated with SNK.
buttons = Shot|Jump|Bomb|D

# The ROM set (MAME's mslug4, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = mslug4
rom_parent = neogeo
rom_name = Metal Slug 4 (NGM-2630)
released = 2002
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Metal Slug 4 (NGM-2630)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on
# (1800 is black, between the opening's static and the title)
title_frame = 1800
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 1950
# The sound driver
sound_program = 263-m1.m1:46ac8228

# The cartridge: SNK's CMC50 (sprites and the sound driver encrypted, the fix tiles the sprites' last 512 KB, banked as
# Garou's: the core's romsets.xml cmc 1) and the NEO-PCM2 as SNK first made it (each 8 bytes of the samples' halves
# changed over); the program is plain (machine/neogeo_cart.cpp)
cart = mslug4
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey. It is the key whose fix tiles have the
# letters where the board's own sfix has them)
sprite_check = 3388ed35
# (the samples' first 64 KB as heard: the NEO-PCM2's span is found by it at load, Pcm2SnkSolve)
sample_check = be7016e2
# (no PWAIT: none in the MiSTer core's romsets.xml for mslug4)
# Checked against the MiSTer NeoGeo core (6,000 frames from power-on, through the Soldier Select into mission 1:
# shooting, jumping and grenades, deaths, the continue and game over; the simulator with cmc 1): in step to the end,
# every picture compared the same (30 of 30, every 200 frames); work RAM 5,886 of 5,992 frames the same outside the
# 68000's stack (10F200-10F2FF), none differing for more than 2 frames in a row
)cfg"},
{"mslug5", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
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
)cfg"},
{"mslugx", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Metal Slug X: Super Vehicle-001 on the Neo Geo MVS (SNK, 1999). Per-game settings read by the neogecomp toolkit.

name = Metal Slug X
title = Metal Slug X: Super Vehicle-001
id = mslugx
app_id = io.github.tmcleroy.neogecomp.mslugx
disclaimer = Not affiliated with SNK.
buttons = Shot|Jump|Bomb|D

# The ROM set (MAME's mslugx, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = mslugx
rom_parent = neogeo
rom_name = Metal Slug X - Super Vehicle-001
released = 1999-03-19
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-17
cover = Metal Slug X - Super Vehicle-001 (NGM-2500)(NGH-2500)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on
# (280 to 300 are black, between the BIOS's screen and the title's letters flying in)
title_frame = 300
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 900
# The fix layer's tiles and the sound driver
fix = 250-s1.s1:fb6f441d
sound_program = 250-m1.m1:fd42a842

# The cartridge: its program plain (a 1 MB program and a 4 MB second one banked in at 2FFFF0), with a protection chip at
# 2FFFE0-2FFFEF (its PROGEOP board's PLD; machine/neogeo_cart.cpp MslugxRead): without it the game stops at its copy
# warning. The MiSTer core's romsets.xml lists mslugx with no chip, as its Darksoft-pack program has the checks taken out.
# No PWAIT: none there either
# Checked against the MiSTer NeoGeo core (6,000 frames from power-on, through the Soldier Select into mission 1,
# shooting, jumping and grenades, a death, the continue, game over and the attract; the simulator given the chip with
# the port's rules, as the core has none): every picture compared the same (30 of 30, every 200 frames); work RAM in
# step to frame 3,731 (3,435 of 3,723 frames the same below 10F200 outside the register saves at 101000-10109F and the
# protection's counters at 10F00A-10F00D, none differing for more than 3 frames in a row). Those counters part from
# frame 307: the game's wait for the next frame steps 10F00C a pass and adds the raster line into 10F00A, and the port
# ends some frames' work a pass (some 60 cycles) sooner; its checks, run as 10F00C carries over, fall in other frames,
# and in the slowdown at 3,732 the port takes a step two frames later and the work RAM parts (docs/ACCURACY.md)
cart = mslugx
)cfg"},
{"neodrift", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Neo Drift Out: New Technology on the Neo Geo MVS (Visco, 1996). Per-game settings read by the neogecomp toolkit.

name = Neo Drift Out: New Technology
title = Neo Drift Out: New Technology
id = neodrift
app_id = io.github.tmcleroy.neogecomp.neodrift
disclaimer = Not affiliated with Visco or SNK.
buttons = A|B|C|D

# The ROM set (MAME's neodrift, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no banking chip, no PWAIT (MAME's neobase_state; nothing in the MiSTer core's romsets.xml)
# The board sim's fight run (6000 frames, --pwait 0): in step throughout, every picture (20) the same; work RAM the same in
# 5,050 of 5,992 frames, the rest a frame apart, never more than 6 frames in a row
rom_set = neodrift
rom_parent = neogeo
rom_name = Neo Drift Out - New Technology
released = 1996
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-10
cover = Neo Drift Out - New Technology
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, Visco's logo coming)
title_frame = 750
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3200
# The fix layer's tiles and the sound driver
fix = 213-s1.s1:b76b61bc
sound_program = 213-m1.m1:200045f1
)cfg"},
{"pulstar", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Pulstar on the Neo Geo MVS (Aicom, 1995). Per-game settings read by the neogecomp toolkit.

name = Pulstar
title = Pulstar
id = pulstar
app_id = io.github.tmcleroy.neogecomp.pulstar
disclaimer = Not affiliated with Aicom or SNK.
buttons = Shot|B|C|D

# The ROM set (MAME's pulstar, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no protection chip, no PWAIT (nothing in the MiSTer core's romsets.xml)
rom_set = pulstar
rom_parent = neogeo
rom_name = Pulstar
released = 1995-08-21
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Pulstar
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's check over, Aicom's logo coming)
title_frame = 1015
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo
# with no input (PUSH START showing, the ship gone)
title_screen = 4450
fix = 089-s1.s1:c79fc2c8
sound_program = 089-m1.m1:ff3df7c7
)cfg"},
{"rbff1", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy

name = Real Bout Fatal Fury
title = Real Bout Fatal Fury
id = rbff1
app_id = io.github.tmcleroy.neogecomp.rbff1
series = Fatal Fury
disclaimer = Not affiliated with SNK.
buttons = Punch|Kick|Strong attack|Lane change
rom_set = rbff1
rom_parent = neogeo
rom_name = Real Bout Fatal Fury _ Real Bout Garou Densetsu (NGM-095)(NGH-095)
released = 1995-12-20
added = 2026-12-20
cover = Real Bout Fatal Fury _ Real Bout Garou Densetsu (NGM-095)(NGH-095)
hardware = neogeo
title_frame = 1500
title_screen = 2400
fix = 095-s1.s1:b6bf5e08
sound_program = 095-m1.m1:653492a7
)cfg"},
{"rbff2", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy

name = Real Bout Fatal Fury 2
title = Real Bout Fatal Fury 2: The Newcomers
id = rbff2
app_id = io.github.tmcleroy.neogecomp.rbff2
series = Fatal Fury
disclaimer = Not affiliated with SNK.
buttons = Punch|Kick|Strong attack|Lane change
rom_set = rbff2
rom_parent = neogeo
rom_name = Real Bout Fatal Fury 2 - The Newcomers _ Real Bout Garou Densetsu 2 - the newcomers (NGM-2400)
released = 1998-03-20
added = 2026-12-20
cover = Real Bout Fatal Fury 2 - The Newcomers _ Real Bout Garou Densetsu 2 - the newcomers (NGM-2400)
hardware = neogeo
title_frame = 1000
title_screen = 2800
fix = 240-s1.s1:da3b40de
sound_program = 240-m1.m1:ed482791
port_wait = 1
)cfg"},
{"rbffspec", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy

name = Real Bout Fatal Fury Special
title = Real Bout Fatal Fury Special
id = rbffspec
app_id = io.github.tmcleroy.neogecomp.rbffspec
series = Fatal Fury
disclaimer = Not affiliated with SNK.
buttons = Punch|Kick|Strong attack|Lane change
rom_set = rbffspec
rom_parent = neogeo
rom_name = Real Bout Fatal Fury Special _ Real Bout Garou Densetsu Special
released = 1997-01-28
added = 2026-12-20
cover = Real Bout Fatal Fury Special _ Real Bout Garou Densetsu Special
hardware = neogeo
title_frame = 1500
title_screen = 2400
fix = 223-s1.s1:7ecd6e8c
sound_program = 223-m1.m1:3fee46bf
)cfg"},
{"rotd", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Rage of the Dragons on the Neo Geo MVS (Evoga / Noise Factory, 2002). Per-game settings read by the neogecomp toolkit.

name = Rage of the Dragons
title = Rage of the Dragons
id = rotd
app_id = io.github.tmcleroy.neogecomp.rotd
disclaimer = Not affiliated with SNK, Evoga, Noise Factory or Playmore.
buttons = A|B|C|D

# The ROM set (MAME's rotd, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = rotd
rom_parent = neogeo
rom_name = Rage of the Dragons (NGM-264_)
released = 2002
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Rage of the Dragons (NGM-264_)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on
title_frame = 300
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3200
# The sound driver (encrypted: the CMC50 decrypts it; the fix tiles are cut from the sprites' end)
sound_program = 264-m1.m1:4dbd7b43

# The cartridge: SNK's CMC50 (sprites and the sound driver encrypted, the fix tiles the sprites' last 128 KB, not banked)
# and the NEO-PCM2 as SNK first made it (the two halves of every 16 bytes of the samples changed over); the program is
# plain (machine/neogeo_cart.cpp)
cart = rotd
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey. It is the key whose fix tiles have the
# letters where the board's own sfix has them)
sprite_check = 2c7b090e
# (the samples' first 64 KB as heard: the NEO-PCM2's span is found by it at load, Pcm2SnkSolve)
sample_check = 37c816c9
# (no PWAIT: none in the MiSTer core's romsets.xml for rotd)
)cfg"},
{"s1945p", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Strikers 1945 Plus on the Neo Geo MVS (Psikyo, 1999). Per-game settings read by the neogecomp toolkit.

name = Strikers 1945 Plus
title = Strikers 1945 Plus
id = s1945p
app_id = io.github.tmcleroy.neogecomp.s1945p
disclaimer = Not affiliated with Psikyo or SNK.
buttons = Shot|Bomb|C|D

# The ROM set (MAME's s1945p, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = s1945p
rom_parent = neogeo
rom_name = Strikers 1945 Plus
released = 1999-12-24
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-10
cover = Strikers 1945 Plus
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over,
# opening mountain flyover coming)
title_frame = 350
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 940
# The sound driver (unencrypted on CMC42; the fix tiles are cut from the sprites' end)
sound_program = 254-m1.m1:994b4487

# The cartridge: SNK's CMC42 (sprites encrypted, 128 KB unbanked fix tiles cut from the sprites' end; plain 68000,
# Z80 and ADPCM: machine/neogeo_cart.cpp)
cart = cmc42
# (the sprite key is found at load, never stored: the one of 256 whose decrypted 4 KB slice 128 KB before the sprites'
# end has this CRC-32; the default 64 KB slice is blank in s1945p; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = 1f67b939@20000
# Checked against the MiSTer NeoGeo core (610 frames): 0 pixels differing of 71,680 at frames 400/392, 500/492 and
# 600/592 (-8 frame offset from the BIOS first-boot watchdog reset).
)cfg"},
{"samsh5sp", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Samurai Shodown V Special on the Neo Geo MVS (Yuki Enterprise / SNK Playmore, 2004). Per-game settings read by the
# neogecomp toolkit.

name = Samurai Shodown V Special
title = Samurai Shodown V Special
id = samsh5sp
app_id = io.github.tmcleroy.neogecomp.samsh5sp
disclaimer = Not affiliated with SNK or Yuki Enterprise.
buttons = A|B|C|D

# The ROM set (MAME's samsh5sp, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = samsh5sp
rom_parent = neogeo
rom_name = Samurai Shodown V Special / Samurai Spirits Zero Special (NGM-2720)
released = 2004-04-22
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-13
cover = Samurai Shodown V Special _ Samurai Spirits Zero Special (NGM-2720)
hardware = neogeo
title_frame = 600
title_screen = 5000
# The sound driver (encrypted: the CMC50 decrypts it; the fix tiles are cut from the sprites' end)
sound_program = 272-m1.m1:adeebf40

# The cartridge: SNK's CMC50 (sprites, fix tiles and sound driver encrypted), NEO-PCM2
# (samples scrambled), and its 8 MB program's 16 x 512 KB parts out of order (machine/neogeo_cart.cpp)
cart = samsh5sp
sprite_check = b9d01082
# (two CRC-32s of the samples as they are heard, by which the PCM2's values are found at load: Pcm2Solve)
sample_check = 626ac465,0be98882
)cfg"},
{"samsho2", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Samurai Shodown II on the Neo Geo MVS (SNK, 1994). Per-game settings read by the neogecomp toolkit.

name = Samurai Shodown II
title = Samurai Shodown II
id = samsho2
app_id = io.github.tmcleroy.neogecomp.samsho2
disclaimer = Not affiliated with SNK.
buttons = A|B|C|D

# The ROM set (MAME's samsho2, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no banking chip, no PWAIT (MAME's neobase_state; nothing in the MiSTer core's romsets.xml)
# The board sim's fight run (6000 frames, --pwait 0): in step throughout, every picture the same; work RAM the same in
# 5,691 of 5,992 frames, the rest the stack and counters a frame apart, never more than 7 frames in a row
rom_set = samsho2
rom_parent = neogeo
rom_name = Samurai Shodown II _ Shin Samurai Spirits - Haohmaru jigokuhen (NGM-063)(NGH-063)
released = 1994
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-10
cover = Samurai Shodown II _ Shin Samurai Spirits - Haohmaru jigokuhen (NGM-063)(NGH-063)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, the game's own
# opening coming)
title_frame = 750
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3250
# The fix layer's tiles and the sound driver
fix = 063-s1.s1:64a5cd66
sound_program = 063-m1.m1:56675098
)cfg"},
{"sdodgeb", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Super Dodge Ball (Kunio no Nekketsu Toukyuu Densetsu) on the Neo Geo MVS (Technos Japan, 1996). Per-game settings read by the neogecomp toolkit.

name = Super Dodge Ball
title = Super Dodge Ball
id = sdodgeb
app_id = io.github.tmcleroy.neogecomp.sdodgeb
disclaimer = Not affiliated with Technos Japan or SNK.
buttons = A|B|C|D

# The ROM set (MAME's sdodgeb, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no protection chip, no PWAIT or ROMWAIT (nothing in the MiSTer core's romsets.xml)
rom_set = sdodgeb
rom_parent = neogeo
rom_name = Super Dodge Ball _ Kunio no Nekketsu Toukyuu Densetsu
released = 1996
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Super Dodge Ball _ Kunio no Nekketsu Toukyuu Densetsu
hardware = neogeo
# Checked against the MiSTer NeoGeo core (4,000 frames from power-on: the title, Start, the team select, a match with the
# first team's A presses and then made-up sticks and buttons): 3,987 of 4,000 frames' work RAM the same outside the BIOS's
# own variables (0x10F000 up, which differ by a few bytes all along), none for more than a few frames in a row
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, Technos' logo coming)
title_frame = 760
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the whole logo with its copyright line, PUSH START on
title_screen = 1830
# The fix layer's tiles and the sound driver
fix = 208-s1.s1:64abd6b3
sound_program = 208-m1.m1:0a5f3325
)cfg"},
{"sengoku3", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Sengoku 3 on the Neo Geo MVS (Noise Factory, SNK, 2001). Per-game settings read by the neogecomp toolkit.

name = Sengoku 3
title = Sengoku 3
id = sengoku3
app_id = io.github.tmcleroy.neogecomp.sengoku3
disclaimer = Not affiliated with Noise Factory or SNK.
buttons = Attack|Weapon|Jump|Throw

# The ROM set (MAME's sengoku3, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = sengoku3
rom_parent = neogeo
rom_name = Sengoku 3 _ Sengoku Densho 2001 (set 1)
released = 2001-07-18
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-10
cover = Sengoku 3 _ Sengoku Densho 2001 (set 1)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over, city
# opening about to fade in)
title_frame = 300
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 2900
# The sound driver (unencrypted on CMC42; the fix tiles are cut from the sprites' end)
sound_program = 261-m1.m1:7d501c39

# The cartridge: SNK's CMC42 (sprites encrypted, 128 KB unbanked fix tiles cut from the sprites' end; plain 68000,
# Z80 and ADPCM: machine/neogeo_cart.cpp)
cart = cmc42
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = c824b7a2
# (no PWAIT: none in the MiSTer core's romsets.xml for sengoku3, and the board sim's 600-frame run (--pwait 0, through
# boot, city opening, coin and Start into How to play) matches pixel-for-pixel: 0 of 71,680 pixels differing at frames
# 350, 500 and 580)
)cfg"},
{"shocktro", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Shock Troopers on the Neo Geo MVS (Saurus, 1997). Per-game settings read by the neogecomp toolkit.

name = Shock Troopers
title = Shock Troopers
id = shocktro
app_id = io.github.tmcleroy.neogecomp.shocktro
disclaimer = Not affiliated with Saurus or SNK.
buttons = Shot|Dodge|Bomb|Switch

# The ROM set (MAME's shocktro, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = shocktro
rom_parent = neogeo
rom_name = Shock Troopers
released = 1997-11-11
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-10
cover = Shock Troopers (set 1)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on
title_frame = 800
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 1600
# The fix layer's tiles and the sound driver
fix = 238-s1.s1:1f95cedb
sound_program = 238-m1.m1:075b9518
# Checked against the MiSTer NeoGeo core (610 frames): 0 pixels differing of 71,680 at frames 400/392, 500/492 and
# 600/592 (-8 frame offset from the BIOS first-boot watchdog reset).
)cfg"},
{"ssideki", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Super Sidekicks on the Neo Geo MVS (SNK, 1992). Per-game settings read by the neogecomp toolkit.

name = Super Sidekicks
title = Super Sidekicks
id = ssideki
app_id = io.github.tmcleroy.neogecomp.ssideki
series = Super Sidekicks
disclaimer = Not affiliated with SNK.
buttons = Pass / Slide|Shoot / Header|C|D

# The ROM set (MAME's ssideki, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = ssideki
rom_parent = neogeo
rom_name = Super Sidekicks _ Tokuten Ou
released = 1992
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Super Sidekicks _ Tokuten Ou
hardware = neogeo
title_frame = 1050
title_screen = 1600
# The fix layer's tiles and the sound driver
fix = 052-s1.s1:97689804
sound_program = 052-m1.m1:49f17d2d

# The cartridge: its program plain, with the PRO-CT0 security chip (the MiSTer core's romsets.xml: ct0 = 1; machine/neogeo_cart.cpp
# Ct0Write, Ct0Byte). The game checks it four ways (0x025DCC-0x025F1A, at 0x00223A each frame it is asked to: a write at 211112,
# 211112, 233332 or 244442, then the chip's four bytes read back, FF 00 00 00, FF 00 00 00, 00 00 FF FF, 00 FF 00 00). Without it
# the checks fail (the bus reads FF) and the game sets 100004-100006 to FF and goes on. No PWAIT or ROMWAIT: none in romsets.xml
cart = ct0
)cfg"},
{"ssideki2", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Super Sidekicks 2: The World Championship on the Neo Geo MVS (SNK, 1994). Per-game settings read by the neogecomp toolkit.

name = Super Sidekicks 2
title = Super Sidekicks 2: The World Championship
id = ssideki2
app_id = io.github.tmcleroy.neogecomp.ssideki2
series = Super Sidekicks
disclaimer = Not affiliated with SNK.
buttons = Pass / Slide|Shoot / Header|C|D

# The ROM set (MAME's ssideki2, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = ssideki2
rom_parent = neogeo
rom_name = Super Sidekicks 2 - The World Championship _ Tokuten Ou 2 - real fight football (NGM-061)(NGH-061)
released = 1994
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Super Sidekicks 2 - The World Championship _ Tokuten Ou 2 - real fight football (NGM-061)(NGH-061)
hardware = neogeo
title_frame = 2050
title_screen = 2100
# The fix layer's tiles and the sound driver
fix = 061-s1.s1:226d1b68
sound_program = 061-m1.m1:156f6951
)cfg"},
{"ssideki3", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Super Sidekicks 3: The Next Glory on the Neo Geo MVS (SNK, 1995). Per-game settings read by the neogecomp toolkit.

name = Super Sidekicks 3
title = Super Sidekicks 3: The Next Glory
id = ssideki3
app_id = io.github.tmcleroy.neogecomp.ssideki3
series = Super Sidekicks
disclaimer = Not affiliated with SNK.
buttons = Pass / Slide|Shoot / Header|C|D

# The ROM set (MAME's ssideki3, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = ssideki3
rom_parent = neogeo
rom_name = Super Sidekicks 3 - The Next Glory _ Tokuten Ou 3 - eikou e no michi
released = 1995
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = Super Sidekicks 3 - The Next Glory _ Tokuten Ou 3 - eikou e no michi
hardware = neogeo
title_frame = 4250
title_screen = 4250
# The fix layer's tiles and the sound driver
fix = 081-s1.s1:7626da34
sound_program = 081-m1.m1:82fcd863
)cfg"},
{"ssideki4", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# The Ultimate 11: The SNK Football Championship on the Neo Geo MVS (SNK, 1996). Per-game settings read by the neogecomp toolkit.

name = The Ultimate 11
title = The Ultimate 11: The SNK Football Championship
id = ssideki4
app_id = io.github.tmcleroy.neogecomp.ssideki4
series = Super Sidekicks
disclaimer = Not affiliated with SNK.
buttons = Pass / Slide|Shoot / Header|C|D

# The ROM set (MAME's ssideki4, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = ssideki4
rom_parent = neogeo
rom_name = The Ultimate 11 - The SNK Football Championship _ Tokuten Ou - Honoo no Libero
released = 1996
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = The Ultimate 11 - The SNK Football Championship _ Tokuten Ou - Honoo no Libero
hardware = neogeo
title_frame = 3100
title_screen = 3100
# The fix layer's tiles and the sound driver
fix = 215-s1.s1:f0fe5c36
sound_program = 215-m1.m1:a932081d
)cfg"},
{"strhoop", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Street Hoop (Street Slam, Dunk Dream) on the Neo Geo MVS (Data East, 1994). Per-game settings read by the neogecomp toolkit.

name = Street Hoop
title = Street Hoop
id = strhoop
app_id = io.github.tmcleroy.neogecomp.strhoop
disclaimer = Not affiliated with Data East or SNK.
# (A shoots with the ball and jumps without it, B passes or takes it off the other team: the game's How to play)
buttons = Shoot / Jump|Pass / Steal|C|D

# The ROM set (MAME's strhoop, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no protection chip, no PWAIT (nothing in the MiSTer core's romsets.xml)
rom_set = strhoop
rom_parent = neogeo
rom_name = Street Hoop _ Street Slam _ Dunk Dream (DEM-004) (DEH-004)
released = 1994
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-13
cover = Street Hoop _ Street Slam _ Dunk Dream (DEM-004) (DEH-004)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, Data East's logo coming)
title_frame = 750
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input (its PUSH START blinked off)
title_screen = 1440
# The fix layer's tiles and the sound driver
fix = 079-s1.s1:3ac06665
sound_program = 079-m1.m1:bee3455a
)cfg"},
{"svc", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# SNK vs. Capcom: SVC Chaos on the Neo Geo MVS (SNK Playmore, 2003). Per-game settings read by the neogecomp toolkit.

name = SNK vs. Capcom: SVC Chaos
title = SNK vs. Capcom: SVC Chaos
id = svc
app_id = io.github.tmcleroy.neogecomp.svc
disclaimer = Not affiliated with SNK Playmore or Capcom.
buttons = A|B|C|D

# The ROM set (MAME's svc, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = svc
rom_parent = neogeo
rom_name = SNK vs. Capcom - SVC Chaos (NGM-2690)(NGH-2690)
released = 2003-07-24
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-18
cover = SNK vs. Capcom - SVC Chaos (NGM-2690)(NGH-2690)
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the BIOS's memory check over; the
# opening's clouds and its music come at 308)
title_frame = 308
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
# (it comes at the end of the opening, from 3120 to 3480; INSERT COIN is not on it yet at 3180)
title_screen = 3180
# The sound driver (encrypted: the CMC50 decrypts it; the fix tiles are cut from the sprites' end)
sound_program = 269-m1.m1:f6819d00

# The cartridge: SNK's NEO-PVC (the program scrambled, 8 KB of RAM at 2FE000, its own banking and a colour converter),
# CMC50 (sprites, fix tiles and the sound driver encrypted) and NEO-PCM2 (samples scrambled) (machine/neogeo_cart.cpp)
cart = svc
# (the sprite key is found at load, never stored: the one of 256 whose decrypted slice of the sprites, 4 KB from 64 KB
# before their end, has this CRC-32; machine/neogeo_cart.cpp CmcSolveKey)
sprite_check = 4ec2aeef
# (two CRC-32s of the samples as they are heard, by which the PCM2's values are found at load: Pcm2Solve)
sample_check = 1c037d04,2fad8398
# (no PWAIT or ROMWAIT: the MiSTer core's romsets.xml gives svc only its cmc 2 and pvc 1, and the
# board sim's fight run (5,000 frames, with neither) is in step with the port's: docs/ACCURACY.md)
)cfg"},
{"turfmast", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Neo Turf Masters on the Neo Geo MVS (Nazca, SNK, 1996). Per-game settings read by the neogecomp toolkit.

name = Neo Turf Masters
title = Neo Turf Masters
id = turfmast
app_id = io.github.tmcleroy.neogecomp.turfmast
disclaimer = Not affiliated with Nazca or SNK.
buttons = A|B|C|D

# The ROM set (MAME's turfmast, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no banking chip, no PWAIT (MAME's neobase_state; nothing in the MiSTer core's romsets.xml)
# The board sim's fight run (6000 frames, --pwait 0): in step throughout, every picture (20) the same; work RAM the same in
# 5,199 of 5,992 frames, the rest a frame apart, never more than 6 frames in a row
rom_set = turfmast
rom_parent = neogeo
rom_name = Neo Turf Masters _ Big Tournament Golf
released = 1996
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-10
cover = Neo Turf Masters _ Big Tournament Golf
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, Nazca's logo coming)
title_frame = 750
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 2300
# The fix layer's tiles and the sound driver
fix = 200-s1.s1:9a5402b2
sound_program = 200-m1.m1:9994ac00
)cfg"},
{"twinspri", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Twinkle Star Sprites on the Neo Geo MVS (ADK, 1996). Per-game settings read by the neogecomp toolkit.

name = Twinkle Star Sprites
title = Twinkle Star Sprites
id = twinspri
app_id = io.github.tmcleroy.neogecomp.twinspri
disclaimer = Not affiliated with ADK or SNK.
# (C fires by itself once the game's own menu turns that on; D does nothing)
buttons = Shot|Bomb|C|D

# The ROM set (MAME's twinspri, every file found by its checksum; the board's own files from the neogeo set beside it).
# A plain cartridge: no encryption, no protection chip, no PWAIT (nothing in the MiSTer core's romsets.xml). Its program
# is one 2 MB file whose second half is the one at 000000
rom_set = twinspri
rom_parent = neogeo
rom_name = Twinkle Star Sprites
released = 1996
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-14
cover = Twinkle Star Sprites
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, ADK's logo coming)
title_frame = 760
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3000
fix = 224-s1.s1:eeed5758
sound_program = 224-m1.m1:364d6f96
)cfg"},
{"wakuwak7", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Waku Waku 7 on the Neo Geo MVS (Sunsoft, 1996). Per-game settings read by the neogecomp toolkit.

name = Waku Waku 7
title = Waku Waku 7
id = wakuwak7
app_id = io.github.tmcleroy.neogecomp.wakuwak7
disclaimer = Not affiliated with SNK or Sunsoft.
buttons = A|B|C|D

# The ROM set (MAME's wakuwak7, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = wakuwak7
rom_parent = neogeo
rom_name = Waku Waku 7
released = 1996
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-08
cover = Waku Waku 7
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on (the NEO-GEO logo over, Sunsoft's coming)
title_frame = 750
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 3630
# The fix layer's tiles and the sound driver
fix = 225-s1.s1:71c4b4b5
sound_program = 225-m1.m1:0634bba6
)cfg"},
{"wjammers", R"cfg(# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Windjammers on the Neo Geo MVS (Data East, 1994). Per-game settings read by the neogecomp toolkit.

name = Windjammers
title = Windjammers
id = wjammers
app_id = io.github.tmcleroy.neogecomp.wjammers
disclaimer = Not affiliated with Data East or SNK.
buttons = Throw / Dash|Lob / Jump|C|D

# The ROM set (MAME's wjammers, every file found by its checksum; the board's own files from the neogeo set beside it)
rom_set = wjammers
rom_parent = neogeo
rom_name = Windjammers _ Flying Power Disc
released = 1994-02-17
# When it was added to Neogecomp (the day it went into main): the launcher's Date added sort
added = 2026-12-11
cover = Windjammers _ Flying Power Disc
hardware = neogeo
# Start: Straight to the title: the board run unseen to this frame from power-on
title_frame = 800
# Title screens (the launcher's Filter & Sort > Pictures > Title screen): the frame from power-on that shows the title logo with no input
title_screen = 950
# The fix layer's tiles and the sound driver
fix = 065-s1.s1:074b5723
sound_program = 065-m1.m1:52c23cfc
# Checked against the MiSTer NeoGeo core (610 frames): 0 pixels differing of 71,680 at frames 400/392, 500/492 and
# 600/592 (-8 frame offset from the BIOS first-boot watchdog reset).
)cfg"},
