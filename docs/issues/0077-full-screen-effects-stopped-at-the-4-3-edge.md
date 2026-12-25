---
id: 0077
title: Full-screen effects stop at the 4:3 edge
status: resolved
created: 2026-12-26
updated: 2026-12-26
---

# 0077 — Full-screen effects stop at the 4:3 edge

- **Vision ring** (SCREFF2 `0x800F9FB8`, the white edge around visions, rooms 164, 173, 200): its corners stood at the 4:3 picture's.
  `vision_ring` moves them to the wide picture's and adds the two sides. Seen 2026-12-26 in rooms 164 and 173.
- **Left:** the motion blur `func_8007D734` draws the last picture back slightly larger, 320 columns wide. In room 415's white dream a box
  of 0xF5 grey stands in 0xFF white, and in room 102's wings the sides are brighter than the middle. A scaled read of a displayed buffer has no
  margins on psxport's canvas; only a 1:1 one has.
