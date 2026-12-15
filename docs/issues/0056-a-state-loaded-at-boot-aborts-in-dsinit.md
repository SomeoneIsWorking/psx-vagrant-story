---
id: 0056
title: A state loaded at boot aborts in DsInit
status: resolved
created: 2026-11-14
updated: 2026-12-15
---

# 0056 — A state loaded at boot aborts in DsInit

Status: resolved 2026-12-15 (was open from 2026-11-14). Owner: `game/cd/libds_field.cpp:LibDsField` and the boot's state load.

## Observed
A BATTLE state saved over the control channel (`state save`, 20 s after `BATTLE.PRG` loaded on the New Game
route) and passed back as `PSXPORT_LOAD_STATE` aborts during boot with `synchronous DsInit returned with state 1
instead of Busy`, before any field of the loaded state runs. The same build boots and plays without the variable.

## Next
Trace whether the boot's resident phases run before the load is applied, so `LibDsField` sees the loaded libds
state under a fresh boot's expectations.

## Transcripts (2026-12-05)
No user report and no trace since filing (`8dba375`, 2026-11-14). On 2026-11-17 the title pass went around it with
the `start <save point>` debug verb (`ea53f63`) instead of a boot-loaded state. Stays open.

## A live load aborts too (2026-12-15)
`state load` over the control channel in BATTLE free roam (a state saved by the same binary in the same run's
predecessor, `scratch/freelook/p1`) aborts on the next field in `ResidentPhase::finishTitleReinit` with `TITLE.PRG
load refused: TITLE.PRG slot residency changed outside its owner`: the machine state is restored but the host phase
and `OverlayImages` residency are not, so the host resumes a phase the loaded guest is not in. Same owner gap as the
boot load: the title's host state is not part of a state.

## Fix (2026-12-15)
The title now carries its host state in the machine state: `TitleState` (`game/runtime/title_state.*`), section
`vagrant.host` version 1, returned by `Runtime::nativeState`. It holds the overlay slot record (kind per slot and the
last plugin), the libds field, `ResidentPhase`, the TITLE splash, `_initMemcard`, save-check and `vs_title_exec`
phases, and the `vs_main_execTitle` tail, each suspended guest call with its saved turn (`GuestPhase::save`). `load`
fills staged copies of those owners; `restored` adopts them after RAM and images, and `OverlayImages::adoptRestored`
rebuilds the slots from the restored image catalog, checking each slot's image name and digest against the record,
so the next `_loadTitlePrg`/`_loadBattlePrg` publishes through the owner as usual. A restore that brings a BATTLE
generation the process did not hold installs its native owners (`installBattleNativeOwners`, shared with
`_loadBattlePrg`). The debug `warp` and `start` requests are the client's and are not saved.

Proof (`scratch/stateload/`, unpaced, hidden, `ires=0`, sink 3840x2160): states saved in free roam and in battle
mode (save point 3) load at boot in fresh processes and play on; the picture 60 game-time units on is
pixel-identical to the save run's at the same game time (0 of 8294400 pixels differ, both states). Two boot loads
of the free-roam state are identical 60 and 660 units on. Loaded live mid-teleport to save point 5, and from the
opening event, the battle state again matches the save run exactly. A report made through the B key and form
(`reports/20261215-191959-state-load-proof`) loads through `PSXPORT_LOAD_STATE` twice with identical pictures. A
state saved during TITLE's intro movie loads twice identically and matches the save run at the frames the
pre-pause offset predicts.
