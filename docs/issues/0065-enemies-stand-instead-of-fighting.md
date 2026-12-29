---
id: 0065
title: Enemies stand instead of fighting
status: resolved
created: 2026-12-22
updated: 2026-12-22
---

# 0065 — Enemies stand instead of fighting

Reports 20261218-214309, -214326 and -214410 (Fedora, build 6d6901d, psxport 1fb80e71), the first two guards of the
wine cellar: with Ashley in battle mode beside them the guards hold their stance. One of them attacked once in about
a minute; neither walks.

## Cause

BATTLE lets an enemy decide or act only while fewer than 490 scan lines have passed since the frame's VSync returned
(`aiLineBudget`; `func_800D8EF4` and `func_800DAED0`). `lineCount` takes that as root counter 1 less the word at
0x80030FE4, which libetc's VSync writes as it returns from a wait. The native VSync never wrote it, so the word stayed 0
and the raw 16-bit counter was under 490 about once in 130 frames.

## Fix

`ResumableContinuation::advance` (`game/execution/dynarec_dispatch.cpp`) writes the HBlank count there when it resumes a
guest that stopped at VSync.

## Proof

The state of 214309, no input, read every logic frame (2026-12-22):

| | without the fix | with it |
|---|---|---|
| frames | 900 | 230 (the run's time limit) |
| guards' turn taken | about 6 frames | most frames, outside an attack |
| walking | one step at each of those | every frame, both guards |
| hits on Ashley | 1 | 3 |

Both guards wait while one of them attacks, in both runs. That was not compared with the console. 214326 and 214410
report the same guards and were not run separately. `PSXPORT_OVERRIDE_DIFF` was not run on VSync: the missing write shows
in the word itself.
