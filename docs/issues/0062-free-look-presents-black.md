---
id: 0062
title: Free look and its transitions present black, and Ashley is not drawn after `start 3`
status: open
symptom: Start or R3 in free roam enters free look (`battleLoopState` 7); every present from the entry transition to the end of the exit transition is black
tags: S013,battle,camera
created: 2026-12-15
---

Observed on main and with the right-stick camera off, byte-identical between the two (2026-12-15,
`scratch/rscam/drive.py`: `start 3`, `warp save point 3`, free roam, R3 down 8 fields, ires 0, fps60, sink 3840x2160,
hidden, unpaced). The guest state is right: `battleLoopState` 7, `cameraMode` 1, and `firstPersonLook` `0x8006EC7C`
turns yaw and pitch. The pictures are black from `cameraMode` 0 (entry, `func_80074580`) through 1 to 2 (exit,
`func_80074744`); the follow camera's picture comes back when `battleLoopState` returns to 1. In the same runs Ashley
is not drawn in free roam at save point 3, and Circle does not draw her weapon (`vs_battle_characterState` +0x20 stays 0).

Expected: free look shows the room from Ashley's eyes, as retail.

Leads: entry and exit step `vs_main_projectionDistance` (`0x8005E248`) past 272 (`func_80074580`/`func_80074744`
branch on it) and set `renderAllGeometry`/`firstPersonRendering`; the camera sits at Ashley's position less 180 in y.
A hidden actor 0 (issue 0055) may be the common cause of both symptoms.
