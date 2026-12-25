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
- **Motion blur** (`func_8007D734`): the last picture is drawn back scaled or turned, 320 columns wide. psxport carries only a 1:1 read of a
  displayed buffer into the margins, so `motion_blur` adds each margin as runs of rows that read it whole pixels away, in the margins
  alone. Seen 2026-12-26 in room 415's white dream (one white from edge to edge) and room 102's wings and turning light.
