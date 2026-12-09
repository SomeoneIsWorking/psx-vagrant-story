---
id: 0061
title: Effect plugin overlays loaded at 0x800F9800 were never published as images, so entering them faulted
status: resolved
symptom: `start 21` aborts about 1200 presents in with a fault at 0x800FB380, "ambiguous code-image identity"
tags: S013,battle,overlays,cd
created: 2026-12-09
---

Reproduced 3 of 3 on main (`start 21`, ires 0, fps60, sink 3840x2160, hidden, fault at present about 1218; the same
fault at 0x800FB380 in every run, also under `PSXPORT_EXEC_INTERPRET`).

Fault line: `host dispatch to 0x800FB380 FAILED (ambiguous code-image identity); the segment that produced this
target began at 0x8009969C` (that block start is stale: the register dump added at the fault shows v1=8, `loadSeq`
returning to its caller). Cause: the guest loads `EFFECT/PLG247.BIN` (LBA 128121) with `vs_main_diskLoadFile` to
0x800F9800, INITBTL's base, and runs it. `OverlayImages` published only TITLE, BATTLE and INITBTL, and the executor
refuses a block entry in RAM that no active image covers, so the first return into the plugin faulted. The same base
holds 120 `PLG*.BIN`, `EFFPURGE.BIN`, `GIM/SCREFF2.PRG` and `MENU/MAINMENU.PRG`; `MENU/MENU?.PRG` load at 0x80102800.

Fix: `OverlayImages::adoptPlugin` publishes a read to 0x800F9800 whose LBA is in `game/images/plugin_catalog.inc`
(generated from the disc by `tools/gen_plugin_catalog.py`: name, base, LBA, bytes, SHA-256; 136 overlays, one slot per base) after the same SHA-256 and
sector-tail checks, called from `cd::readSectors`. `start 21` then runs 3 of 3 to field 2500 without a fault; save
points 3 and 13 unchanged. The menu overlays go through the same owner. Shown (`start 3`, field 2500, Triangle opens the menu, Circle enters and
Cross leaves, hidden, ires 0, fps60, sink 3840x2160): Command, Items, Equip, Status, Data, Options and Quick Manual
open one after another, 3 runs, no fault (`psx-vagrant-story/scratch/ws/menu_sheet.png`). Some sub-menu frames
show leftover picture from the room behind and mid-transition tearing; at 16:9 the margins showed repeated, cut-off menu text. Cause: the menu screens are 320x224 2D screens whose bars, text and backgrounds run to the 4:3 edge, while the canvas stayed widened (BATTLE overlay published) and the margins carried the room and the stale menu pixels. Fix: `AspectPolicy` holds 4:3 while `vs_battle_menuState.currentMenu` (`0x800F51C0`) names a menu screen (`game/render/battle_menu.*`, same rule as the opaque GIM cards); the command list stays widened. Shown at 16:9, `start 3`, Triangle then Circle into Items, Status, Data, Options and Quick Manual: clean black margins (`scratch/vsmenu/wide_run_a_sheet.png`, `wide_run_b_sheet.png`). Menu-only screens (Items, Status, Data, Quick Manual) are byte-identical between two 16:9 runs; at 4:3 all seven shots are identical between two runs of the fixed build and of a build without the hold, and the four menu-only ones are identical across the two builds and the main player build. Frames with the room behind (field, command, Options) differ between builds and between stops because the guest's game clock stops at a different value each run (1536/1540/1550); not a margin effect.
