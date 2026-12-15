---
id: 37
title: BATTLE widescreen draws on the record canvas; the projection distance is gameplay state
status: open
symptom: S010 (true widescreen) needs the room geometry drawn into the canvas margins without moving the projection word
tags: S010,S015,widescreen,projection,decomp
created: 2026-09-27
updated: 2026-12-16
---

## What was built

`vagrant::BattleProjectionOwner` (`game/render/battle_projection.{h,cpp}`), registered through the
per-Core `psx::cpu::NativeDispatcher` from `vagrant::Runtime::admitExecutable` — the only boundary at
which the resident image exists. `vagrant::Session` holds the owner per Core.

It owns the four **resident** SDK leaves, not the overlay call site: BATTLE's presenter
`0x8007629C` re-states a literal `SetGeomOffset(160, 112)` every field, so an owner on the overlay's
call would be overwritten 60 times a second. The leaves are `SetGeomOffset 0x80041540`,
`SetGeomScreen 0x80041534`, `SetDefDrawEnv 0x8002B374`, `SetDefDispEnv 0x8002B434`.

It refuses rather than guesses, in four places, each with a positive test:

1. the GTE control register and the framework's record of the leaf's argument must agree;
2. the leaf's recorded value must equal its own argument register;
3. the guest's own viewport rectangle must agree with the width being published;
4. registration resolves every leaf against the image catalog before installing any, and refuses an
   identity this Core did not publish (BATTLE, TITLE and ENDING all reuse `0x80068800`).

The earlier `derive()` arm (a pure wide-centre derivation) was removed: under the record canvas the guest keeps its
retail centre and draw width, so nothing derives a wide projection.

## How the widening works now

`vagrant::Runtime` declares `RenderPath::Record` and a `GuestWidescreenProjection`; psxport's record canvas holds
`presentationHorizontalMargin` extra columns on each side of the displayed buffer and draws a primitive into them
when its draw area spans the buffer. The guest still projects with centre 160 and a 320 clip, so the only thing that
stops a margin quad is the guest's own screen reject. BATTLE's room draw is
`0x8008AC78` -> `0x8008B1FC` -> `0x8009723C` -> `0x80097388` (quad loop), and every screen test in it goes through
the register-convention routine `0x80098014`, which rejects a quad whose four projected vertices lie wholly outside
x [0,320) or y [0,224). `game/render/battle_cull.{h,cpp}` replaces that routine on the BATTLE generation with the same
test over a box grown by the canvas margin; rows stay retail. At 4:3 the margin is 0, so the box is the retail one.
The verdict only decides whether a packet is emitted; no actor, camera or projection word reads it.

Evidence (S013 route, field 5000): at 4:3 with the enhancement off recordcheck reports `mismatched=0` on all 4868
checked fields; at 16:9 both margins show the room (shots `m_wide/f05000`, `w6/f05000`); `0x8005E248` is `0xE0` in
both runs; over 98 aligned steps 66 are bit-identical in RAM outside the two packet buffers, timers and dead stack
slots, and the rest differ only in the 3-field phase blocks at `0x800F2458..0x800F2540` and `0x800F3DEC..0x800F3F8C`
because the two runs sample different fields of one game frame.

## What the decompilation census established (bounded claim)

| word | writes | reads | the readers |
|---|---|---|---|
| `D_8005DFD6` (published width) | 2 | 1 | `func_800BB874`, a screen-space `LINE_F2` scanline effect — **not a cull** |
| `vs_main_projectionDistance` | 4 | 14 | camera transition, two threshold branches, zoom, fog, menus |
| `vs_main_nearClip` (`0x8005E0C8`) | 2 | 3 | camera transition only |

No screen-space horizontal cull was found in the decompiled part; the room renderer is largely
undecompiled, so this is a bounded claim, not an absence claim.

**The real hazard is gameplay.** `vs_main_projectionDistance` (`0x8005E248`, setter `0x8007CCF0`) is
branched on against 272 and scales the GTE fog. A widening that raised the global would flip a
gameplay decision, so this owner widens the *canvas* and never `H`, and the threshold is a shipped
constant rather than a comment.

## Fixed-layout screens stay 4:3

`vagrant::AspectPolicy` (`game/runtime/runtime.cpp`) holds 4:3 while BATTLE is not the published overlay: the
splashes, the intro movie, the title menu and the NOW LOADING card are 320-wide pictures with other VRAM beside them,
and at 16:9 the movie showed that VRAM (title-screen tiles, a ghost of the logo) in its right margin
(`scratch/caps/before/route/f1000.png`, `f9000.png`). The attract demo runs BATTLE and the guest then reloads TITLE
through `_loadTitlePrg` `0x80041F34`, which nothing published, so BATTLE stayed the resident overlay on the second
movie; `_loadTitlePrg` is now owned and publishes TITLE (`readAndLoadTitle`), retiring BATTLE's generation. After:
the movie is pillarboxed at frames 800, 1000 and 9000 (`scratch/caps/after/splash2`, `after/route3/f9000.png`).

## BATTLE's GIM cards

The prologue staff credits are BATTLE GIM cards (`loadGim`, script opcode 0x17, drawn by `func_800CCA90`): a picture
in the centre and, when the card has a background colour, tiles of that colour over the rest of the 320x240 screen
(`func_800CBBCC`). Nothing draws beside them, so at 16:9 the margins showed other VRAM (`scratch/caps/after/route4/f15600.png`,
margin luma up to 204). `game/render/battle_cards.cpp` reports a visible, loaded, drawn card with a background
colour and `AspectPolicy` holds 4:3 while it is up; after, the same frame is pillarboxed with both margins at luma 0
(`after/repro/f15600.png`), and the world on either side of the card (f15500, f15700) stays 16:9.

## Sky dome and flat backdrop

The room backdrop `0x8008EC48` (rood-reverse upstream `146C.c`) draws one of a tiled picture, a flat fill (all five
room sky colours equal) or the sky dome `0x8009820C` (upstream `2EA3C.s`): 34 vertices through `rtv0tr`, then 64
gouraud triangles dropped when all three corners lie past one edge of x [0,320) or y [0,224).
`game/render/battle_sky.cpp` replaces the dome natively with the same transform, writes and packet chain, the reject
box from `battle_cull::widenedBox`; the flat fill's POLY_FT4 is moved to the widened box after the original runs. At
4:3 both are the retail bytes. On the manor's establishing shot the dome now fills both margins
(`after/route3/f12860.png`), where before only the triangles that straddled the 4:3 edge showed.

## Weather particles

Rain `0x8008F440` draws a falling drop only when it projects inside x (0, 320), y (0, 240); a native pass drawing the
margin drops from a snapshot of the pass's inputs was tried and removed: on the manor shot it drew one streak, and
of the 35 save points only 13 and 14 have particles (`0x800F1DC0` = 128), which are the other system
(`func_8008F9A4` seeds the same `0x800F1DD4` array as square flakes) and stop at the 4:3 edge, the right margin
empty (`scratch/caps/after/rain_a/w13.png`).

The flake pass is `func_8008FDC4`, not a drawing of state it already keeps: a flake it draws inside x (0, 320) drifts
on the next tick and calls libc `rand()` (shared with BATTLE's combat code, `74088.c`), while one it leaves undrawn
falls 32 times faster and respawns through `func_80090A1C`, which also calls `rand()`. Its visibility test drives the
flakes' motion and the RNG, so the game's own state holds no faithful margin flake, and widening the test would
change gameplay. Faithful margin flakes need the game itself to simulate them; the margins stay without flakes.
(Superseded 2026-12-10, below: the save point 13/14 system is the screen-space dust pass `func_80090434`, and the
seen test is taken on the widened columns.)

## Tiled backdrop, scanlines, rain (2026-12-09)

`game/render/battle_sky.cpp` owns `func_8009147C` natively: the retail tile pass with the tile reject and the black
backing TILE grown by the canvas margin. `game/render/battle_effects.cpp` wraps the scanline pass `func_800BB874`
(its LINE_F2 packets, which logic never reads, are re-spanned from x 0..width to the widened box after the original
runs) and the rain pass `func_8008F440`. Rain: a drop's motion, landing and respawn read only whether it projected
inside x (0, 320), never its packet, so before the original runs the pass projects each falling drop at the position
the original is about to compute (same tick loop, `D_800F1D98` drift, `vs_gametime_tickspeed`) and emits the retail
LINE_G2 streak plus its DR_TPAGE for drops whose x lies in the margins; the original then runs unchanged and owns
every state write. At margin 0 nothing runs before the original.

Shown (save point 13 via `start 13`, `PSXPORT_GUEST_POKE=800F1DCA:1:1` forcing the rain pass on that room's drop array
because no save point room runs rain; paused-and-stepped to presents 2530 and 2600, ires 0, fps60, sink 3840x2160,
`scratch/ws/`): 16:9 two runs byte-identical; 4:3 two runs byte-identical to each other and to main's binary; 16:9
against main's binary at 16:9 differs only in the right margin at present 2530 (a rain streak,
`rain_streak_before/after.png`), nothing inside the 4:3 area.

Not shown in the product: the tiled backdrop and the scanline effect. Neither state occurs in any save point room
(33 surveyed at 2500 fields: `backgroundVisible` and `D_800F4BE4` zero, the scanline pass runs only inside a scripted
scene, `func_800BF850`) nor in the new-game prologue sampled every 250 fields to 17750. Both are behind the world
(0x1FFC bucket) or script-gated, so they stay unproven in a picture until a scene that uses them is reached.

## Room particles (2026-12-10)

`setParticleEffect` (2842C.c) picks one of four passes per room from `MpdRoomSectionB.unk34` (`0x800F1DCA`): rain
`func_8008F440`, snow `func_8008FDC4`, embers `func_8008FAC8` (seeded by `func_8008F9A4`) and a screen-space dust
field `func_80090434`. `game/render/battle_effects.cpp` now owns all four natively, translated from the decomp with
every guest call (`rand`, `rsin`/`rcos`, the respawns `func_80090A1C`/`func_8008FA14`, the floor height
`func_8008DC7C`, the floor cell `func_8008B764`) made as retail makes it; `battle_packets` holds the scratch, OT and
GTE steps they share with `battle_sky`. Each pass's column test is `battle_cull::widenedBox`, the one widening. A point the pass stores with RotTransPers's SWC2 goes through
`battle_packets::storeVertex` (psxport `EmitMemory::storeVertex`), so it keeps the GTE's sub-pixel place as the
guest's store does; written as a plain word, flakes and streaks at ires 8 landed up to a native pixel off the
retail ones (found by the 4:3 identity check below, with the particle arrays byte-identical between the builds).

Rain and snow's test is also state: a particle that projected inside the columns is "seen" and drifts and may land,
an unseen one falls four times as fast straight down and respawns (the earlier rain pass drew margin streaks from that
unseen state, so they fell four times too fast). The native passes take the seen test on the widened columns, so a
particle beside the 4:3 screen moves, lands and respawns as one on it. This changes how many `rand()` draws a frame
makes; in retail that count already follows the camera (it is the number of seen particles), no combat rule reads a
particle, and the projection word is untouched, so it is a wider view, not different gameplay. At 4:3 the box is
retail's and every write and call is retail's. Embers' and dust's tests only draw.

Save point 13 (location 201, outdoor) runs the dust pass; its field is a 320x240x256 box projected about the screen
centre, so near specks already land up to 53 columns beside it and now draw there. Shown (`start 13`, paused and
stepped to game time 7168, ires 0, fps60, sink 3840x2160, hidden, `scratch/vsmargin/`): two 16:9 runs of the fixed
build byte-identical; at 16:9 against the build before it the picture differs only inside the right margin
(x 3382..3607, margin from 3360; `dust_g00_off_top_on_bottom.png`); at 4:3 two runs of each build byte-identical and
the builds identical to each other, which also covers the `battle_sky` move onto `battle_packets` in that room.
Rain, snow and embers run in no surveyed room, so each was forced onto that room's particle array with
`PSXPORT_GUEST_POKE=800F1DCA:<1|2|4>:1` (as the 2026-12-09 rain evidence was), same stop: per pass two 16:9 runs
byte-identical and two 4:3 runs byte-identical to each other and to two runs of the build before. At 16:9 flakes
and streaks now draw in the margins (`snow_top_off_above_on_below.png`, `rain_top_off_above_on_below.png`); the
picture differs inside the 4:3 area as well, because margin particles now move and respawn as seen ones. Embers draw
nothing on screen in that room at either aspect, so their margin drawing has no picture yet.

Survey (2026-12-10, `start <save point>` per run, 16:9, ires 0, fps60, sink 3840x2160, hidden, unpaced, shots once
free roam held; `scratch/vsmargin/survey.log`, sheets `survey_sheet_a.png`, `survey_sheet_b.png`):

| save points | finding |
|---|---|
| 0 2 3 4 6 9 10 12 16 17 19 20 21 22 23 24 25 26 30 32 | no room particles, no tiled backdrop; room geometry, actors and the sky reach the margins, nothing stops at the 4:3 edge; HUD at its 4:3 place; 6, 10, 16, 25 and 30 are a small lit area in the dark, the same at 4:3 (16 compared) |
| 13 (location 201) | dust pass; specks stopped at the 4:3 edge, now drawn into both margins |
| 5 7 8 11 14 15 18 27 28 29 31 33 34 | the start stays in an event scene, no free roam within 240 s; not surveyed |
| 1 | not run (faults, issue 0052) |

## Dust repeats in the margins (2026-12-16)

The dust field wraps every 320 columns (`func_80090434` folds x into [0, 320]), so a speck one period over is the same
speck. Only near specks of the retail field reach the margins; the far part of a margin is where the neighbouring
period's far specks would project. `dustOverride` now also draws each speck's repeats one period to either side at
the speck's depth, with its trail moved by the same offset, and only where they land beside the retail columns: the
4:3 area keeps retail's packets, no state is read or written that the pass did not already, and at margin 0 nothing
extra runs. Together the near specks and the far repeats cover the margins evenly instead of thinning outward.

Shown (`start 13`, the entry event taken through its own Start skip (issue 0058), then free roam in location 200,
whose pass is the dust (`0x800F1DCA` = 3, 8 specks); two specks written to x 10 and 315 so a repeat must land in each
margin, one frame stepped, three shots 8 frames apart; hidden, unpaced, ires 0, fps60, sink 3840x2160,
`scratch/dustrep/`): at 16:9 two runs of the new build byte-identical, and against a build of the same tree without
the repeats every difference lies inside the 480-pixel margins, none in the 4:3 area
(`dust_repeats_off_on_right_g01_left_g02.png`). At 4:3 two runs of each build are byte-identical to each other and
to the other build (`dust43_compare.txt`; a third run that reached free roam one frame later through the probe's Start
timing was set aside). Before the placement, the room's own 8 specks at game time 7168 to 7244 had no repeat
in a margin (`multi_*`, identical), which is the thinning: margin specks came only from the few near ones.

## What remains

- The HUD (G003) stays at its 4:3 place.
- Tiled backdrop and scanlines: no state reaches them yet (above).
- These culls are screen-space draw decisions; none was found to feed gameplay.

## Resolution (2026-12-05)

`partial` is not an issue status. The BATTLE canvas widening, sky dome, flat backdrop, GIM cards and 4:3 hold landed
(`b9f1069`, `da5446a`, `3b61909`); the items under "What remains" are still open, so the issue stays open.

## Transcripts (2026-12-05)
The session logs hold no user report on this issue; the last work on it is the 2026-11-17 title pass recorded above
(cards `3b61909`, margin rain removed). Stays open.
