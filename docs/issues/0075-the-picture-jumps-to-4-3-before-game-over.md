---
id: 0075
title: The picture jumps to 4:3 before Game Over
status: open
created: 2026-12-25
updated: 2026-12-25
---

# 0075 — The picture jumps to 4:3 before Game Over

With 16:9 on, Ashley dies, and while the room and the gauges still stand on the screen and fade, the picture becomes 4:3 with black
sides. The words "Game Over" come in after that.

- **Seen** in a fight at save point 19 with 40 HP (trailer moment `loss`, plan 0073): the blow lands about picture 98, the last wide picture is
  between 238 and 252, and the words are readable from 266.
- **Probable cause, not checked in a run:** `AspectPolicy::presentationAspect` (`game/runtime/runtime.cpp`) gives 4:3 as soon as
  `battle_menu::screenShown` or `battle_cards::opaqueCardShown` is true, and Game Over counts as one of them before its own picture covers the room.
- **Wanted:** wide until the room is gone, then 4:3 for the Game Over picture.
