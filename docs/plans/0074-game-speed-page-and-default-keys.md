---
id: 0074
title: The Game speed page and default keys of psxport plan 0310
status: planned
created: 2026-12-27
updated: 2026-12-27
---

# 0074 - The Game speed page and default keys of psxport plan 0310

Every other title has these. The game has no plain pause, so Esc opens the port's menu here, as it does now.

## Steps

1. **Game speed** gets a page of its own under Gameplay; its two rows leave Controls, the key's row stays. The other titles' `assets/menu/menu.rml` show the
   change (psx-c12 cf2cb0a).
2. **Default keys** (`game/input/controls.cpp`): I leaves Menu, K leaves Open, Push, and L leaves Attack. J becomes the attack for play without
   a mouse and leaves Jump. Tab, F, Space, the left mouse button, Enter and Backspace stay.
3. **Skipping**: a scene Start skips says so (`GameRuntime::skippable`), so Esc, Enter, Space and the pad's A and B skip it and the corner names the
   key. Read first where Start skips, since it is First Person in play.
4. `docs/controls.md`, the README's keys and `docs/project-state.md`, then psxport plan 0310 is done.

## Work of another session in the checkout

The main checkout holds uncommitted work on walking by the stick, of a session that returns on 2026-12-29: `CMakeLists.txt`,
`game/execution/native_owners.cpp`, `game/input/pad_facts.h`, `game/runtime/session.h` and the new `game/input/stick_walk.*`. Work on this plan goes in a
worktree from origin/main and leaves those files alone where it can.
