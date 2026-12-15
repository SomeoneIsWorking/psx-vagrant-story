---
id: 0054
title: The frame loop is not owned
status: resolved
created: 2026-10-28
updated: 2026-12-16
---

# 0054 — The frame loop is not owned

Status (at filing): open, cadence owned (2026-10-28). Owner: `game/frame/frame_driver.cpp:FrameDriver::stepFrame`.

## What the code does
Each step commits the fields of the guest's last wait, then the resident/TITLE/BATTLE phases resume until the guest's
VSync `0x8001F6C4`; the per-frame wait is `vs_main_gametimeUpdate` `0x8004261C` (VSync at `0x8004262C`, called by
BATTLE's `func_8007629C` with `vs_gametime_tickspeed`). C++ main is `0x8001F5EC`.

## Fixed: every guest VSync(n) was answered with one field
`StockVSync::serve` suspended the phase and the next step committed one field whatever n, and a phase turn got a whole
field of budget after the CD IRQ and libds work of the field start (about 13 600 ticks) had already run, so 1776 of the
first 6000 steps ended past the field edge and the boundary drifted off the field grid from step 747. Now `StockVSync`
notes the wait (`Timing::noteVSyncWait`), the driver commits `Timing::takeStepFields()` with one SPU advance per field,
and the phase turn (`ResumableContinuation::advance`) takes `ExecutionBudget::untilFieldEdge`, ending on the next field
edge (psxport `docs/presentation.md`, Frame fence and pacing).

Shown unpaced with `PSXPORT_DEBUG=fielddigest,presentseq`:

| run | | cadence (fields/parts) | steps off the field grid | present shots |
|---|---|---|---|---|
| boot, 6000 steps | before | 6000 × 1/1 | 1776 (from 747) | 1000 `62be6f42`, 2000 `7d6b22b9`, 4000 `d19581d5`, 6000 `953e01c4` |
| | after | 5828 × 1/1, 163 × 2/1, 9 × 3/1 | 0 | 1000 `72e61d56`, 2000 `46c397da`, 4000 `36a5ad9d`, 6000 identical |
| New Game to BATTLE (taps at 8600/12000/12600, `warp 0` at 14000), 18000 steps | before | 18000 × 1/1 | 3554 | 16000 and 18000 `b193d4bd` |
| | after | 14079 × 1/1, 3638 × 2/1, 263 × 4/1, 19 × 3/1, one 10/1 | 0 | identical |

Guest RAM hashes match through step 746 and differ from 747, the first turn that is now cut at the field edge; the
boot shots at 1000 to 4000 differ for the same reason (the intro reaches a given frame at another step).

## Fixed: one guest VBlank and one libds status tick per step
That pass still ran the guest VBlank handler (element `0x8003FC00`, handler `0x8002BE50`) and
`LibDsField::serviceField` once per step, so a 2-, 3- or 4-field step lost all but one VBlank: the libetc counter
`0x80032114` read 3000 at step 3000 after 3002 fields (psxport `scratch/dispatch-cost/review-vs-vcount`). psxport
`Timing::advanceDisplayFields` now delivers each field's VBlank before latching the next, and the driver runs the libds
status tick once per field. Same BATTLE route, 18000 steps unpaced (`scratch/dispatch-cost/fix-vs-battle`): the
counter moves `0x57D5` to `0x66A7` between steps 16010 and 17907, 3794 VBlanks, and the digest boundaries between those
steps span 3794.0 fields; 0 of 18000 steps off the grid; the shot at 18000 is still `b193d4bd`. The cadence is now
10132 × 1/1, 7563 × 2/1, 285 × 4/1, 19 × 3/1, one 10/1: BATTLE paces off the counter, so more of its frames wait two
fields.

## Left
- The phases' update and draw still run as guest code inside the overlays; the driver owns the cadence at the replaced
  wait, not the per-frame calls.
- No console-oracle comparison of the cadence; which n BATTLE passes per scene is not tabulated.

## Transcripts (2026-12-05)
No user report. The logs show the 2026-10-28 cadence conversion recorded above, and on 2026-12-02 psxport issue 0214
(open) found this driver begins its logic frame outside `LogicFrame::begin`. Stays open.

## Resolution (2026-12-16)

The loop meets the workspace rule ("Each title owns its frame loop"): `FrameDriver::stepFrame` runs the guest's
update and draw by resuming the resident/TITLE/BATTLE phase to its next wait, the wait is replaced rather than
emulated (`StockVSync` notes `VSync(n)` with `Timing::noteVSyncWait` and suspends the turn, so no guest spin runs),
and the step commits `Timing::takeStepFields()`, which ends an overrun frame on the field the guest clock reached.
The update and draw stay guest code inside a resumable call on purpose: BATTLE's frame body is the inline loop of
`vs_battle_exec` (146C.c), and its menus, event scripts and loaders wait inside nested loops
(`vs_main_gametimeUpdate(0)` at 146C.c 5927, 6385, 6465, 6561, 14713, 15162, 15377), which a host loop calling a
per-frame function could not resume. No guest field spin exists in the decompiled code (`Timing::noteFieldSpin` has
nothing to replace): every `VSync(-1)` read sits inside a `VSync(0)` loop, and TITLE's `while (VSync(1) < 248)` polls
the line count inside one field.

What was left: the driver began its logic frame inline (psxport issue 0214). It now calls
`psx::frame::LogicFrame::begin` (clock, OT spans, pad) and then `Timing::frameTick`; the separate input service is gone.

Shown (hidden, unpaced, `start 0` then `warp save point 2`, two runs, `scratch/sceneskip/fade0_*`): both boot,
take the title, reach BATTLE, warp through the location transition and end with `budget_exit: exits=0` in the
executor ledger (the executor counts an exit each time a turn spends its field budget), so every guest turn ended at
the guest's own wait; `[playcheck] cadence:` shows BATTLE at 0.50 logic ticks per vblank (two fields a frame) and
TITLE's 60 Hz loops at 1.00.
