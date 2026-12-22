---
id: 0068
title: Saves without memory cards
status: in-progress
created: 2026-12-22
updated: 2026-12-22
---

# 0068 — Saves without memory cards

Asked for 2026-12-22. The rules are psxport plan 0245: the port should feel like a PC game. The card file and its
format stay, loads of existing saves keep working, and saving by hand at a save point stays. Autosave and Continue are
G007.

## What the title can show

Read from the decomp: `src/MENU/*.h` holds the shared file menu, built into TITLE.PRG and MENU7.PRG. Texts are
the entries of `MENU/MCMAN.BIN`. Not yet seen in the port one by one.

| screen | reached from | owner | becomes |
|---|---|---|---|
| Card check before the title menu | boot, no text | `saveFileExists` (native: `game/save/title_save_check.*`) | kept, silent |
| Slot 1 / slot 2 (`selectSlot`) | every save and load | `showSaveMenu`, `loadFileMenu` | answered: the card that holds the saves |
| `checking` | after the slot | `selectSaveMemoryCard`, `selectLoadMemoryCard` | not shown |
| `insertError` | a card that does not answer | the same two, and the save path | a real failure, in words about the save |
| `formatPrompt`, `formatting`, `formatted`, `formatFailed`, `formatCancelled` | saving to an unformatted card | `promptFormat` from `showSaveFilesMenu` | answered yes, silent; a failure is "could not save" |
| `cardFull` | no free slot and no save | `selectSaveMemoryCard` | a real failure, "no room left" |
| `noData`, `emptyCard` | load with no save | `selectLoadMemoryCard`, `showSaveMenu` | "no saved games" |
| File list (`selectFile`, `inUse`, `empty`, `new`) | save and load | `showSaveFilesMenu`, `showLoadFilesMenu` | newest first, with place and time, autosaves marked |
| `overwritePrompt` | saving over a file | `promptOverwrite` | kept |
| `saving`, `loading`, `saved`, `loaded` | file work; the last two hold up to 150 frames or a button | the two file lists | shown while it works, without the hold |
| `saveFailed`, `loadfailed`, `fileCorruptDescription` | failures | the two file lists | kept, in words about the save |
| `containerWarn` | saving when the current save with the container's contents cannot be found | `showSaveMenu` | kept: it guards real data |
| `containerWarnDataLoss` | leaving a container without saving | `showSaveMenu` | kept: it guards real data |
| `savePrompt` | leaving the save after the ending | `gameSaveScreen` | kept |
| `saveDisabled` | the Data menu away from a save point | MENU7 | kept |

The file menu is entered from the title's Continue, the pause menu's Data page (save and load), the container, game over,
and the save after the ending.

psxport has one card and answers both ports with it, always present (`runtime/psx/platform/memcard.cpp`: `card_info`,
the directory scan). Slot 1 and slot 2 list the same files, so the slot is always answered with 1, and by that reading
`insertError` and the format texts cannot come up. Neither has been looked for in a run.

## Order

1. The slot choice, for TITLE and MENU7: built (`game/save/card_slot_answer.*`).
2. The unformatted card: nothing to build. psxport formats a blank card file when it opens it (`Memcard::init`), so
   `promptFormat` is never asked for. From the code, not from a run; its texts keep the game's words.
3. Wording: built (`game/save/save_menu_texts.*`).
4. The file list's order and marks, with G007's autosave slot, and the 150 frames `saved` and `loaded` hold.

## Steps 1 and 3

`showSaveMenu` (state `handleInput` = 6) and `loadFileMenu` (state `handleInput` = 4) wait there for a button on a slot.
The port presses confirm for that one call. When the player backs out of the file list both routines go back to the slot
rows (`initSlot1`, `displaySlot1`); the port sets `handleInput` there and presses cancel, so the menu closes by its own
branch and `showSaveMenu` still asks `containerWarnDataLoss` when a container was not saved.

The routines are static, so TITLE.PRG and MENU7.PRG each have their own copy; the addresses are in the decomp's
`symbol_addrs_findings.txt` of both images. Packing a save takes longer than one field, so the original body runs over as
many turns as it needs.

The texts are rewritten in the loaded `MENU/MCMAN.BIN` table each time a menu opens, each inside its own room. Slot 1's row
is the heading over the list, "SAVED GAMES"; slot 2's row stays off the screen.

Seen on the Ally (2026-12-22), from save point 3 with an empty card: Save opens the list without a question, a save is
written, backing out of the save list and of the load list returns to the Data page, and the Data page's Load and the
title's Continue both open the list and load that save into the game. Not reached: the container's save, the save after the ending, game over's load, and
the failure texts.
