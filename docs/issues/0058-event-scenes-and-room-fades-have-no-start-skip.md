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

**Room fades: not skipped, by the user's word (2026-12-16).** A Start skip for warp fades was built
(`c6697ee`, wrapping `drawScreenTransition` `0x8006D0A4` to set `vs_battle_screenTransitionSpeed` to 255) and taken out
the same day: the user found it unnecessary. Room fades play as retail plays them; the RE stays in the decomp's findings.

A script's fades stay unskippable: step 5 (out) and 7 (in, the arrival fade of a room with an entry script) run under
the field's input, where Start already has a retail meaning, free look in free roam (`initBattleCameraTransition`) or
the scene's skip in a marked section. Skipping step 7 with Start was tried and entered free look on the same press.

