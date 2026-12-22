---
id: 0070
title: The 20261218-213958 draft names a crash (none happened)
status: wontfix
created: 2026-12-22
updated: 2026-12-22
---

# 0070 — The 20261218-213958 draft names a crash (none happened)

`20261218-213958.draft` (build 6d6901d, psxport 1fb80e71) said "Written when the run crashed". That text is written when
a session starts, so that a crash only has to add its files and rename the folder (psxport `CrashReport::arm`).

- The folder held the start's files only: README.md, report.json, settings.ini and memcard.mcr. The backtrace, log and pad
  recording that the crash handler adds were not there, and the folder still had its `.draft` name.
- The six reports 214029 to 214410 come from the same session, up to four minutes later.
- The host's journal has the session from 00:39:55 to 00:44:24 local time: the player ended remote play and openSU
  closed the game. No core dump of `vagrant_port` is listed.

The draft stayed because the game was stopped without time to remove it. The next start of the game removes such a
folder, and that has happened: it is gone since 2026-12-22 14:35.
