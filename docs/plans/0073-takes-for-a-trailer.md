---
id: 0073
title: Takes for a trailer
status: in-progress
created: 2026-12-25
updated: 2026-12-25
---

# 0073 — Takes for a trailer

The Vagrant Story part of psxport plan 0294: the takes only. Music, cut, captions, end card and upload are psxport's.

## State (2026-12-25)

**No take is filmed and `tools/trailer.py` is not written.** The work stopped for a restart of the PC while the first scouting run still
waited in the Ally's queue. The product is built there (`~/agents/psx/psx-vagrant-story`, from e4bb467).

## What the takes may show

From the notes of v0.4.0, the current release, and the code. All are missing:

| take | what | in the port |
|---|---|---|
| wide, wide-4x3 | a room, 16:9 against 4:3 (`aspect` 1 and 0) | `game/render/battle_*` |
| fight, fight-4x3 | the same in a fight | the same |
| fps-60, fps-30 | a run with the camera moving (`fps60` 1 and 0) | `game/frame/draw_replay.*`; the game runs at 30 or 15 |
| sharp, sharp-native | a near face or figure (`setires` 0 and 1) | psxport |
| camera | the right stick round Ashley | `game/camera/stick_camera.*` |
| title | Options on the title menu | `game/ui/options_menu.*` |
| menu | Tab, Options, Controls, a key changed | the same, `game/input/controls.*` |
| touch | stick, sword, jump, a drag for the camera | `game/input/controls.*` |
| quick | F5, a loss, F9 | psxport plan 0288 |
| speed-3x | the key left of 1 (`key 53`) | psxport |
| end | a calm room, 420 pictures | |

- **Not a claim:** a Continue of the port's own. The title's Continue is the original's; there is no autosave (README, Known problems).
- **Not tried by anyone yet:** a quick save in a fight, a battle ability in a fight. Look at both before a take uses them.

## Facts for the script

Read from the code and the decomp. Nothing here has been run for the trailer yet.

- `start N`, sent before the title menu opens, begins a new game at save point N; `warp save point N` (0 to 34) goes on from there. `start prologue`
  is the opening, for near faces. A warp waits for free roam: `0x800F196C` is 1 and `0x800F1A48` is 0.
- **Music.** The game has no volume option. `w32 800378E4 FFFFFFFF` (`g_Sound_MutedMusicChannelMask`) should silence the music's channels and
  leave the effects; write it before a moment is saved, so that the state holds it. To be heard first.
- `aspect` and `fps60` are read when a run starts, `setires` at once. Control ports 6200 to 6209.
- Traps other titles met: a state loaded while a warp is pending is carried off by it; touch buttons come only with the first touch, so tap twice
  before the take and give it a run of its own; a menu that is open holds the game, so waiting for pictures ends in an error.
- Save points 5 and 18 open a box on arrival that waits for a button.

## Next step

1. Start a scouting session on the Ally (`scratch/film/scout/` on the Fedora PC: `scout.py` runs there and takes Python from `go`; `sheet` and
   `strip` make contact sheets) and take a picture at each of the 35 save points.
2. Find a fight: a room beside a save point, or the wine cellar's two guards after the opening.
3. Write `tools/trailer.py` after psx-crash's and film the table above.
