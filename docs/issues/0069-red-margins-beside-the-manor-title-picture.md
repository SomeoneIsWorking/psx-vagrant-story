---
id: 0069
title: Dark red margins beside the manor's title picture
status: resolved
created: 2026-12-22
updated: 2026-12-23
---

# 0069 — Dark red margins beside the manor's title picture

At 16:9, the prologue's picture "Duke Bardorba's manor, Graylands 2:32 A.M." is 320 pixels wide and the margins beside it
showed a dark red gradient over the upper half of the screen. v0.3.0 has it.

## Cause

The picture is a BATTLE GIM card (id 13) drawn over the room's sky dome, which `game/render/battle_sky.cpp` widens over
the margins. `AspectPolicy` holds 4:3 while an opaque card is up, but `opaqueCardShown` took a card for opaque only by its
background colour. This card has none: its 5 x 16 tiles of 64x15 cover the 320x240 screen by themselves.

## Fix

`opaqueCardShown` (`game/render/battle_cards.cpp`) also takes a card whose picture reaches all four screen edges with no
open tile. A smaller card without a background colour, such as this picture's caption, still leaves the canvas at 16:9.

## Proof

`start prologue`, stepped, a picture every 13 frames, psxport 9d1d9cc2, 1280x720 (2026-12-22). The highest red in the
margins was 41 in all 15 pictures of the card from frame 859 to 1041 before the fix, and is 0 after it. The scene that
follows fills the screen as before.
