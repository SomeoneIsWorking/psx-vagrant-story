---
id: 0078
title: A full scene could run past the packet buffer
status: resolved
created: 2026-12-26
updated: 2026-12-26
---

# 0078 — A full scene could run past the packet buffer

BATTLE builds a frame's packets in `vs_main_prims` (0x20000 bytes) and never tests its end; 16:9 draws more of a room.
`battle_packets::makeRoom` hands the packets to the host (psxport plan 0305) before the model pass and before each model in it, once less
than half is free.

Tested once with the hand-over forced at 0x1000 bytes: 20 rooms drew the same pictures, no "never entered node". Those rooms fill at most
0xB4A8 bytes. The room itself and what follows the last model are not split.
