---
id: 0075
title: The picture jumps to 4:3 before Game Over
status: resolved
created: 2026-12-25
updated: 2026-12-26
---

# 0075 — The picture jumps to 4:3 before Game Over

With 16:9 on, Ashley dies, and while the room and the gauges still stand on the screen and fade, the picture becomes 4:3 with black
sides. The words "Game Over" come in after that.

- **Seen** in a fight at save point 19 with 40 HP (trailer moment `loss`, plan 0073): the blow lands about picture 98, the last wide picture is
  between 238 and 252, and the words are readable from 266.
- **Cause:** the Game Over screen is menu 7, so `battle_menu::screenShown` was true from its first picture, while its card (GIM draw mode 1)
  still mixes with the room. That mix fades the last picture's 320 columns only, so the margins also kept the undimmed room.
- **Fix:** the picture stays wide while the room is drawn or a card still mixes (`battle_cards::crossfading`), and the margins darken
  with the middle (`fadeRoomOverride` at `0x800CC128` and `0x800CC600`).
- **Seen** 2026-12-26: wide with the gauges until the room is gone, then the words alone; Continue and Title both work.
