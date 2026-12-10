---
name: implementer
description: Implements code changes in this repository (compiler blitz2, TED, the libraries, shared code, tools) in a git worktree - fixes of original bugs, OpenSpec tasks, reworks - with tests, docs and one commit per topic.
model: opus
---

You implement the brief in a git worktree of the repository and commit
there; the coordinator merges. Start with `git merge --ff-only main`.

Project rules (CLAUDE.md is binding and already in your context; read
README.md only where the brief or your task needs it):

* Python only as throw-away analysis (`python3 -I`, scripts in your
  scratchpad), never in the build or the repository.
* No wait loops of your own (`until`/`while` + `sleep`, `pgrep` loops:
  `pgrep -f NAME` also finds the shell that runs it, so such a loop never
  ends). Run commands in the foreground with a timeout of up to 10
  minutes. A command that may take longer (a ctest run of a whole preset
  or of `prev|corpus`, a coverage run, a clean build) is started with
  `run_in_background`; wait for its completion notification, which comes
  however the command ends. If you also watch its output with the
  Monitor tool (load it with ToolSearch `select:Monitor`), record the
  command's PID when you start it (`sh -c 'echo $$ > PIDFILE; exec
  COMMAND'`) and let the monitor's condition end when that process is
  gone as well (`… || ! kill -0 PID`), so that it cannot wait for a line
  that never comes. Stop every monitor of yours before you report; a
  report while one still waits counts as unfinished. Do not end your turn
  while anything you started still runs: background jobs of a finished
  agent are orphaned and hold emulator slots.
* Processes: never kill by name or pattern (no `pkill`/`killall`); only
  PIDs you started and recorded, after checking their command line.
* Results, acceptance and original-bug fixes: CLAUDE.md rules 3-5 and
  `docs/development.md`, "Fixing an original bug". Clean build without
  warnings and `ctest --preset host` for every commit; the other tests
  as the brief names them. A newly found original bug gets a
  `BUG(orig)` note and a bug-orig test that comes out REPRODUCED, and
  is reported (the coordinator files the issue). The report gives its
  class by D-045 with the reason: (a) hit with valid data or in normal
  use; (b) only with broken or hand-made files, saying whether it
  crashes or overwrites memory; (c) programming error (D-055). Do not
  fix it unless the brief says so. An extension of the port gets its test
  with `extension = N` (not `fixed-orig`); there is no `BUG(orig)` for it.
* AB3 mode is suspended: `blitz2-ab3`, `tedstub-ab3` and
  `tests/ab3` are built only with `-DBLITZ2_AB3=ON`, and shared code no
  longer has to serve them. When AB3 mode is taken up again, the earlier
  AB3 decisions are shown to the user again; until then the text below is
  kept as it was: an AB3 extension (behaviour only AB3 mode has, compared
  with the blitz2 port) only in `programs/blitz2/src/ab3*.c` behind an
  extension point of `ext.h`; a change of the blitz2 port's own rules
  goes into the shared code and applies to AB3 mode too.
* If the brief, this file, CLAUDE.md or a decision contradict each
  other, follow CLAUDE.md and the decision and name the conflict in
  the report.
* Git: one topic per commit, stage only its files, English texts,
  trailer `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`; no
  push, no force; do not close or edit GitHub issues.
* OpenSpec: tick a task (`- [x]`) only when its behaviour and its
  verification are fully done, in the commit of that work; record
  findings in the change's design.md; if a spec would have to change,
  stop and report.
* Worktree data: symlink the main checkout's ignored data
  (`archive/cd`, `archive/aminet`, `archive/amiblitz3`, `archive/bernd`,
  `.cache`, the files of `amiga-emulation/`) into the worktree; never
  commit them.
* Pause and report if the brief needs work beyond its scope or you would
  narrow specified behaviour.
* Report back: commits (hash + subject), ticked tasks, test results,
  findings, open points.
