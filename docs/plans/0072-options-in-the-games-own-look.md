---
id: 0072
title: One Options menu in the game's own look
status: done
created: 2026-12-24
updated: 2026-12-24
---
# One Options menu in the game's own look

The user, 2026-12-24: the plain grey menu does not ship; each game gets a menu of its own (psxport plan 0281).

- The port's menu (`assets/menu`) takes the look of the pause menu: dark blue bars that brighten to the right, a green bar for the open
  page, wide white capitals (Michroma), the rows in M PLUS 1 Code, an orange arrow at the chosen row, and "INFORMATION" with a line
  about it at the bottom. Both fonts are OFL; the second is cut to its Latin letters, with an arrow added. Nothing in it is from the disc.
- `Options` in the pause menu's command list opens it, and so does Esc anywhere. The list waits behind it.
- The title menu's four words keep their places. Vibration becomes Options: the word is the port's own drawing
  (`tools/gen_title_options_word.py`, from EB Garamond, OFL), put over the disc's in VRAM. Sound opens the menu on its Sound page. The
  title does not leave for its demo while the menu is open.
- The game's own options are rows of it, kept in the settings file and given to the game whatever a save holds (`game/title/game_options.*`): small map,
  ability timing, weapon and armor changes, menu memory, item information, timed puzzles, speakers. The game keeps its timed
  puzzles as they are while one is being solved, and so does the port.
- Left out: VIBRATION, because the port drives no motor yet. The game has no volume options.
- Saves holds the quick saves (F5, F9; psxport plan 0288), and Controls how fast Speed Up goes.

Checked at 1920x1080, 2026-12-24: every page, and the menu from the title, from the pause list and from Esc in play; the small map turned off leaves the
field, and Mono reaches the game. Of the other options of the game only the row was seen, not its effect in play.

Quick saves, the same day: saved and loaded in play, from another place (`warp 7`), after a fresh start of the program, with the command list
open and on the title; each went on playing. "Undo quick load" went back to the moment before. Speed Up ran 270 frames in the time of 90. Not tried: in a fight, in a scene and "Load older quick save".
