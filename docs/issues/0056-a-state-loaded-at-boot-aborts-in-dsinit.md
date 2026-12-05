---
id: 0056
title: A state loaded at boot aborts in DsInit
status: open
created: 2026-11-14
updated: 2026-12-05
---

# 0056 — A state loaded at boot aborts in DsInit

Status (at filing): open (2026-11-14). Owner: `game/cd/libds_field.cpp:LibDsField` and the boot's state load.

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
