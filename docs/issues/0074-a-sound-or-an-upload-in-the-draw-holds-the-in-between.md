---
id: 0074
title: A sound or an upload in the draw holds the in-between
status: resolved
created: 2026-12-25
updated: 2026-12-25
---

# 0074 — A sound or an upload in the draw holds the in-between

At 60 fps the picture hitched at each of Ashley's footsteps, about three times a second, and all through a fight with a glowing figure.

**Cause.** The game starts some sounds and picture uploads inside the draw tail that an in-between runs again. The replay stopped at the
device there and the interval was shown as drawn:

- the sound driver at `0x80018C30` begins with DisableEvent. The tail reaches it through the four calls `0x8001217C` and `0x800121F0` (start an
  effect), `0x80012288` (stop) and `0x8001264C` (volume);
- LoadImage (`0x800288FC`) waits for the GPU's DMA. The most frequent caller is `func_800AB788`, the colours of a glowing model at each tick.

**Fix.** The real frame does this work and an in-between skips it, as it already did for the texture animation: the five calls have an owner that
runs the original (`DrawReplay::installResident`), and `kAppliedSteps` (`game/frame/draw_section.cpp`) names them.

- **Nothing in the draw reads what they leave** (read in the disassembly): the four sound calls write the command's words at `0x800378C0` and
  the driver's own state. Their callers are all in the resident program and drop the result. BATTLE's callers of LoadImage drop its queue length.
- **An upload shows in the in-between before it**, because the texture is already the new one. For a glow that is one 60th of a second early, and
  nothing of it shows on the contact sheets; it was not measured.

**Checked** on the Ally, 960x540, 16:9:

| | before | after |
|---|---|---|
| refused intervals in a fight at save point 19 | 218 of 874 | 0 of 334 |
| picture movement at three steps in the hall (save point 33), in pixels | 6.8 then 0, 7.0 then 0, 6.5 then 0 | about 3 and 3 at each |

In the captured sound of the same run, 19 sounds begin before and 19 after, 18 of them at the same picture, so a step sounds once. The fight's
contact sheet shows the same blows, effects and chains.
