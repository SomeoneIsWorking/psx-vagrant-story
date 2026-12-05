---
id: 0055
title: A save-point warp taken during the prologue leaves Ashley hidden and frozen in free roam
status: resolved
symptom: after `warp <n>` from the New Game prologue the map loads with its enemies, HUD and minimap, but Ashley is not drawn
tags: S013,debug,battle,warp
created: 2026-10-29
updated: 2026-12-05
---

Observed: New Game (`8600:tap start 4;12000:tap cross 6;12600:tap circle 6`), then `warp 3` at 14000 or 15500
(`scratch/readme-media/probe1`, `probe5`). Save point 3's room loads and Ashley's actor is placed at the target tile
(`D_800F4538[0]` = `0x801203A4`, position `(0x640, 0, 0x640)` for tile (12, 12)), but its flag byte at `+8` reads
`0x94`: `visible` (bit 1) clear and `freeze` (bit 2) set, 2000 steps after the warp. Save points 0, 2, 4, 5, 6 and 12
show the same: no Ashley on screen.

Expected: Ashley stands at the save point, as after the Teleportation spell.

Cause: during the prologue the event script drives puppet actors and keeps actor 0 hidden (`+8` = `0x90` at 13900
and 15400, `visible` clear). `LocationWarp::apply` (`game/frame/location_warp.cpp`) calls the location transition
`func_8007C694` from inside that event, so the transition carries the hidden actor across; the spell is only castable
in free roam, where actor 0 is already visible.

Traced 2026-10-29 (BATTLE.PRG, rood-reverse and Ghidra): `+8` is skip (bit 0), visible (bit 1), freeze (bit 2),
written through `func_800A087C`. `func_8007C694` freezes every actor (`func_8006C250`); the room load `func_80089DC0`
does not touch actor flags, and nothing on the transition path unfreezes them (`func_8006C2A0` runs only from the
menu/battle fades `func_8006C39C` and `func_8007B410`). The only owner that sets actor 0 visible on entry found so far
is the actor reset `func_8009D468`, reached from the SHP load `_loadShp` (`0x8009AC84`) through `0x8009AEA0`, which a
warp to a loaded zone does not run. Which owner unfreezes and shows Ashley after a free-roam Teleportation is not yet
found.

Proper fix: arm the warp only once the game is in free roam with actor 0 under player control (the prologue's own end,
or a loaded save), and refuse it during an event, instead of writing the actor's flags. Until then the README's
free-roam stills are left out; its stills come from the prologue cutscenes.

## Resolution (2026-12-05)

The proper fix named above landed in `34527cb` (fix(warp): take a save point warp only in free roam):
`game/frame/location_warp.cpp:LocationWarp::apply` keeps a warp armed through the prologue's events and transitions
and takes it only in free roam (`0x800F196C` == 1), so the transition no longer carries the event's hidden, frozen
actor 0 across. Ashley's arrival after a gated warp was not captured separately (issue 0059's chain started from
`start 2`); a free-roam warp that still hides Ashley reopens this.
