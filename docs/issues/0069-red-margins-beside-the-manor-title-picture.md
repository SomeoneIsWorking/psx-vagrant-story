---
id: 0069
title: Dark red margins beside the manor's title picture
status: open
created: 2026-12-22
updated: 2026-12-22
---

# 0069 — Dark red margins beside the manor's title picture

At 16:9, the prologue's picture "Duke Bardorba's manor, Graylands 2:32 A.M." is 320 pixels wide and the margins beside it
show a dark red gradient over the upper half of the screen, up to (33, 0, 0) at the top. The rest of the prologue fills
the screen.

Seen in two runs on 2026-12-22 (title a5b07d8's code, psxport checkout with uncommitted work), 1280x720. Whether v0.3.0
shows it was not checked. To see it: `start prologue`, then about frame 950.

Not traced. First guess to check: the room's flat backdrop, which `installBattleSky` widens over the margins, shows beside
a picture that `battle_cards` does not take for a card, so the aspect is not held at 4:3.
