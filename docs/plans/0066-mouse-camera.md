---
id: 0066
title: Mouse camera
status: done
created: 2026-12-22
updated: 2026-12-22
---

# 0066 — Mouse camera

Report 20261218-214156: a game with a right-stick camera should let the mouse turn the camera too. Here that is the
follow camera and free look, through the same angles `game/camera/stick_camera.*` writes. Reading the mouse
(motion per pad frame, capture and release, sensitivity, inversion) is psxport's, shared with Spyro and C-12: psxport
plan 0241.

One count is one angle step at 100% sensitivity. The mouse works with the right-stick setting off, and is dropped while
the game locks the camera (an attack, an event), as the stick is.

Shown on the follow camera from the report's state with injected motion (2026-12-22): the camera turned by exactly the
counts sent on both axes, half at 50%, flipped when inverted, not at all in the menu or with the setting off. Free look
uses the same amounts and was not run, nor was a real mouse in a shown window.
