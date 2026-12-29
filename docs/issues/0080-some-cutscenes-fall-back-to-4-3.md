---
id: "0080"
title: "Some cutscenes fall back to 4:3"
status: resolved
symptom: "in widescreen a few cutscenes are drawn in the 4:3 middle only"
state_items: []
tags: [widescreen,cutscenes,user-report]
created: 2026-12-29
updated: 2026-12-29
---

A Quiver review, passed on by the user on 2026-12-29; it names no scene.

Cause: the prologue's story scenes are wide, but its staff-credit cards are 4:3 pictures on a black background, and the port
held the whole screen at 4:3 while one was up, the scenes under its torn-edge wipes included. Fix (`game/render/battle_cards.cpp`): a card
with a background colour carries that colour over the margins, and its wipe crosses the whole canvas. Only a card whose
picture fills the screen with no background of its own still holds 4:3. Films stay 4:3 (the user's word).
