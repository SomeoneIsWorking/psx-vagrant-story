---
id: 0079
title: An event's zoom moved only every second picture
status: resolved
created: 2026-12-26
updated: 2026-12-26
---

# 0079 — An event's zoom moved only every second picture

With 60 fps on, cutscenes that zoom (room 215) moved their characters in every picture and the room only in every second one.

- **Cause:** the zoom changes the projection distance alone; the replay of the draw tail blended the camera and the models, not the GTE's H.
- **Fix:** `DrawReplay::blendZoom` blends H in the replay. `vs_main_projectionDistance`, which battle code reads, is not touched.
- **Seen** 2026-12-26 in room 215: the whole picture moves in every picture.
- **Left:** a zoom of one unit or a camera step of one unit per frame has no half in the game's whole numbers (rooms 203, 219).
