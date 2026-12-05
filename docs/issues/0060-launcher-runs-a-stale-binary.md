---
id: 0060
title: The launcher runs a stale binary
status: resolved
created: 2026-12-05
---

# 0060 — The launcher runs a stale binary

`tools/run.py` launched `build/player/vagrant_port` while the player build writes `build/player/bin/vagrant_port`, so
`./run.sh` built a fresh binary and then ran one from the old layout (dated 2026-11-13). Found while tracing the same
fault in CTR (issue 0047) and C-12 (issue 0014), from the user's 2026-12-05 report that those showed no widening or
interpolation.

## Resolution

psxport's `port.launcher.build_product` returns the program it built and the launcher passes it to `exec_product`;
with `PSXPORT_RUN_BUILT=1` it resolves `build/player/bin/vagrant_port`.
