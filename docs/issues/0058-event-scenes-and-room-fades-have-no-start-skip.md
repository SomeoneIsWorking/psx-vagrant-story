---
id: 0058
title: Event scenes and room fades have no Start skip
status: resolved
created: 2026-11-17
updated: 2026-12-16
---

# 0058 — Event scenes and room fades have no Start skip

Status (at filing): open (2026-11-17). Owner: none yet (BATTLE's event script runner and `vs_battle_screenTransitionStep`
`0x800F1A48`).

## Observed
On the New Game route the manor establishing shot, the prologue's in-engine event scenes with their staff credits
(`scratch/caps/after/route4`, frames 12780 to past 17000) and every room transition's fade out and in play through
with no input; Start does nothing during them. Retail has no skip for any of them.

## Covered
The TITLE screens: the publisher logo takes the developer logo's own skip into its fade-out
(`game/render/title_splash.cpp`), the developer logo keeps retail's, and Start skips the intro movie.

## Next
Find a terminal transition each screen owns: the event script's end opcode for an event scene, step 3 of
`vs_battle_screenTransitionStep` for a room fade. A screen with none stays unskippable and is listed here.

## Transcripts (2026-12-05)
Filed by the 2026-11-17 title pass; the logs show no later work on these screens and no user report. Stays open.

## Resolution (2026-12-16)

**Event scenes: retail's own skip, which works in the port.** The filing was wrong that retail has none: the event
script marks a skippable section with opcode 0x0D (`vs_battle_script_0D_beginSkippable`, `scriptSkipMode`
`0x800F4C2C` = 1), and the script runner `func_800BFBB8` (573B8.c) takes Start there: it clears the waits and text
boxes, fades out at speed 255 and runs the section through the skip opcode table to its 0x0E/0x0F end, whose handler
puts the game where the scene leaves it. The 2026-11-17 route pressed nothing during the scenes, so it never saw this.
Shown (hidden, unpaced, Start tapped whenever `scriptSkipMode` read 1, `scratch/sceneskip/`):

| start | without Start | with Start |
|---|---|---|
| New Game (the prologue: manor shot, scenes, staff credits), the new `start` entry `prologue` | the 2026-11-17 route reached free roam past frame 17000 | two skippable sections, one tap each (frames 983 and 1757); free roam (`0x800F196C` = 1) at frame 1863 (`prologue.log`) |
| `start 13` (location 200's entry event) | in the scene at game time 7168 | tap at frame 819, `scriptSkipMode` 2, the handler's warp and the chained sections skip through; step 0 at frame 935 (`scene13.log`) |

No unmarked scene was met on these routes; one that is found stays unskippable and is listed here.

**Room fades: `game/render/room_fade_skip.cpp`.** `vs_battle_exec` reads no field input while a warp fades
(`vs_battle_screenTransitionStep` 1 and 2 out, 4 in), so retail ignores Start there. `drawScreenTransition`
`0x8006D0A4` (new in the decomp's findings) draws the fade, then steps the alpha by `vs_battle_screenTransitionSpeed`;
the owner wraps it and, on Start during those steps, sets the speed to 255, the speed the script skip's own fade out
uses, so the fade ends on that step through retail's terminal branch (alpha 255 ends the room loop, alpha 0 gives step
0). `warpToMap` set that speed and the warp in keeps it, so one Start also takes the warp in at once.

A script's fades stay unskippable: step 5 (out) and 7 (in, the arrival fade of a room with an entry script) run under
the field's input, where Start already has a retail meaning, free look in free roam (`initBattleCameraTransition`) or
the scene's skip in a marked section. Skipping step 7 with Start was tried and entered free look on the same press.

Shown (`start 0`, then `warp save point 2, 4 or 9`, paused and stepped one frame at a time, hidden, unpaced,
`scratch/sceneskip/`): without Start the warp out to save point 2 ran 27 frames (alpha 40 to 255 at speed 8,
`fade0_plain.log`); with Start on its first caught frame the alpha reached 255 on the next step, for the warp within a
zone (step 1, save point 2) and between zones (step 2, save points 4 and 9) (`fadeH*_tap.log`), and each arrival came
up in its room with the HUD (`arrivals_after_warp_out_skip.png`). Every save point arrival fades in through its entry
script (step 7), so the warp in (step 4, a door into a room with no entry script) is not shown in a picture; it takes
the speed the skipped warp out left.
