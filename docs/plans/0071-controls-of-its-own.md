---
id: 0071
title: Controls of its own for keyboard and mouse, controller and touch
status: done
created: 2026-12-24
updated: 2026-12-24
---

# 0071 — Controls of its own

psxport plan 0282, for Vagrant Story. `docs/controls.md` is the page: what the player does, the keys, buttons and touch controls that follow, and why. The
layouts are `game/input/controls.*`, handed over by `Runtime::keyLayout` and `Runtime::touchLayout`.

## Checked, 2026-12-24

Hidden runs with injected input: walking, the camera with Q, E, the mouse and the wheel, the command list with Tab, Enter, Backspace and the right
button, the quick menu with Left Ctrl, drawing the weapon, the sphere, putting the weapon away, jumping, first person, and on touch the stick, Menu, back and
the look drag. Not tried: an ability in a fight, a scene skipped with V, a real mouse, a phone.

While the touch controls show, HP, MP and RISK stay in the corner, the body figure keeps its 4:3 place and the small map stands beside it
(`game/render/battle_hud.cpp`); seen at 20:9 in play, with the weapon drawn, the sphere and the command list open, not in a fight. The camera turns
by a drag, never by buttons (the user, 2026-12-24).
