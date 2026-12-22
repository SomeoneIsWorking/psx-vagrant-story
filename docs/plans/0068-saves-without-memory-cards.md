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

## Order

1. The slot choice and `checking`: one step in each of the two card-selection routines, for TITLE and MENU7.
2. The unformatted card.
3. Wording of the texts that name a card or a slot.
4. The file list's order and marks, with G007's autosave slot.
