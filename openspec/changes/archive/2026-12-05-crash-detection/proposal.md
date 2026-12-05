# Proposal

## Why

An emulator session whose program crashes waits for the hang check or
its time limit: the runner does not learn of the crash. The analysis of
round test-runtime (`~/.local/share/bb2-c-work/decisions/tasks/crash-detection-analysis.md`)
counts 3554 waiting slot-seconds in `originals` plus `all`, about 1560 of
them saveable by detecting the crash, and shows that Amiberry 8.5's
exception mask plus a 1 Hz poll of exec's alert words detect it at no
measurable cost (a breakpoint on `Alert()` misses most crashes and slows
the machine 9 to 50 times).

## Decisions of the user (2026-12-05, `rounds/test-runtime/decisions.md`, "Crash detection: exception mask and alert poll, end state crash")

- (1) "Maske + Alert-Abfrage bauen (Recommended)": the detection in
  `tools/lib/amiga_emulation` (exception mask before the job may run, 1 Hz
  poll of DEBUG_STATUS, LastAlert and address 0; untrapped = fault in
  supervisor mode or the task's trap code in ROM); plus the limits:
  hangstub prev selftests 30 -> 10 s, `ritrackdisklib_disk_*` 60 -> 20 s.
- (2) "Neuer Zustand crash (Recommended)": a new end state `crash` with
  `crash.vector`, `crash.alert`, `crash.address`, `crash.task`; the
  declarations (about 100 tomls and `.orig` files) are migrated from
  timeout where it is a crash.
- (3) "Nach ~2 s (Recommended)": the session ends about 2 s after the
  detection, so the requester observation survives.
- (4) "Nur per Opt-in je Test (Recommended)": a recoverable alert ends a
  session only with a per-test key (`end-on-alert = "any"`).

Answers to the three questions of this change (2026-12-05,
`rounds/test-runtime/decisions.md`, "crash-detection: opt-in tests,
local_data limit, spec split"):

- (5) "Ja, in dieser Change (Recommended)": the six recoverable-alert
  tests (`compiler_resmacs_textlen_max`, `compiler_resmacs_textlen_sign`,
  `record_ted_outmem_in_blitz2_call`, `ted_outmem_in_blitz2_call`,
  `record_ted_screenopen2_ignored`, `record_ted_screenopen2_label_blitz2`)
  get `end-on-alert = "any"` in this change (task 5.4; `.orig` files
  re-recorded; a tedab directive for TED).
- (6) "30 s behalten (Recommended)": if 10 s is too short for the normal
  run of `model-local-data.test.toml`,
  `blitz2_selftest_model_local_data_differs_prev` keeps 30 s.
- (7) "Ja, aufteilen (Recommended)": the requirement "A hanging program
  ends its session early in the normal run" of `testing/bug-orig` is
  split in the delta so that `openspec validate --strict` passes (the
  content kept; the crash scenario changes as the design says).

The rule lines are the coordinator's reading; where they differ, the
quotes in the decisions file win.

## What Changes

- **Limits (no code, may land first):** the session limit of the
  hangstub prev selftests from 30 to 10 s, of the eight
  `ritrackdisklib_disk_*` tests from 60 to 20 s.
- **Detection** in `tools/lib/amiga_emulation`: the supervisor arms
  Amiberry's exception mask (vectors 2-7, 10, 11) before the job can run,
  in snapshot and in cold sessions; its 1 Hz loop reads DEBUG_STATUS,
  exec's LastAlert and the long at address 0; an untrapped exception or a
  dead-end alert is recorded (vector or alert code, PC, task, fault
  address), the machine continues, and the session ends about 2 s later.
  A stop the program handles itself (its own trap code in RAM) continues
  without a record.
- **End state `crash`**: `AMIGA_EMULATION_CRASH` in the library,
  `end=crash` in the `@stat` line (with the record as an optional key),
  the record in `timeout.txt`, the word `crash` in the observation of the
  corpus runner (old-form `[session]`) and of tedab (`CRASH`), and in the
  test model `session == crash` and the queries `crash.vector`,
  `crash.alert`, `crash.address`, `crash.task`.
- **Opt-in tests** (decision 5): the six recoverable-alert tests get
  `end-on-alert = "any"` (tedab directive for the four TED ones).
- **Run settings** of the test model (and pass keys of the runners):
  `crash-grace` (seconds after the detection), `crash-check = "off"`
  (the session ends as before: timeout, halt), `end-on-alert = "any"`
  (a recoverable alert ends the session too; opt-in per test).
- **Migration** of the declarations whose wait is a crash, from
  `timeout` (or `halt` where the crash came first) to `crash`; the list
  in `migration.md` is the start, a recording run gives the final list,
  the `originals`, `bug-orig` and `all` runs check it. Tests whose job
  goes on after a crash (the program suspended, a child crashed) and
  that today end `done` get `crash-check = "off"`.
- **Requirement**: Amiberry 8.5 (the exception mask); with an older one
  a session fails with a message naming it.

## Not in scope

- The gdbserver (a TCP port per session; not probed) and a breakpoint on
  `Alert()`.
- Hangs (1158 slot-s) and CPU halts without an exception: no change,
  the hang check and the halt check stay as they are.
- Host compiles under volamos (no program runs there).
- A faster poll than 1 Hz, or a poll that changes its rate after a stop.
- Opting in recoverable-alert tests other than the six of decision (5).
- Proposals 6-8 of the runtime analysis (prev in one session, more
  bundles, shorter limits in general) stay deferred; only the two limit
  changes of decision (1) are made.

## Results that change (rule 3)

None. No program, library or file TED writes changes; `ctest --preset
all` compares them with the prev build as always. What changes is test
infrastructure: the session end of crashing sessions (earlier, state
`crash`), the declarations of about 80 tests and recorded `.orig`
observations, and the durations of `originals` (about 10 % shorter) and
`all` (about 76 slot-s). No `PREV_INTENDED`.

No original bug is fixed: no bug-orig test changes its verdict
(REPRODUCED stays REPRODUCED, FIXED stays FIXED); the rule-4 workflow
does not apply.

## Capabilities

### New Capabilities
- `testing/crash-detection`: how an emulator session detects a crash
  (untrapped exception, dead-end alert, optional recoverable alert),
  ends with the state `crash` and records it.

### Modified Capabilities
- `testing/bug-orig`: the early end of a crashing session in the normal
  run; the observation word for a crash in the old form and in tedab.
- `testing/basic-test-runner`: `session == crash`, the `crash.*` queries
  and the run settings `crash-grace`, `crash-check`, `end-on-alert`.

## Impact

- Code: `tools/lib/amiga_emulation` (supervisor, header, README),
  `tools/lib/teststats` (`statline_emulation.h`, `statline.h`),
  `tools/testinfo` (counts crashes), `tools/amiga_run` (prints the state),
  `tools/lib/testjudge`, `tests/corpus/runner` (`caserun.c`, `corpus.c`,
  `bugorig.*`), `tests/ted-ab/runner/run.c`.
- Tests: new `tools/tests/test_amiga_emulation_crash.cpp` (emulator),
  host tests of the classifier and of the key and query parsing, selftests
  of the runners; about 80 `ID.test.toml` and a few `ID.orig` changed.
- Docs: `tests/README.md` ("Running them", the queries, the run
  configuration, "Test statistics", "bug-orig tests"),
  `tools/lib/amiga_emulation/README.md` ("Session states"),
  `AMIGA-EMULATION-SETUP.md` (Amiberry 8.5).
- Overlaps with open changes: `buffer-access-annotations` edits
  `tools/lib/teststats/statline.c` and annotates the headers of
  `tools/lib/` (`amiga_emulation.h`, `statline.h`); `ab3-mode-g5`,
  `coverage-ted-libs` and `perf-hot-path-coverage` edit other sections of
  `tests/README.md`. No order between them is needed (design.md, "Risks").
