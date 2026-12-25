---
id: 0076
title: The game stopped at the credits
status: resolved
created: 2026-12-26
updated: 2026-12-26
---

# 0076 — The game stopped at the credits

After the last boss the program ended when the credits should start. Two causes, one after the other:

- `ENDING/ENDING.PRG` was the one overlay on the disc the plugin catalogue did not hold, so its load was refused. `gen_plugin_catalog.py` lists it now.
- Starting the credits' music waits `VSync(3)` inside `_processCdQueue`, whose override ran the original for one turn only.
  `_processCdQueue` and `vs_main_diskLoadFile` now resume across the wait.

Seen 2026-12-26 with the new `ending` debug command: all credits with their pictures, then the clear-data save screen.
