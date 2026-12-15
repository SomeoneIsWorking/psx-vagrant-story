---
id: 0052
title: Warping to save point 1 (location 15) faults inside BATTLE's object data queue
status: resolved
symptom: `warp 1` jumps to 0x004B0001 about 40 fields after the transition and the run aborts
tags: S013,debug,battle
created: 2026-10-15
updated: 2026-12-15
---

Observed: New Game (`4300:tap start 4;4600:tap cross 6;4800:tap circle 6`), then `9000:warp 1`. Those frames were
measured while each step delivered two fields (issue 0053); one field per step, the route is
`8600:tap start 4;12000:tap cross 6;12600:tap circle 6;14000:warp <n>`. The log shows
`save point 1: location 15 (zone 9 map 6) at (1, 8) requested`, then `host dispatch to 0x004B0001 FAILED ... the
block that produced this target began at 0x8009969C` and `vs_main_execTitle tail stopped at 0x004B0001`. The same
fault follows `warp 0` then `warp 1` from free roam (`0x800F196C` = 1), so the event-script mode is not the cause.
Save points 0, 2, 3, 6 and 12 load their maps and reach free roam. Runs under `scratch/restructure/smoke/probe5`,
`probe6`.

Expected: location 15 loads as it does from the Teleportation spell.

Where: `0x8009969C` is in BATTLE.PRG `vs_battle_processObjectDataQueue` (`0x8009967C`, rood-reverse
`src/BATTLE/BATTLE.PRG/30D14.c`), the per-slot loader dispatch after `VSync(1)`. The cause is not traced: either the
location's object data reaches the queue malformed (a port CD/load defect) or the warp skips state the spell sets
first (`func_800735F8` calls `func_800A1108`, `func_8006F4B0` and `vs_battle_setStateFlag(0xB7, 1)` before
`func_8007C694`). Next step: run the same location from the in-game Teleportation menu, which settles which.

2026-11-04, warp catalogue build (`build/warp`, hidden, unpaced, ires 0, fps60, 4K sink), route above with
`warp save point 1` at frame 14000, and again with `warp save point 0` at 14000 then `warp save point 1` at 17000
(`scratch/warp-fix/r1`, `r2`): both log `save point 1: location 15 (zone 9 map 6) at (1, 8) requested`, load the
room (`reduced/vs_save1.jpg`) and run 3000 more frames without a fault; Ashley is not drawn in either (issue 0055).
One run on 2026-11-03 armed before the prologue's BATTLE was idle still faulted, at `0x00000001`
(`scratch/warp/vs/run.log`, 20:14). The fault is not reproduced on demand; it stays open until its route is found.

## Transcripts (2026-12-05)
No user report and no run of save point 1 since 2026-11-04. Issue 0059's fix (`34527cb`, on main) takes a warp only in
free roam, which no longer arms one before BATTLE is idle as the faulting run did, but no run has shown that this was
the cause, so it stays open.

## Resolution (2026-12-15)

Location 15 at (1, 8) was never save point 1's arrival. Issue 0062 found `LocationWarp::target` adding 1 to MENU0's
`savePointData` word, which `teleportMenu`'s caller takes back (`i - 1`); save point 1 is location 14 (zone 9 map 5)
at (1, 8), and every faulting run had placed Ashley on a tile of the neighbouring room. With `7674411` both
`start 1` (`scratch/freelook/s1`) and `start 2` then `warp save point 1` (`scratch/freelook/w1`) arrive at location
14, Ashley stands on the save point circle, free look shows the room, and no dispatch fault is logged. The faulting
location-15 route is not a retail arrival and is not pursued.
