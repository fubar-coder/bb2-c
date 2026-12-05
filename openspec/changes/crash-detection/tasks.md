# Tasks

Agents run what their group touches (the tests named, the affected
registrations, `ctest --preset host`), in the foreground, in a worktree;
full preset runs only for the measurement of 5.1 (D-026 addition). The
coordinator's full acceptance is group 6.

## 1. The two limits (no code; may land first, on its own)

- [x] 1.1 Measure the normal run of `model-local-data.test.bas` (its `@stat` `timed` from the last `all` JUnit file, or three runs of its registration under `ctest --preset all` load) and write the numbers into design.md D7. Verify: design.md names the max `timed`; if it times 3 exceeds 10 s, the file keeps 30 (decision 6, proposal), no report needed.
- [x] 1.2 `timeout = 10` in `tests/blitz2/selftest/model-prev.test.toml` (and `model-local-data.test.toml` if 1.1 allows), `timeout=10` in the pass text of `compiler_prev_lost_selftest` (`tests/corpus/CMakeLists.txt`), the comments that name 30 s updated (`tests/blitz2/CMakeLists.txt`, `tests/README.md` where it names them). Verify: `blitz2_selftest_model_*_prev`, `blitz2_selftest_model_local_data*`, `compiler_selftest_lost_*_prev` pass three times; their `@stat` lines show `limit=10`.
- [x] 1.3 `timeout = 20` in the eight `tests/bug-orig/rwe/ritrackdisklib-disk-*.test.toml`. Verify: their case tests (`ritrackdisklib_disk_*`, label `originals`) keep their verdicts in three runs with the `originals` preset's parallelism; `@stat` shows `limit=20`.

## 2. Library: arming, classification, end state

- [x] 2.1 Probe once with `amiga_run` (a1200, a500, a500-204; restored and cold) the exact replies of `PAUSE`, `MONITOR exception-mask cfc`, `RESUME`, `DEBUG_STATUS`, `MONITOR exception`, `DEBUG_CONTINUE`, and of the refused mask; save them as fixtures in `tools/tests/data/amiga_emulation/` and their form in design.md D3. Verify: the fixtures exist and design.md quotes one reply of each kind.
- [x] 2.2 Pure functions in the library: parse `DEBUG_STATUS`, parse `MONITOR exception`, classify (supervisor mode, trap code in ROM), classify an alert against its baseline (dead-end, recoverable, unchanged); host tests in `tools/tests/test_amiga_emulation.cpp` on the fixtures and on broken replies (cut, wrong field, garbage hex: refused, never a crash). Verify: `ctest --preset host` passes, also with `-DHOST_SANITIZE=ON`.
- [x] 2.3 The supervisor (design D1-D4): arming before the job write in restored sessions, at the boot in booted ones, continue before the job start (`SNAP:started` or `TEST:run.started`, D2), the 1 Hz poll in the slot of `GET_CPU_REGS`, the grace and its precedence, `AMIGA_EMULATION_CRASH`, the record in the stats and in `timeout.txt`, `PAUSE` before saving the state, `failed` when arming never succeeds; `params.crash_check`/`crash_grace`/`end_on_alert`; `AMIGA_EMULATION_CRASH_CHECK=record|off` (default `record` until 5.3); the count of continued stops in `snapshot.log`. Verify: a clean host build without warnings; the existing `amiga_emulation_*` emulator tests (`ctest -R amiga_emulation`) pass unchanged.
- [x] 2.4 New emulator test `tools/tests/test_amiga_emulation_crash.cpp` (hunk programs from memory, as `test_amiga_emulation_halt.cpp`): a division by zero (a1200, restored: `crash`, vector 5, within limit/2), an address error at 1 (a500 cold: vector 3, address 1; the CPU-detection stop ignored), a program with its own trap code that handles an address error (`done`, no record), `Alert($81000005)` (dead-end: `crash`, alert), `Alert($0100000F)` without and with `end_on_alert` (`done` / `crash`), `crash_check` off (`timeout` at its limit), a job that ends within the grace after a crash (`done`, record kept), a job that crashes in its first instruction after a restore (recorded: arming before the job). Each run with the mode forced to ending. Verify: the test passes; with the arming moved behind the job write (a temporary local edit, not committed) the first-instruction case fails.
- [x] 2.5 Docs: `tools/lib/amiga_emulation/README.md` ("Session states": `crash`, the check, the grace, the recording mode), `amiga_emulation.h` comments, `AMIGA-EMULATION-SETUP.md` (Amiberry 8.5), `tests/README.md` "Running them" (the crashed session beside "A halted CPU", `timeout.txt`). Verify: the texts name the variables and parameters the code has (grep each name).

## 3. Statistics and tools

- [x] 3.1 `statline_emulation.h`: `end=crash` and the key `crash=Vnn`/`crash=Axxxxxxxx`; `statline.h` documents both; `testinfo stats` counts crashes per config; `amiga_run` prints the state and the record. Verify: teststats and testinfo host tests with a line of `end=crash` and the key, and a broken `crash=` value (reported on stderr, exit 1, the rest counted); `ctest --preset host`.
- [x] 3.2 `tests/README.md` "Test statistics": `end=crash`, the key, the column. Verify: the example line parses with `testinfo stats` (a host test reads the README's example, or the doc line is copied from the test's input).

## 4. Runners and the test model

- [x] 4.1 `tools/lib/testjudge` and `caserun.c`: the word `crash` (`session == crash`; judged like `timeout` otherwise), the queries `crash.vector`, `crash.alert`, `crash.address` (integer), `crash.task` (string), not captured where the crash has no such value; refused predicates of the wrong kind. Verify: `test_testjudge` and `test_caserun` cases for each query, a not-captured one and a refused one (broken input).
- [x] 4.2 The run settings `crash-grace`, `crash-check`, `end-on-alert`: parsing (refused values: `crash-check = "on"`, `crash-grace = 0`, `end-on-alert = "some"`, naming file, line and key), part of the session key, out of shared sessions, mapped to pass keys `crash_grace=`, `crash_check=off`, `end_on_alert=any` in `corpus.c`. Verify: `test_caserun`/`test_corpus` cases including the refusals; `corpus_runner` and `corpusrun_caserun` pass.
- [x] 4.3 Old form (`bugorig.*`, `corpus.c`): `[session]` accepts `crash`; tedab (`run.c`): the observation `CRASH`, `r->crashed` beside `r->halted`. Verify: `test_bugorig` and the tedab host tests with a crash observation against a `TIMEOUT` record (DIFFERS) and a `CRASH` one (REPRODUCED).
- [x] 4.4 A model selftest in `tests/blitz2/selftest/` whose program divides by zero (port cell, no runtime error checking): declared `session = "== crash"`, `crash.vector == 5`, the requester "Software Failure"; and the same with `crash-check = "off"` and `session == timeout` (`hang-after` short). Verify: both pass in the ending mode; with the declaration `session == timeout` on the first (broken input) it fails naming `session`.
- [x] 4.5 `tests/README.md`: the grammar's word list, the query table (`session`, the four `crash.*`), the run configuration table (three keys), "Hang tests" and the bug-orig sections (`crash` beside `timeout`/`halt`, when to declare which, `crash-check = "off"` for a job that goes on); `docs/testing-old-form.md` if it lists the `[session]` words. Verify: every query and key in the docs is one the runner accepts (grep against `testjudge.c`/`caserun.c`).

## 5. Migration and the switch

- [x] 5.1 The recording run (design D6): `all`, `bug-orig`, `originals` with `AMIGA_EMULATION_CRASH_CHECK=record`; extract every session with a crash record and its end into `openspec/changes/crash-detection/recorded-crashes.md` (test, config, machine, end, vector/alert), compared with `migration.md`. Verify: the file exists; every test of `migration.md`'s crash groups is in it or named as not reproduced; the number of `done` sessions with a crash is stated (more than 10: report before 5.2).
- [x] 5.2 Migrate: `session = "== timeout"`/`"== halt"` -> `"== crash"` where the recorded end was a crash; `[ends]` alternatives as observed; TED `.orig` `TIMEOUT`/`HALT` -> `CRASH` by the record target; `crash-check = "off"` (or `; @pass crash_check=off`) for the `done`-with-crash tests; the comments of the changed tomls that say "the session ends in a timeout". Verify: each changed file is listed in `recorded-crashes.md`; nothing outside that list changes (`git diff --stat`).
  Addition (the user's answer to the 11 `done` sessions of 5.1, 2026-12-05): the ten tests that end `done` after a crash get `crash-check = "off"` (`compiler-wb-exit-permit.test.toml`) or `; @crash-check off` (the nine TED records' `.drv`), and the build sessions of `corpusrun cd` (`tests/corpus/runner/cd.c`, the fixture `rwe_refbuild`) run without the check.
- [x] 5.3 Switch the default to ending (`AMIGA_EMULATION_CRASH_CHECK` unset = on), in the same commit as 5.2. Verify: the migrated tests pass (`ctest -R` over their names, both sides, three runs for the `ritrackdisklib_disk_*` and the a500 ones); `bug-orig` verdicts unchanged against the last acceptance's JUnit file (`testinfo stats` of both); `ctest --preset host`.
- [x] 5.4 `end-on-alert = "any"` (decision 5, proposal) for the two `compiler_resmacs_*` tests and the tedab directive for the four TED ones, their `.orig` re-recorded. Verify: their verdicts unchanged, their `@stat` `session` below 20 s.

## 6. Acceptance (coordinator)

- [ ] 6.1 Clean rebuild without warnings, `ctest --preset all`, `bug-orig`, `originals`, `oracle`, `perf` (design, "Acceptance"). Verify: no product byte change (prev comparison passes), bug-orig verdicts as before, perf within budgets, `testinfo stats` over the new `originals` JUnit file shows the crash sessions ending about 2 s after detection and the preset's slot-seconds about 1500 lower than the analysis' baseline; `snapshot.log` lines "restore failed ... after arming" counted (more than one: reported).

## Workflow follow-up

- Archive the change after the acceptance; `openspec/specs/testing/crash-detection` is created, `bug-orig` and `basic-test-runner` updated.
- `TODO.md`: no entry exists for this work; none is added unless the coordinator wants one.
