# Tasks

Work in a worktree branch; no test in the main checkout. Every group ends
with `ctest --preset host` and the tests it names, in the foreground, logs
in the scratchpad. Results (rule 3): no build result changes;
`prev_results` passes without `PREV_INTENDED` (configure with
`-DBLITZ2_PREV=ON`). Without a usable volamos the tests fall back to the
emulator (design.md, "Decisions of the user"). The user installs volamos
0.25.0 into `PATH`; no agent installs it.

## 1. volamos as a library

- [x] 1.1 Check that `volamos --version` reports a version at or above the minimum 0.25.0 (no upper bound); if not, stop and report to the coordinator (the user installs it, agents do not). Record the exact output of `volamos --version` and `--help` (exit codes, `--cwd`, `--stack`, `--timeout`, `-a`, `-V`) in a section "volamos 0.25.0" of `openspec/changes/archive/2026-12-05-volamos-compile-only/measurement.md`. Verify: the section names the version line D5 parses.
- [x] 1.2 `tools/lib/volamos/` (C): find in `PATH`, `BB2C_VOLAMOS=0`, the version check with `VOLAMOS_VERSION_MIN` (D5), the argument list of a staged volume, a `build=` part and a `cli=ab3` volume (D4), the run with stdout to a file, stderr to `volamos.log`, `rc=N` appended, the elapsed time, the end mapping of D7; `README.md` there. Verify: builds without warnings.
- [x] 1.3 `tools/tests/fake_volamos.c` and `tools/tests/test_volamos.cpp` (snitch) with the cases of D10 (not found, below the minimum, at it, above it (used), unreadable version, switched off, exit 0, 5, 97, 98, a signal, the three argument lists). Verify: the tests pass, also with `-DHOST_SANITIZE=ON`; each broken input (version below the minimum, unreadable) gives the emulator and its message.

## 2. The selection rule

- [x] 2.1 Pass key `host_compile=on` in `corpus.h`/`corpus_parse` (refused with `run=on` outside `cell=on`) and `corpus_host_refusal` (D3). Verify: `test_corpus.c` has one broken pass per condition of D3 (each refused naming its reason) and the plain pass (selected); `ctest -R corpus_runner` passes.
- [x] 2.2 `tj_compile_only` in `tools/lib/testjudge` (the cell's effective `end.run` assertion `not exists`, side port, and nothing of the case that says its program runs: an assertion other than a default on `requester`, `output`, `serial`, `inject`, `run.*`, or `!ExpectError`/`!RunProgram` in the case; design.md D2). Verify: cases in the testjudge tests for the default, `not exists` in `asserts`, `not exists` only in a deviation of the side originals, an `[ends]` alternative, each run query asserted, `!ExpectError`.
- [x] 2.3 Write `host_compile=on` in `prev_compile_test` (`cmake/prev.cmake`), `cr_prev_pass` (`caserun.c`) and `compiler_prev_selftest` (`tests/corpus/CMakeLists.txt`), not in `prev_compile_plain_pass`. Verify: with `-DBLITZ2_PREV=ON`, the generated `prev-compile/*.pass` hold the key except `compiler_prev.pass`; `test_caserun.c` checks the key in `cr_prev_pass`'s text.

## 3. The host path of the passes

- [x] 3.1 `corpus_run`: a candidate pass with a usable volamos and no refusal runs its configurations under volamos (at most `parallel` at a time), prints `corpus: CONFIG: volamos (host)` and one `@stat` line per configuration (D7); the judging code reads the same files as after a session. Verify: `ctest -R '^blitz2_selftest_model_.*_prev$|^compiler_selftest_.*_prev$'` passes with volamos; no `snapshot=` other than `host` in the output except for the passes D3 refuses (`blitz2_selftest_model_local_data_prev` and `_local_data_differs_prev`: 2 and 3 sources, named "the pass needs it (N sources)") and the hangstub selftests whose deadlock falls back (`compiler_selftest_lost_*_prev`, `blitz2_selftest_model_differs_prev`, `_intended_prev`: "volamos failed (exit 98 ...)", spec scenario "A deadlock falls back to the emulator").
- [x] 3.2 One runtime per comparison (D6): a fallback of one configuration re-stages and runs the whole pass in the emulator. Verify: emulator test `volamos_fallback_98` (fake volamos exits 98 for the `prev` compiler only) passes and its output shows both configurations in emulator sessions.
- [x] 3.3 Without volamos, below the minimum or with `BB2C_VOLAMOS=0`: one line naming the reason, then the emulator path unchanged. Verify: the selftests of 3.1 with `PATH` without volamos give the same verdicts and `@stat` lines of the emulator.

## 4. The host path of compile-only cases

- [x] 4.1 `run_set` (`caserun.c`): candidates (`tj_compile_only` and no refusal of their cell pass) compile under volamos before the session groups, are observed by `cr_observe` as after a session (`session` `done` or `timeout`), and write their `@stat` line; the others keep `tc_session_key` grouping; a cell whose program runs (`tj_compile_only` 2) is named with its reason. Verify: `test_caserun.c` checks the split (a host cell in no group); `ctest -R` over the 81 cases of compile-share.md, appendix A2, passes with volamos: 70 compile on the host without a session, the 11 whose program stops at a runtime error run in the emulator with the reason named, no fallback of the executable kind.
- [x] 4.2 The fallbacks of a cell: an executable `out/NAME` after the host compile, exit 98, a signal: the cell joins its session group. Verify: emulator test `volamos_fallback_exe` (fake volamos writes `out/NAME` for a compile-only case) runs the cell in the emulator and gives the emulator's verdict.
- [x] 4.3 Without a usable volamos the cases run as today. Verify: the A2 cases with `BB2C_VOLAMOS=0` give the same verdicts.

## 5. Statistics and docs

- [x] 5.1 `teststats.c`: `snapshot=host` counts as a warm session in the stats and in `testinfo costs`; document the values `machine=volamos`, `snapshot=host` in `statline.h`. Verify: a teststats test with a host line (the scenario of the spec) passes.
- [x] 5.2 Docs: `tests/README.md` ("Running them": a paragraph "Compiles on the host"; "The prev build"; "Test statistics"), `tests/corpus/runner/README.md` (`pass` key, `case`), `corpus.h` key list, `README.md` and `AMIGA-EMULATION-SETUP.md` (volamos as an optional tool, its minimum version, `BB2C_VOLAMOS`), `tools/lib/volamos/README.md`. Verify: `readme_corpusrun` and `help_corpusrun` pass; the docs name the minimum as the header does.

## 6. Cross-check and measurement

- [x] 6.1 Cross-check of the verdicts (the evidence for the risks of design.md; one full run, round entry "2026-12-04 One full all run, samples without volamos"): on the branch with `-DBLITZ2_PREV=ON`, a clean rebuild, then one `ctest --preset all --output-junit junit-all-host.xml` with volamos on a quiet machine. The path without volamos is checked by samples with `BB2C_VOLAMOS=0`: the tests of 3.3 and 4.3 and about 10 candidates of the different kinds (prev comparisons of the model and of the old form, compile-only cases, prev selftests). Verify: the full run passes; the samples give the same verdicts in both runtimes; any difference is analysed in `measurement.md` before the change goes on. Done: the run of `measurement.md`, "The full run": main 19f483728, `-DBLITZ2_PREV=bde5d8b8f`, 3188 tests, only the intended prev differences failed (rerun green with PREV_INTENDED).
- [x] 6.2 Measurement in `measurement.md`, after the same `volamos --version` check as in 1.1 (stop and report if it fails): total time of the run of 6.1 against the emulator figures of existing data (the `@stat` lines behind `tests/data/test-costs.txt` and compile-share.md; no second full run), per test group (the groups of compile-share.md) the slot-seconds and waits from the `@stat` lines, the number of host compiles, of fallbacks by reason and of refusals by reason of D3, host CPU if measurable. Verify: the file compares the figures with compile-share.md's estimate (4.5 to 7.5 min).
- [x] 6.3 Refresh `tests/data/test-costs.txt` from `junit-all-host.xml` with `testinfo costs --update` as its own commit. Verify: the build reads the file without error.
- [x] 6.4 Acceptance by the agent (CLAUDE.md rule 5, D-026): `ctest --preset host`, the tests of groups 1 to 5, `prev_results` with `-DBLITZ2_PREV=ON`; report the commit tested. Done by the coordinator's acceptance of 19f483728 (clean rebuild, `all`, `bug-orig`, `originals` against bde5d8b8f; measurement.md, "The full run") and `ctest --preset host` on 767adf6d6.

## 7. Host limits (rework after 6.1)

Round entries "2026-12-04 Large compiles stay in the emulator; a short host limit as a safety net" and "2026-12-05 A limit on concurrent host compiles".

- [x] 7.1 Measure on a quiet machine a sample over the size range (small, medium, the large `corpus_exprmatrix_*_agree*` with runtime error checking) with volamos and with `BB2C_VOLAMOS=0`, find what predicts the slow ones, name the break-even. Verify: `measurement.md`, "Host limits", has the table, the predictor and the break-even.
- [x] 7.2 (a) The size limit: `corpus_host_refusal` refuses a source of more than `CORPUS_HOST_MAX_BYTES` (D3). Verify: `test_corpus.c` gives a source at the limit and one byte over it, with and without runtime error checking (`corpus_runner` passes); `corpus_exprmatrix_*_prev` with volamos: the large ones refused with the reason, all pass.
- [x] 7.3 (b) The host limit: `host_limit` of a volamos call, `VOLAMOS_SLOW`, the pass key `host_limit=` (default `CORPUS_HOST_LIMIT`), the fallback of the whole pass or the cell with one line (D6, D7). Verify: `test_volamos.cpp` (killed at the limit, done before it, a limit at or above `--timeout` not used); emulator test `volamos_fallback_slow` (a fake volamos that waits, `host_limit=2`) passes and shows both configurations in emulator sessions; `compiler_selftest_volamos_timeout_prev` passes unchanged.
- [x] 7.4 Host slots (D11): `volamos_slot_dir`, `volamos_slot_max`, `volamos_slot_take`, taken by `corpus_host_start`, the wait in the `@stat` line. Verify: `test_volamos.cpp` (the limit from `BB2C_VOLAMOS_MAX`, the file, the default and broken values; a full set refused without wait; the wait for a freed slot); a pass with `BB2C_VOLAMOS_MAX=1` shows the second configuration's wait.
- [x] 7.5 Docs: `tests/README.md` ("Compiles on the host"), `corpus.h`, `tools/lib/volamos/README.md`, `statline_volamos.h`. Verify: `readme_corpusrun` and `help_corpusrun` pass.
- [x] 7.6 Acceptance by the agent: `ctest --preset host`, the touched unit tests with `-DHOST_SANITIZE=ON`, the tests of groups 2 to 4 (the 81 A2 cases, the prev selftests, `volamos_*`), all `corpus_exprmatrix_*_prev`, `prev_results` with `-DBLITZ2_PREV=ON`. Verify: all pass; report the commit tested.

## Workflow follow-up

- The coordinator: the full acceptance with a clean rebuild (`all`,
  `bug-orig`, `originals`) before the push - the change touches the test
  infrastructure, so D-031 does not apply; after a fast-forward to the
  tested commit only a build (D-034). The run 6.1 may serve as the `all`
  part if it ran on the merged commit.
- The coordinator records the planning agent's choices (design.md) in
  `rounds/volamos-tests/coordinator-decisions.md`; the user's two answers are in
  the round entry named in design.md.
- Archive with `openspec-archive-change` after the merge; the delta of
  `testing/basic-test-runner` and the new `testing/host-compile` are
  synced then.
