---
id: 0073
title: Takes for a trailer
status: done
created: 2026-12-25
updated: 2026-12-25
---

# 0073 — Takes for a trailer

The Vagrant Story part of psxport plan 0294: the takes only. Music, cut, captions, end card and upload are psxport's.

## State (2026-12-25)

**All takes are filmed at 1920x1080** by `tools/trailer.py`, on the Ally, and lie in `scratch/film/takes/` on the Fedora PC (not in git).
They are looked at on contact sheets, and the moving ones measured with psxport's `tools/port/film_motion.py`: even steps, no held pictures.

They show the port after v0.4.0: issue 0074 and psxport's issues 0296 and 0207 are fixed in them. So the release comes before the trailer.

## The takes

60 pictures a second. The music is silent and the effects are kept, but the title menu has its own music.

| take | pictures | shows |
|---|---|---|
| wide, wide-4x3 | 0-375 | the camera over the roofs of the town, 16:9 against 4:3; from 390 a knight |
| hall, hall-4x3 | 0-260 | Ashley runs a round in the hall |
| fight, fight-4x3 | 20-500 | the sphere and the choice of a limb (20-100), the blow (155), then chained abilities at 235 and 315; "Numbness" from 440 |
| fps-60, fps-30 | 50-220 | the round with the camera turning, 60 against 30 |
| sharp, sharp-native | 0-205 | a knight near the camera, Auto resolution against the original's |
| camera | 144-420 | the right stick turns the camera round Ashley; before 144 the black outside of the courtyard is in the picture |
| tower | 0-205 | Ashley under the clock tower, against the sky, with its bell; still from about 120 |
| quick | 0-490 | F5 (4), a blow (100), F9 (235), the same blow answered with a defense ability (325) |
| speed-3x | 0-240 | three rounds of the hall at 3 times the speed |
| touch | 0-420 | stick, a drag for the camera (76-166), jump (186), stick, sword (330) |
| menu | 0-800 | Tab (10), Options (190), Picture (270-390), Controls (480), Jump set to G (700) |
| title | 0-420 | the title menu, Options opens at 135 |
| end | 0-420 | a calm room with torches; it has no sound of its own |

**Not a claim:** a Continue of the port's own. The title's Continue is the original's; there is no autosave (README, Known problems).

## Facts for the script

- `start N`, sent before the title menu opens, begins a new game at save point N; `warp save point N` (0 to 34) goes on from there. A warp waits for
  free roam: `0x800F196C` is 1 and `0x800F1A48` is 0. Save points 5 and 18 open a box that waits for a button; 7 begins a scene.
- `w32 800378E4 FFFFFFFF` (`g_Sound_MutedMusicChannelMask`) silences the music and leaves the effects. A state keeps it.
- A quick save in a fight and the battle abilities work.
- A game frame is two pictures. Presses at pictures of mixed parity land a game frame earlier or later from film to film, which breaks a chain; the
  script puts them all at even pictures. The game's random number moves on once in a game frame, so a take that begins a frame later may miss or
  show other words: the script compares that number at the end of a pair, and films a fight again without three chains or with a miss.
- `speed-3x` shows 90 game frames a second in 60 pictures, so its steps are one and two frames in turn. The player sees the same.
- The states in `scratch/film/states` belong to the build that made them; `--fresh` makes them again. Look at the fight and `quick` after that:
  their presses fit the states of these takes.
- Traps other titles met: a state loaded while a warp is pending is carried off by it; touch buttons come only with the first touch; a menu that is
  open holds the game, so waiting for pictures ends in an error.
- Game Over jumps to 4:3 (issue 0075), so no take goes that far.

## After this

The port is released first; then psxport's plan 0294 cuts the trailer from these takes.

`tools/trailer.py` steered the player by scripted button presses and was removed on 2026-12-30: nothing simulates a press (psxport issue
0326). The next takes come from the title's own demos and from commands. What follows is how the first ones were made.
