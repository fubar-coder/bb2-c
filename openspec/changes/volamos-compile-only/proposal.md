# Proposal

## Why

An acceptance run with a prev build (`ctest --preset all`,
`-DBLITZ2_PREV=ON`) spends about 3 to 4 of its roughly 22 minutes on tests
that only compile: each starts two to eight emulator sessions of 1.4 to
3.0 s for compiles of 0.2 s. The volamos spike of the round
volamos-tests (decisions repository,
`rounds/volamos-tests/spike-report.md`, "1. Compiling") showed that the
port's blitz2, blitz2-ab3 through ab3cli and BLITZ2 2.10 compile under
volamos (an API-level AmigaOS runtime on the host) to the same files the
emulator writes, except for the compile-time addresses behind `TRAP #1` in
executables with runtime error checking, which are deterministic within
one runtime. The analysis `rounds/volamos-tests/compile-share.md`
estimates 4.5 to 7.5 minutes saved per acceptance run with a prev build,
nearly all of it from sessions that are no longer needed. The user chose
"A plus the narrow B" (round entry of 2026-12-04): the tests that only
compile run their compiles under volamos; no program runs under volamos;
no comparison spans two runtimes.

## What Changes

- A second runtime for compiles: `tools/lib/volamos` (C) finds `volamos`
  through `PATH`, checks its version against a minimum (0.25.0, no upper bound), and runs one
  compile of a staged cell or configuration
  (`volamos --no-config --volumes-dir WORK/sys -V CORPUS:VOL -a blitz2:CORPUS:blitz2 --stack N --timeout T VOL/blitz2/blitz2 CORPUS:jobs`,
  its output to `out/blitz2.out` with the `rc=N` line the AmigaDOS script
  appends). volamos is an external program like Amiberry; nothing in the
  project is a script (rule 6).
- A selection rule decides per pass or cell whether its compiles may run
  on the host. Only the tests the user's decision names are candidates:
  - the comparisons with the prev build that compile one source:
    `PREFIX_ID_prev` of the BASIC test model (`blitz2_`, `bug_orig_`,
    `regression_`, `corpus_exprmatrix_`, `ab3_`), the old-form `NAME_prev`
    of `prev_compile_test`;
  - their selftests: `blitz2_selftest_model_*_prev` (with
    `_local_data_prev`, `_local_data_differs_prev`) and
    `compiler_selftest_*_prev`;
  - the case tests of the model whose cell on the side port asserts
    `end.run = "not exists"` (the compile-only cases).
  A candidate stays in the emulator when it needs anything volamos does
  not model or the user kept in the emulator: a machine other than the
  default (a500, a500-68010, a500-204, a600), `uae` settings, `rtg`,
  floppies, mounts, the serial port, a compiler through inject (`wrap`),
  `editor-run`, a `jobline` with `run=`, a changed compile environment
  (`remove`, `defaultdbug`), original material (side `originals`),
  AmiBlitz3's compiler, more than one source.
- Both configurations of a prev comparison run in the same runtime: if
  one of them cannot finish under volamos, the whole pass runs again in
  the emulator.
- Fallback: without volamos, with a version below the minimum, with
  `BB2C_VOLAMOS=0`, on a volamos failure (exit 98, a program that cannot
  start) and when a compile-only case's compile writes an executable
  after all, the compiles run in the emulator as today, and the test's
  output says why. A test returns 77 only where it does today (no
  emulator for a compile that needs one). The user decided this (round entry "2026-12-04
  Without volamos: the emulator; the user installs volamos": "Emulator
  (Recommended)"; design.md, "Decisions of the user").
- Reporting: a volamos compile writes an `@stat` line with
  `machine=volamos snapshot=host`; exit 97 is the session end `timeout`;
  `testinfo stats` and the measured COST count such a line as a warm
  session.
- A measurement (JUnit of one acceptance run with `BLITZ2_PREV=ON` and
  volamos, `testinfo stats`, compared with the emulator `@stat` lines of
  existing data) in `measurement.md` of this change.

## Capabilities

### New Capabilities

- `testing/host-compile`: which compiles of the tests may run under
  volamos on the host, how volamos is found and its version checked, the
  fallback to the emulator, one runtime per comparison, and how such a
  compile is reported.

### Modified Capabilities

- `testing/basic-test-runner`: a requirement added beside "The runner groups cells": cells whose
  compiles run on the host are not grouped into emulator sessions.

## Impact

- Code: new `tools/lib/volamos/` (finding, version, argument list, run,
  status), tests in `tools/tests/` with a fake `volamos` (a host C
  program); `tests/corpus/runner/corpus.c`, `corpus.h` (pass key
  `host_compile=on`, the selection rule, the host path of `corpus_run`),
  `caserun.c`, `caserun.h` (compile-only cells on the host, fallback),
  `tools/lib/testjudge` (whether a cell is compile-only),
  `tools/lib/teststats/teststats.c` (`snapshot=host` counts as warm),
  `cmake/prev.cmake`, `tests/corpus/CMakeLists.txt` (the key in the
  passes in scope).
- Docs: `tests/README.md` ("Running them", "The prev build", "Test
  statistics"), `tests/corpus/runner/README.md`, `tools/lib/volamos/README.md`,
  `README.md` and `AMIGA-EMULATION-SETUP.md` (volamos as an optional tool).
- Results (rule 3): none of the build's results changes (`prev_results`
  byte-identical without `PREV_INTENDED`); the change alters where tests
  compile, not what the compilers, TED or the libraries write. The
  verdicts of the tests in scope must be the same in both runtimes (task
  group 6).
- No original bug is fixed: the bug-fix workflow (rule 4) does not apply.
- Overlap: `buffer-access-annotations` edits `tools/lib/teststats/statline.c`
  and annotates the headers of `tools/lib/teststats/`; this change edits
  `teststats.c` and the doc comment of `statline.h` (design.md,
  "Overlaps").

## Not in scope

- Running any compiled program under volamos (the spike's gaps 1 to 4;
  option C was not chosen).
- The batches: `corpus`, `corpus_runerr`, `corpus_req`, the serial passes,
  `corpus_cd*`, `corpus_cd_prev*`, `corpus_cd_prev_check`,
  `ab3_bb2_equivalence*`, `compiler_prev` (many sources in one pass);
  `ab3_cli*`, `ab3_cli_prev_*`; `site_examples_*`; the bundles; TED A/B and
  the TED bug-orig passes; `inject_*`; `libs_emulator*`; the preset
  `originals`; `perf` (stays on the cycle-exact A500, round entry of
  2026-12-04).
- Compiles of library tests on a500, a500-68010, a500-204 and a600 cells
  (question 2 of compile-share.md; not decided, they stay in the
  emulator here).
- Installing volamos: it is an optional tool of the developer's machine;
  the user installs volamos 0.25.0 into `PATH` ("Ich selbst", same round
  entry) and agents do not install it.
