---
id: 0066
title: Mouse camera
status: planned
created: 2026-12-22
updated: 2026-12-22
---

# 0066 — Mouse camera

Report 20261218-214156: a game with a right-stick camera should let the mouse turn the camera too. Here that is the
follow camera and free look, through the same angles `game/camera/stick_camera.*` writes. Reading the mouse (motion
per logic frame, capture and release, sensitivity, inversion) belongs to one psxport input owner that Spyro and C-12
use as well.
