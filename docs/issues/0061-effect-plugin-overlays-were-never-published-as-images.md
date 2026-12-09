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
holds 120 `PLG*.BIN`, `EFFPURGE.BIN` and `GIM/SCREFF2.PRG`.

Fix: `OverlayImages::adoptPlugin` publishes a read to 0x800F9800 whose LBA is in `game/images/plugin_catalog.inc`
(generated from the disc by `tools/gen_plugin_catalog.py`: name, LBA, bytes, SHA-256) after the same SHA-256 and
sector-tail checks, called from `cd::readSectors`. `start 21` then runs 3 of 3 to field 2500 without a fault; save
points 3 and 13 unchanged. Not done: `MENU/*.PRG` and `MAINMENU.PRG` (0x80102800 and 0x800F9800) are loaded the same
way and are still unpublished.
