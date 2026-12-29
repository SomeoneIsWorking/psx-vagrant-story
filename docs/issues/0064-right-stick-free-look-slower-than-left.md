---
id: 0064
title: Right-stick free look slower than the left stick
status: resolved
created: 2026-12-16
---

# 0064 — Right-stick free look slower than the left stick

User, 2026-12-16 (Fedora): "RS is very slow compared to LS in first person". Free look (`func_8006EC7C`) turns 32 a
frame on the D-pad, which the left stick drives; the right stick was scaled to the guest's analog top speed, 21 a
frame at full travel. `firstPersonLookOverride` now scales the right stick to the D-pad's 32 (`kLookPadSpeed`).
