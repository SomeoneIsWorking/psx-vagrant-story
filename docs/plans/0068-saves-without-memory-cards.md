---
id: 0068
title: Saves without memory cards
status: planned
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

1. The slot choice and `checking`: one step in each of the two card-selection routines, for TITLE and MENU7.
2. The unformatted card.
3. Wording of the texts that name a card or a slot.
4. The file list's order and marks, with G007's autosave slot.

## Step 1: no slot choice

`showSaveMenu` (state `handleInput` = 6) and `loadFileMenu` (state `handleInput` = 4) wait there for Cross on a slot. The
port presses it, through the routine's own branch.

- Backing out of the file list returns both routines to the slot choice (`initSlot1`, `displaySlot1`). Pressing Cross
  again there would reopen the list for good, so a return from the list presses Circle instead and leaves the menu;
  `showSaveMenu` then still asks `containerWarnDataLoss` when a container was not saved.
- `checking` is set by the two card-selection routines and stays up until the card answers. How many frames that is has
  to be measured before it is dropped.
- The slot rows also slide in and stay beside the list as its heading; they are hidden or reworded in step 3.

The routines are static in TITLE.PRG and in MENU7.PRG, so each has two addresses. They are not in the decomp's symbol
lists: read them from a Ghidra pass over both images (MENU7.PRG has no analysed project yet) or a decomp build's map.
