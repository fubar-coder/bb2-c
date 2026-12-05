# Design

## Context

See proposal.md for the why and the user's four decisions. The facts this
design rests on come from the analysis
(`~/.local/share/bb2-c-work/decisions/tasks/crash-detection-analysis.md`,
"Probe findings"; Amiberry 8.5.0) and from the code on main 1961846ba:

- The supervisor (`supervise()` in `tools/lib/amiga_emulation/amiga_emulation.c`)
  loops every 100 ms; it polls `GET_CPU_REGS` once a second for the halt
  check (three equal answers with interrupt mask 7) and the tree
  signature for the hang check; it ends the session at `run.done`, at the
  limit, at a halt or a hang.
- Snapshot mode writes `SNAP:job.script` before the restore is launched
  (`snap_write_job()` before `launch()`); the restored waiter
  (`waitjob.s`) polls for it every 40 ms, so the job may start within 40
  ms of the restore. A cold session without a slot (`SNAP_OFF`; also the
  floppy tests, `ep.cold = nflop > 0` in `corpus.c`) runs
  `TEST:run.script` directly and has no start marker; a session with a
  slot and no snapshot (`single`) has `SNAP:started`.
- Amiberry's IPC: one command per connection, no events. The binary
  lists `PAUSE`, `RESUME`, `DEBUG_STATUS`, `DEBUG_CONTINUE`, `MONITOR
  <text>`, the stop reason `T04winuae-exception:%02x;winuae-faultpc:%08x;...`
  and the messages "monitor state changes require PAUSE or a stopped
  debugger", "Cannot save state while the debugger has the CPU stopped"
  and "Cannot load state while the debugger has the CPU stopped".
- The session state is consumed by `statline_emulation.h` (`@stat`
  `end=`), `caserun.c` (`session` query: `done`/`halt`/else `timeout`),
  `testjudge.h`, `bugorig.*` and `corpus.c` (old form `[session]`),
  `tests/ted-ab/runner/run.c` (`TIMEOUT`/`HALT`), `amiga_run`.
  `statline_parse` skips unknown keys and takes any `end=` text, so
  `end=crash` and an extra key stay `v=1`.
- `session` has no default assertion: a test that does not assert it
  (e.g. `expr-tsr-div0-trap.test.toml`) needs no migration.

## Goals / Non-Goals

**Goals:** the decided detection with no measurable cost per session;
no session that today ends correctly ends differently unless its test
says so; every declaration that changes is found by a measured run, not
by hand.

**Non-Goals:** classifying hangs; finding the crashing source line;
any change of a product (rule 3).

## Decisions

The choices below are the planning agent's (D-011 (b): Plan or Monitor),
not the user's; each carries its rating.

### D1 Arming: after the restore, before the job

The supervisor launches the restore without `SNAP:job.script`, waits
until the control socket answers, sends `PAUSE`, `MONITOR exception-mask
cfc` (vectors 2-7, 10, 11; not 8: exec's `Supervisor()`), checks the
reply, `RESUME`, and only then writes the job. In a booted session it
arms the same way as soon as the socket answers, and every stop before
the job has started is continued without classification (the 68000 CPU
detection raises one illegal-instruction stop per boot). The first-save
boot (`SNAP_CREATING`) is not armed: the saved state must not depend on
the debugger. The restore grace (15 s to `SNAP:started`) is unchanged and
counts from the launch. Arming is retried within the restore grace; if it
never succeeds the session ends `failed` with the reply and "needs
Amiberry 8.5" (spec, "An emulator without the exception mask is
refused"); `AMIGA-EMULATION-SETUP.md` names 8.5 as the minimum.
Alternative: arm after writing the job (the job may run unarmed for 40
ms: the analysis saw restored machines start within 40 ms) - rejected.
`Point: arming between restore and job write costs a restore failure (seen once after IPC during a restore on the a500-204) — L2 Possible / I1 Low / E3 Proven → Monitor`

### D2 The job start in a session without `SNAP:`

`SNAP_OFF` has no marker. The generated script (`amiga_emulation_script`)
gets a first line `Echo >TEST:run.started ""` in sessions that run the
test's script from `TEST:run.script` (no slot, cold, a fallback), beside
the existing `run.done`; sessions with `SNAP:` use `SNAP:started`. The
runners ignore `run.started` as they ignore `run.done`.
Alternative: classify stops during the boot too - rejected, the CPU
detection stop is in supervisor mode and would count as a crash.
`Point: an extra file in TEST: of cold sessions shows in a test that lists TEST: — L2 Possible / I1 Low / E2 Reasoned → Monitor`

### D3 Classification and the poll

In the existing 1 Hz slot of the loop (with `GET_CPU_REGS`): one
`DEBUG_STATUS`; on `T04winuae-exception:VV;winuae-faultpc:PC`
the supervisor reads `MONITOR exception` (vector, PC, SR, fault address),
ExecBase (long at 4), `ThisTask` (ExecBase+$114), its `tc_TrapCode`
(task+$32) and name (`ln_Name`, task+10) by `READ_MEM`, classifies, and
`DEBUG_CONTINUE`s in every case. Untrapped: SR bit 13 set, or the trap
code in `$F80000-$FFFFFF` (the Kickstart ROM; the 256 KB 1.3 ROM is
mirrored there). Then `LastAlert` (ExecBase+$202, two longs: code and
task) and the long at 0 are read and compared with their values at the
job start: a change with bit 31 set or a code below `$100` is a dead-end
alert; a code from `$100` without bit 31 is recoverable (a crash only
with `end-on-alert`). The parsing of the replies and the classification
are pure functions in the library (like `amiga_emulation_cpu_halted`)
with host tests on recorded reply strings, malformed ones included.
A halt-check sample taken while the debugger holds the CPU is not
counted. Only the first crash is recorded; later stops are continued.
`Point: a RAM library's global trap handler (none seen) makes an untrapped crash look handled — L1 Unlikely / I1 Low / E3 Proven (analysis: 379 sessions, no wrong classification) → Monitor`
`Point: a program that raises many handled exceptions stalls up to 1 s per stop (1 Hz poll; a faster poll is not in decision (1)) — L1 Unlikely / I1 Low / E2 Reasoned → Monitor` (the count of continued stops goes into `snapshot.log`; the acceptance compares durations).

The replies (task 2.1, probed 2026-12-05 with Amiberry 8.5.0 on the
a1200 restored, the a500 cold and the a500-204; recorded in
`tools/tests/data/amiga_emulation/`; fields separated by tabs, shown as
`\t`):

- `PAUSE`, `MONITOR\texception-mask cfc` (paused), `RESUME`: `OK`.
- The mask refused: unpaused `ERROR\tmonitor state changes require PAUSE
  or a stopped debugger`; a bad mask (`exception-mask zz`) `ERROR\tmonitor
  command failed`; an unknown monitor command (what an Amiberry without
  the mask is expected to give) `ERROR\tunknown monitor command`.
- `DEBUG_STATUS` running: `OK\tactive=0\tstopped=0\tdebugging=0\texception_debugging=0\treason=`;
  stopped: `OK\tactive=1\tstopped=1\tdebugging=1\texception_debugging=0\treason=T08winuae-exception:05;winuae-faultpc:40026782;11:00f80ad4;`.
  The two hex digits after `T` are a signal number that differs by vector
  (`T04` for vector 4, `T08` for 5, `T0a` for 3), not always `T04` as the
  analysis wrote; the parser reads `winuae-exception:` and
  `winuae-faultpc:` wherever the reason has them.
- `MONITOR\texception` after the stop: `OK\t{"mask":"0000000000000cfc","last":{"vector":5,"instruction_pc":1073899394,"registers":[0,268474847,...,1073983332,2,1073899396],"cpu_model":68020,"mmu_model":0,"vbr":0,"usp":...,"isp":...,"msp":0,"memory_fault":null}}`;
  decimal numbers; `registers` are D0-D7, A0-A7 (A7 the stack of the
  fault's mode), the SR and the PC at the fault (the SR is the 17th);
  an address error has `"memory_fault":{"address":1,"access":"read","size":2,"function_code":1,"mmu_status":null}`;
  before any stop `"last":null`.
- `DEBUG_CONTINUE`: `OK\tExecution continued` (not stopped: `ERROR\tDebugger is not stopped`).
- `READ_MEM\tADDR\tWIDTH`: `OK\t1073743920`, the value in decimal; it
  answers while the CPU runs and while the debugger holds it.
- A `PAUSE` while the debugger holds the CPU answers `OK` and leaves the
  machine paused after `DEBUG_CONTINUE` (the probe's a500 boot stuck
  there); the supervisor never sends one then.

What the probe saw besides: the 68000 CPU detection of a cold boot (and
of the reboot after a dead-end alert on Kickstart 1.3 and 2.04) stops at
vector 4 in supervisor mode (SR $2704); a CLI program's trap code is in
ROM ($F9FAB6 on 3.1, $FF4734 on 1.3) and its task is `Initial CLI` on
both; a dead-end alert on 3.1 writes `HELP` to 0 and the code to $100
about 0.25 s before `LastAlert` holds it, and a recoverable one does
the same (`LastAlert` $0100000F, cleared about 11 s later when the job
goes on). So the alert check takes the code from $100 while 0 holds a
new `HELP`, else from `LastAlert`; and at a stop it looks at the alerts
first, so that the reboot's vector 4 after a dead-end alert records the
alert.

Arming before the job (task 2.4, its check with the arming moved): with
the restore's job written before the launch (the arming then follows
when Amiberry answers, about 0.5 s after the launch), the case "a job
that crashes in its first instruction after a restore" still passed:
Amiberry's socket answers before the restored machine runs the job
(`job started` at about 0.75 s) and the job runs `SETCLOCK LOAD` before
the program. What failed with that edit were the two recoverable-alert
cases: their alert words at the job's start were taken after the
alert. The case stays as the check that a first-instruction crash after
a restore is recorded; the order itself (arm, alert words, then the job)
is what the alert cases depend on.

### D4 The end and its precedence

After the first crash the supervisor sets a deadline of `crash_grace`
seconds (default 2, `params.crash_grace`). At the deadline: `PAUSE`
(the state may be saved only when the debugger does not hold the CPU),
the screenshot, `timeout.txt` with a line `crash:` (vector or alert,
PC, task, fault address) when `AMIGA_EMULATION_TIMEOUT_STATE=1`, state
`AMIGA_EMULATION_CRASH`. `run.done` within the grace gives `done` with
the record kept (`amiga_emulation_get_stats` has it either way); the
limit, the hang check or the halt check within the grace give `crash`.
Alternative: let `halt` win - rejected: the halt check needs three
samples, so the winner would depend on the host's timing.
`Point: a crash that later halts the CPU ends as crash, not halt (the 4 "ends by halt" crash sessions of the analysis change their declaration) — L4 Certain / I1 Low / E3 Proven → Plan`

### D5 Interfaces

- Library: `params.crash_check` (0 on, 1 off), `params.crash_grace`,
  `params.end_on_alert`; `enum` value `AMIGA_EMULATION_CRASH` appended
  after `FAILED` (no renumbering); `struct amiga_emulation_stats` gets
  `crashed`, `vector`, `alert`, `pc`, `fault_address`, `task[32]`;
  `amiga_emulation_status_name` gives "crash".
- `@stat`: `end=crash` and an optional key `crash=V5` or `crash=A81000005`
  (`v=1` stays: unknown keys are skipped by older readers). `testinfo
  stats` counts crashes per config apart from timeouts.
- Corpus runner pass keys `crash_grace=`, `crash_check=off`,
  `end_on_alert=any`; the test model's keys `crash-grace`, `crash-check`,
  `end-on-alert` map to them as `hang-after` does to `hang_after`, are
  part of the session key and keep a case out of shared sessions.
- tedab: the observation `CRASH` (like `HALT`); a directive for the
  check off and for `end-on-alert` for the four TED tests
  that opt in (decision 5).
- `crash.task` is the task's `ln_Name` (for a CLI program "Shell
  Process"/"Background CLI" on 3.1, the command name is not added);
  `crash.alert` and `crash.task` of an alert-only crash come from
  `LastAlert` when its task pointer still points at a task, else not
  captured.
`Point: crash.task without the CLI command name is less useful for asserts — L2 Possible / I1 Low / E2 Reasoned → Monitor`

### D6 Migration from a recording run

Before the state ends sessions, the library has a recording mode
(`AMIGA_EMULATION_CRASH_CHECK=record`: detect and record, write the
record to the output and `@stat`, end as before). One run of `all`,
`bug-orig` and `originals` in that mode (a measurement, D-026 addition)
gives the final list: every session with a crash and the state it ended
with. Then:
- `timeout` or `halt` with a crash: the declaration moves to `crash`
  (`session = "== crash"`; an `[ends]` alternative `hangs` that is a crash
  gets a `crashes` alternative or is renamed, as the observation shows;
  `.orig`: `TIMEOUT`/`HALT` -> `CRASH` through the record target
  `bug-orig-record` where one exists);
- `done` with a crash (the job goes on after it): `crash-check = "off"`
  (pass key `crash_check=off` in the old form), so the test keeps its
  observation;
- no crash.* assertions are added in the migration (they are for new
  tests and for whoever wants a test stricter).
The mode stays as a tool for later Amiberry updates.
`Point: more tests than expected end done after a crash and need crash-check off — L2 Possible / I2 Medium / E1 Assumption → Plan` (the recording run is the measurement that raises the evidence; if it lists more than 10 such tests, the agent reports before migrating).

### D7 The limits (task group 1)

`timeout = 30 -> 10` in `tests/blitz2/selftest/model-prev.test.toml`
(its cells only compile) and in the generated pass files of
`compiler_prev_lost_selftest` (`tests/corpus/CMakeLists.txt`);
`model-local-data.test.toml` only if the measurement of task 1.1 allows it; otherwise it keeps 30
(decision 6). `timeout = 60 -> 20` in the eight `tests/bug-orig/rwe/ritrackdisklib-disk-*.test.toml`
(cold a500 boot about 3.6 s, the crash at about 5.5 s). The comments
that name "30 s" follow. ctest TIMEOUTs computed from `30 * 2` stay
(they are upper bounds).
`Point: 20 s is too short for the ritrackdisklib cells on a loaded host — L2 Possible / I1 Low / E2 Reasoned → Monitor` (three runs of the eight under the full preset's load).

Measured (task 1.1, 2026-12-05, worktree of main 9b552b347): no JUnit
file of a full `all` run was at hand (the main checkout's were empty), so
the registrations ran three times with `ctest -j6` and three more with
`-j8` beside the 16 `ritrackdisklib_disk_*` tests and an analyst's
sessions: the normal run of `model-local-data.test.bas` (cells and the
`clib` compiles of its prev comparison, `end=done`) took at most
`timed` 2.81 s; times 3 is 8.4 s, below 10, so
`model-local-data.test.toml` takes 10 s as well. The sessions of the
eight `ritrackdisklib-disk-*` tomls that end `done` (the port's cells:
a500 cold, a500-204 cold, a1200) took at most `timed` 12.35 s (a500,
cold, three cells in one session); the originals' a500 sessions that
crash end at the limit, `timed` 20.3 s; the verdicts were the same in
all three runs.

### Findings of the recording runs (task 5.1)

- Under the load of a full preset (8 sessions), Amiberry accepted the
  control connection at its start but answered `PAUSE` only after the
  reply time (2 s): the first run failed every session of `corpus` as
  "cannot be armed (PAUSE: )". Only a reply of the mask that is not OK
  refuses now; a command without an answer is asked again in the next
  turn of the loop (commit "crash check waits for Amiberry's answers").
- A stop held up to a second at every exception changes what a program
  does that raises exception after exception: an original that halted
  the CPU (`rimisclib-openfontprefs-alloc-unchecked`, 31 stops) ran into
  the limit instead, another lost its "Software Failure" requester
  (`rianimlib-anim7-odd-data-offset-68000`). After the first crash the
  mask is now cleared at the next stop (`MONITOR exception-mask 0` while
  the debugger holds the CPU), so the machine runs on as without the
  check; with that both tests pass in the mode record.
- A task whose trap code is 0 (or odd) has no handler: the first of
  those stops was counted as the program's own; such an exception is a
  crash now.
- The final recording (`recorded-crashes.md`, commit e2cd8e9bb): 141
  crash sessions (9 in `all`, 132 in `originals`, none in `bug-orig`);
  11 of them end `done` (ten tests and the RWE reference build of
  `corpusrun cd`): more than the 10 of D6, reported before task 5.2.
  The user's answer (2026-12-05): the ten tests get the check off
  (`crash-check = "off"`, `; @crash-check off`), and `corpusrun cd`
  runs its build sessions without the check (a small addition in
  `tests/corpus/runner/cd.c`: a CD build goes on after a program of it
  crashed).

- The opt-ins of decision 5 (task 5.4): the alert of the two
  `compiler-resmacs-textlen-*` originals comes during the compile, not at
  the exit: with the default grace of 2 s the session ended before the
  compile result ("Macro not Found") was written and the tests failed.
  They set `crash-grace = 15` (3.1 shows the alert about 11 s, then the
  compile goes on): the session ends after 16.3 s (limit 60, before 62 s),
  below the 20 s of the task. The TED records end after 12-14 s; their
  `.orig` say `CRASH` (`ted-screenopen2-label-blitz2.orig` has a wildcard
  state and stays as it was).

## Risks / Trade-offs

- [Amiberry 8.5's `MONITOR` reply format is not documented and may change
  with an update] → the reply parsers are host-tested on recorded replies
  (`tools/tests`), a reply that does not parse fails the session (no
  silent run without the check), the recording mode re-measures after an
  update; the snapshot key already changes with the Amiberry binary.
- [Arming before the job: a missed stop in the first 40 ms] → D1 writes
  the job only after the armed reply; the emulator test restores a state
  whose job crashes in its first instruction.
- [The restore failure seen once after IPC during a restore] → arming
  waits for the socket; the fallback (cold boot) exists; `snapshot.log`
  says "restore failed ... after arming"; more than one such line in the
  acceptance is reported (Monitor).
- [Sessions that today pass `done` after a suspended crash] → D6.
- [A shared run or a bundle session ends early by a crash] → the existing
  rule "A case open at an unclean end runs again" applies as for a
  timeout; the selftests of the bundles check it.
- [Overlap with `buffer-access-annotations`] (`statline.c`, headers of
  `tools/lib/`) → no order: whichever lands second rebases; new library
  functions with a buffer and a length follow that change's rule once it
  is in. `Point: merge conflict in statline.c / amiga_emulation.h — L2 Possible / I1 Low / E3 Proven → Monitor`.
  `tests/README.md` is edited by `ab3-mode-g5`, `coverage-ted-libs` and
  `perf-hot-path-coverage` in other sections: textual merges only.

## Migration Plan

Group 1 (limits) lands on its own. Groups 2-4 land together or in order
without changing any test outcome: the check is armed and records, but
until group 5 the recording mode is the default (`record`), so every
session ends as before. Group 5 switches the default to ending sessions
in the same commit as the migrated declarations. Rollback: setting
`AMIGA_EMULATION_CRASH_CHECK=record` (or `off`) in the presets restores
the old ends while the declarations are reverted.

## Acceptance

Infrastructure that every emulator session uses (rule 5, D-026): the
coordinator's full acceptance with a clean rebuild: `all`, `bug-orig`,
`originals`; also `oracle` (AmiBlitz3's sessions use the library) and
`perf` (the overhead claim). Expected: no product byte changes, the
bug-orig verdicts as before, `originals` about 1500 slot-s shorter.
