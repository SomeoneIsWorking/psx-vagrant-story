---
id: 0063
title: No audio in game
status: resolved
created: 2026-12-16
---

# 0063 — No audio in game

User, 2026-12-16 (Fedora): "vagrant has no audio ingame". The title screen played sound; free roam was silent
(SPU capture, `PSXPORT_WAV`, from `scratch/stateload/free.state`: peak 0 over 900 frames; no key-on or main volume
write in 300).

Cause: the sound driver `Sound_MainLoop` runs from root counter 2's event (rood-reverse `25AC.c` `Sound_Start`:
`SetRCnt(RCntCNT2, 0x44E8, RCntMdINTR)` and `OpenEvent(RCntCNT2, EvSpINT, EvMdINTR, Sound_MainLoop)`, 240 Hz), and
nothing raised counter 2's interrupt, so the sequencer never ticked.

Fix: psxport `Timing::takeRootCounter2Interrupts` counts the counter's target hits on the emulated clock, and
`FrameDriver::stepFrame` delivers them as the guest's event, each field its share before that field's audio. Same
capture after: peak 12226, sound in every tenth of the run.
