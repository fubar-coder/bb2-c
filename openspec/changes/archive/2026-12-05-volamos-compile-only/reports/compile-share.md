# Option B (compile on the host under volamos): how much of a test run it saves

Date 2026-12-04. Repository main = 9fd1f586e. From existing data only, no
emulator run. Analysis scripts were throw-away (scratchpad), nothing in the
repository changed.

## Short answer

| Run | Today | With B (estimate) | Saving |
|---|---|---|---|
| `ctest --preset all`, build without prev (measured run) | 17.9 min (1071.57 s) | 14.5 to 16.5 min, expected about 15.5 | 1.3 to 3.6 min (7 to 20 %), expected about 2.5 |
| `ctest --preset all`, build with `BLITZ2_PREV=ON` (the run before a push) | about 22.5 min (estimate, not measured today) | 15 to 18.5 min | 4.5 to 7.5 min (20 to 33 %) |
| `ctest --preset originals` | 21.8 min (1310.62 s) | 20 to 21.8 min, if the originals' compiles move at all | 0 to 2 min; recommended: leave as it is |
| `ctest --preset bug-orig` | 13.6 s | the same | none (4 sessions with a compile) |
| `ctest -R rianim` (22 case tests, each alone) | about 6 to 10 s (guess from 22 sessions of 2.2 to 3.3 s on 8 slots) | the same minus < 1 s | none |

The reason for the small numbers: **a compile is 0.16 to 0.4 s of a session
that costs 1.4 to 3.0 s to start.** A test that still runs its program keeps
its session and saves only the compile, 9 to 17 % of the session. What pays
is a session that disappears: the compile-only tests. Without a prev build
`all` has few of them (about 110 sessions of small tests plus two batch
groups); with a prev build there are about 680 more tests (`*_prev`), all
compile-only, and they are most of the saving.

Batches gain nothing: volamos' interpreter needs 50 s CPU for the 74 corpus
sources (spike), Amiberry's JIT 3.8 s for 71 (measured below). The corpus
passes, `corpus_cd*` and `ab3_bb2_equivalence*` are better left in the
emulator unless the host compile is spread over idle CPUs; the estimates
say which figure includes them.

## Data

| Data | What it is | Limits |
|---|---|---|
| `/tmp/claude-1000/s/757117953881/scratchpad/accept/all.log` (2026-12-04 13:05 to 13:23) | the newest `all` run: 2503 tests, 100 % passed, 33 skipped, `Total Test time (real) = 1071.57 sec`, label `emulator` 14855.81 sec*proc (2259 tests) | another session's scratchpad (tmpfs, not kept); per-test duration only (output on failure), a duration includes the wait for a slot; `build/amiga/junit-all.xml` and `LastTest.log` of that run were replaced at 18:59 by an empty run, so there are **no `@stat` lines** (session time, wait) of it |
| the same directory, `originals.log`, `bug-orig.log` | 1766 tests in 1310.62 s (1 failed); 23 tests in 13.63 s | as above |
| `build/amiga/CMakeCache.txt` | `BLITZ2_PREV=OFF`, `CORPUS_PARALLEL=3`, `AB3_CLI_BLOCK=70` | the measured `all` run had **no prev build**: `prev_results` skipped, no `*_prev` test but the 16 selftests |
| `$XDG_RUNTIME_DIR/amiga-emulation-slots/max` | 8, written 2026-12-04 12:20 | so the run had 8 slots (16 CPUs, ctest with 16 jobs) |
| `tests/data/test-costs.txt` (9e27250af, 2026-11-23, one entry changed since) | per test the median sum of its warm sessions without the slot wait, whole seconds | covers 503 of the 1057 tests of the run that started a session; from runs of 2026-11-23 |
| `build/amiga/Testing/Temporary/CTestCostData.txt` | ctest's running average duration per test over all runs of the build directory | the only data on the `*_prev` tests of a prev build: 680 names (without selftests), sum of the averages 4005 s |
| 1061 retained session directories with `emu/snapshot.log` below `build/amiga` | `snapshot.log` (seconds since the supervisor started: `restore` = slot taken, `job started`, `done`), file times of `vol/out/blitz2.out` (compile end) and of the log (session end) | a biased sample: runs that did not pass or were kept. 729 warm one-cell sessions of the old-form bug-orig tests of 2026-11-07 and -11 (one compile, one run), 22 of the `all` run of today, 17 of the `originals` run, the corpus passes and `corpus_cd` of 2026-11-07/11. **No bundle session is retained.** |
| `corpusrun case --print-config` for the 3813 case tests (host only, 6 ms each, starts nothing) | cells, machines, `wrap`, `editor-run`, `jobline`, assertions per test | - |
| `ctest --test-dir build/amiga --show-only=json-v1` | commands and labels of the 4516 registered tests | may have rewritten the already empty `LastTest.log`; a ctest run of someone else touched the directory at 19:54 |

## Method and its error

* **Session phases.** `start` = `job started` minus the first line of
  `snapshot.log` (the slot is taken there; the time before it is the wait);
  `job` = `done` minus `job started`; compile end = the newest
  `blitz2.out` of the session's cells; `compile` = compile end minus the
  absolute job start (mtime of `snapshot.log` minus `job`); `run` = the
  rest. After `done` Amiberry needs about 0.2 s more to end (seen in two
  sessions; the slot is held until then).
* **Error.** The supervisor polls: `job started` and `done` come in steps
  of 0.1 s, so one session's compile time is right to about +-0.1 s (on
  0.16 to 0.4 s); the medians and sums over hundreds of sessions are good
  to a few hundredths. `blitz2.out`'s time includes the `rc=` line the
  shell appends. 7 of 736 sessions gave a negative compile time (a job of
  0.0 s by the log) and are left out. The sample is biased towards tests
  that failed or hung, so its sums have a long tail (one compile of 62 s);
  medians and the sessions with a job under 5 s are given beside the sums.
* **Slot-seconds.** No log has the session times of the measured run. The
  sum of slot-seconds is built from `test-costs.txt` where a test has an
  entry and from the group's average or ctest duration where it has none;
  it is an estimate (4800 to 6000 slot-seconds, of 8573 that 8 slots offer
  in 1071 s). The sessions of the run itself started slower (median 1.9 s
  against 1.46 s in November), so the real figure is higher; the waits
  (a bundle's median ctest duration is 21 s for a session of 4.5 s; waits
  of 100 to 210 s in the retained logs) show that the slots were full most
  of the time.
* **Wall time.** 15548 test-seconds in 1071 s are 14.5 of the 16 ctest
  jobs busy, about half of them waiting for a slot. So the run is bound by
  the slots, and a change of the slot-seconds changes the wall time by
  about the same share. That holds only while the host has CPU for the
  volamos compiles beside 8 emulators (16 threads, a notebook); the lower
  ends of the ranges assume it has none to spare, i.e. only disappearing
  sessions count.

## Measured: what a session is made of

Warm sessions of one cell (one compile, one run):

| Sample | n | start (restore to job) | compile | run | compile share of the session |
|---|---|---|---|---|---|
| old-form bug-orig tests, 2026-11-07/11 | 729 | median 1.40 s, p90 1.80, mean 1.46 | median 0.16 s, p90 0.25, mean 0.32 (sum 236 s, one of 62 s) | median 0.12 s, mean 0.57 | 13.8 % of the sums, 8.9 % of the medians, 9.8 % over the 712 sessions with a job under 5 s |
| `all` run of today (model cases that were kept) | 22 | median 1.81 s, mean 1.93 | median 0.32 s, mean 0.41 | median 0.09 s | 17.0 % |
| `originals` run of today | 17 | median 1.50 s | median 0.23 s | median 0.09 s | 11.8 % |

A compile-only session (69 of the 729: no run output) took 1.38 s on
average, almost all of it the start.

Batches (2026-11-07/11, light load):

| Session | Sources | start | compile | run |
|---|---|---|---|---|
| `corpus`, per configuration | 71 | 6.1 s (cold) | 3.8 s | 17.5 s |
| `corpus_runerr`, per configuration | 135 | 1.9 s | 13.3 to 14.1 s | 23.7 s |
| `corpus_req` | 3 | 1.9 s | 0.5 s | 16.6 s |
| `corpus_serial`, `_runerr` | 1 | 4.5 to 6.3 s (cold) | 0.3 to 0.4 s | 1.5 s |
| `corpus_cd`, `corpus_cd_ab3`: 3 workers each | 724 | 1.7 s | 31 to 33 s per worker, no run | - |

The spike's "about 33 s to `compile.done`" for the corpus was measured
under load today; the retained session of November has 3.8 s. Either way
volamos (67 s wall, 50 s CPU, serial) is slower for a batch.

Bundles: 82 bundle tests, 1250 member cells, one session each (grouped by
`--print-config`: every bundle has one session key and at most 16 cells).
The 28 bundles with a measured COST have 125 s for 442 cells: 4.5 s per
session, about 0.18 s per cell for compile and run after the start. How
that splits is not measured; with the one-cell shares (compile 55 to 75 %
of the job) a bundle's compile is 1.4 to 2.3 s, 30 to 50 % of its session.

## Per test group: the `all` run of 2026-12-04 (no prev build)

Slot-s = sum of the measured COST where there is one, else an estimate
(marked ~). "Compile in the sessions" is what B could take out of sessions
that stay; "sessions that go" need no emulator at all with B.

| Group | Tests | Sessions | ctest s (with waits) | Slot-s | Compile in the sessions | Sessions that go with B |
|---|---|---|---|---|---|---|
| model case tests served from a bundle (`blitz2_*`, `bug_orig_*`, `regression_*`, `ab3_*`, `corpus_exprmatrix_*`) | 1230 | 0 | 93 | 0 | - | - |
| bundles (`*_bundle_N`) | 82 | 82 | 2181 | ~370 (28 measured: 125) | 115 to 190 s (30 to 50 %) | 0 |
| model case tests run alone | 765 (+25 skipped) | ~770 (926 cells) | 5827 | ~1880 (388 measured: 952) | 120 to 300 s (9 to 17 %) for the ~740 cells that can move | 81 sessions, 160 to 230 s |
| model prev selftests (`blitz2_selftest_model_*_prev`) | 6 | ~14 | 496 | 144 | all | all, 144 s |
| `ab3_bb2_equivalence`, `_runerr` (808 sources, 2 compilers, `run=off`) | 2 | 4 or more (parallel=3) | 892 | 310 | all (compile only) | all, 310 s, a batch |
| `corpus_cd`, `corpus_cd_ab3` (724 sources, compile only) | 2 | 6 | 775 | 171 (6 x 33 s by the retained logs: 200) | all | all, 171 s, a batch |
| `corpus`, `corpus_runerr`, `corpus_req`, `corpus_serial`, `_runerr` | 5 | 5 | 246 | ~165 (156 measured) | about 20 s (12 %) | 0 |
| `site_examples_*` (2 of them selftests with broken input) | 8 | 8 or more | 45 | 37 | compile groups: all | 4 tests (`_compile*`), 20 s |
| other `corpusrun pass` (old-form `bug_orig_compiler_checklib_examine`) | 1 | 1 | 5 | 2 | < 1 s | 0 (inject wrap) |
| `tedab run` (TED A/B, TED bug-orig) | 43 | not known | 528 | 491 | none (no compile job of the runner) | 0 |
| CMake-script tests with the label emulator: `libs_emulator*`, `ab3_cli*`, `inject_*`, `wbrun_*`, `reqtrap*`, `patchflags*`, `lsclear*`, `host_emulator`, `corpusrun_bundle`, `compiler_selftest_*_prev`, `corpus_expect_*`, `*_parallel`, ... | 84 (+5 skipped) | not known | 4047 | ~1200 to 2400 (22 measured: 213) | `ab3_cli_1`/`_2` (200 compiles in 2 sessions, compile and run interleaved by the script; volamos needed 115 s for them, the whole emulator session 28 s): none | `compiler_selftest_*_prev` 8 tests 85 s, `corpus_cd_prev_check` 11 s |
| host tests (no label emulator) | 244 | 0 | 693 | 0 | - | - |
| **Total** | **2503** | about 1000 in the groups counted, more with the script tests | **15548** | **~4800 to 6000** | 235 to 490 s in small sessions | small tests 420 to 490 s, batches 481 s |

## What must keep compiling in the emulator

From `--print-config` of the 2020 case tests of `all` (list in the
appendix):

| Reason | Tests | Note |
|---|---|---|
| compiler through inject (`wrap`: allocation failures, tracking, alerts, datestamp) | 37 (33 in `bug-orig/compiler`) | the compile is the test; 17 of them have no run part |
| `editor-run = "on"` (Compile/Run inside blitz2 through tedstub) | 4 | compile and run are one process |
| `jobline` with `run=` | 3 | as above |
| machine a500 (68000, Kickstart 1.3) | 22 ran (+19 skipped a500/a500-204 cells) | volamos has 3.1 behaviour only; a library test's compile does not depend on the machine, a compiler test's may: decide per directory (3 in `tests/blitz2`, 3 in `regression`, 16 in `rwe`/`libs`) |
| machine a500-68010 | 2 | as above |
| machine a600 | 12 | as above |
| `uae` settings (24-bit addressing, no Z3 memory, cache off) | 15 | 1 is a compiler test (low memory); for the others only the run needs the setting |
| compile environment changed (`remove = blitz2/ted`, `defaultdbug`) | 3 | not checked under volamos |

Outside the model: the old-form passes with `wrap=` (`bug_orig_compiler_checklib_examine`),
all TED passes (blitz2 started by TED), `ab3_cli*` (the 4 cases with
`inject datestamp=`, and the script's interleaved layout), `inject_*`,
`corpus_serial*` only for the run. The originals' cells (`orig195`,
`orig210`, preset `originals`): the spike compiled 12 sources with BLITZ2
2.10; `orig195` was not tried, and 43 cells expect the original to hang
(`session == timeout`) or to crash in the compile, which is behaviour of
the emulated machine. Recommended: the side originals stays in the
emulator.

**Executables compared with recorded data** (they hold compile-time
addresses behind `TRAP #1` when compiled with runtime error checking):

| Test | Recorded | With B |
|---|---|---|
| `blitz2_cd_reference` (preset `originals`), `corpus_cd`, `corpus_cd_ab3`, `corpus_cd_prev*` | `tests/data/blitz2-cd.tsv`: size and SHA-256 with the trap blocks zeroed, 724 rows, from the original in the emulator; the reference check wants the table byte for byte, `corpus_cd` only reports another executable | equal only if the masking covers every such long; not checked under volamos. Keep `blitz2_cd_reference` in the emulator, or check the table once |
| `corpus_originals*` | nothing committed (the report's 12-digit hashes are information) | no effect |
| `ab3_cli` `SAME`/`HUNKS`, `ab3_bb2_equivalence*`, every prev comparison | nothing recorded: two compiles of one run are compared | valid if both compiles run under the same runtime (spike); never one side in the emulator and one under volamos |
| the model's queries | none on the executable (`compile`, `compile.log`, `compile.warnings`, `compile.rc`, `compile.inject`) | no effect; `compile.inject` needs the emulator (above) |
| `compiler-maxs-libjsr` (#335) | already left out of the prev comparison for its addresses | stays |

No test of the tree was found that holds a committed hash of an unmasked
runtime-error executable.

## The estimate

Assumptions: 8 slots; the run is bound by the slots (above), so the wall
time follows the slot-seconds; today's `all` = 1071.57 s on 4800 to 6000
slot-s; a small volamos compile 0.2 s wall / 0.165 s CPU, corpus-sized
sources 0.68 s CPU each (50 s for 74), up to 16 host jobs, which the
runners have anyway while they wait for a slot; the tests of the appendix
A1 stay as they are.

| Part of B | Slot-s saved | Host CPU added | Counted in |
|---|---|---|---|
| (a) sessions of small compile-only tests go: 81 model cases with a compile error, the 14 prev selftests, 4 site compile groups, `corpus_cd_prev_check` | 420 to 490 | < 60 s (the two hangstub selftests wait 30 s on the host instead of in a slot) | all three figures |
| (b) compile taken out of sessions that stay: ~740 cells of case tests run alone, 1250 bundle cells | 235 to 490 | about 330 s (1990 compiles x 0.165 s) | expected, maximum |
| (c) the compile-only batches go: `ab3_bb2_equivalence*` (3232 compiles), `corpus_cd*` (1448 compiles) | 481 | 1100 to 2300 s (0.2 to 0.3 s per driver, 0.3 to 0.9 s per CD source); the emulator needs about 480 s for them | maximum only |
| corpus passes with a run | 20 | 150 s or more | not counted: leave in the emulator |

* Minimum, (a) only, the host has no CPU to spare: 420/6000 to 490/4800 =
  7 to 10 %: **1.3 to 1.8 min**.
* Expected, (a) + (b): 655 to 980 slot-s = 11 to 20 %: **2.0 to 3.6 min**,
  `all` at 14.5 to 16 min.
* Maximum, (a) + (b) + (c) with the batch compiles spread over idle CPUs:
  19 to 30 %: 3.4 to 5.4 min. Not expected on this machine: 8 emulators and
  16 jobs already fill 16 threads, and (c) trades 480 slot-s for two to
  five times the CPU.

**With a prev build** (the acceptance run before a push): the registration
adds a `PREFIX_ID_prev` test per model source of `tests/blitz2`,
`tests/ab3/model`, `bug-orig/compiler`, `regression/compiler-*` and
`exprmatrix` (`cmake/basic-test-model.cmake:216-243`), plus
`corpus_cd_prev`, `corpus_cd_ab3_prev`, `compiler_prev`: 680 names in
`CTestCostData.txt` (275 `bug_orig_*`, 94 `corpus_exprmatrix_*`, 77
`blitz2_expr*`, ...), ctest durations 4005 s in sum, so about 4.6 min more
at the measured 14.5 busy jobs: `all` with prev is about 22.5 min (the 20
to 25 min of CLAUDE.md). Every one is compile only (`run=off`, clib and
prev each in a session of its own, once per combination of runtime errors
and overflow checking): two to four sessions of about 1.6 s for two to
four compiles of 0.2 s. With B they need no session, and both compiles of
a comparison run under volamos, which the spike found valid. Their host
cost: 680 tests x 2 to 8 compiles x 0.2 s, about 400 to 700 s CPU, or 0.5
to 1.5 min of wall time beside the emulator tests. Saving 3 to 4 min from
the prev part plus the 1.3 to 3.6 min above: **4.5 to 7.5 min, `all` with
prev at 15 to 18.5 min.** Not in the figure: the `prev` configuration of
the corpus passes and `ted_ab`'s `Pc` (they run programs and stay). The
number 680 is the count of names ctest ever ran in this build directory,
not a registration of today (no prev build is configured); today's count
can be higher (600 model sources match the `PREV` patterns, minus the
excluded ones).

**`originals`** (1766 tests, 1310.62 s, 20810 test-seconds): 1556 case
tests ran with 3048 cells in at least 1558 sessions (120 tests isolate
their original cells, so more); 960 measured COSTs sum to 4474 s, 4.7 s per
test, so about 7000 to 7500 slot-s in case tests, the rest TED (81
`tedab` tests, 3024 test-seconds) and the corpus. Compile in them: 3048
cells x 0.2 to 0.4 s = 600 to 1200 s, 6 to 12 %, 1.3 to 2.6 min if every
compile moved; no session would go (the port cells of a test still run).
The time of this preset is in the originals' hangs and timeouts, not in
compiles, and the originals' compile behaviour is what is recorded
there. Recommended: unchanged.

**`bug-orig`** (23 tests, 13.63 s): 10 library tests without a compile, 1
bundle and 3 case tests alone, 9 served: 4 sessions with a compile, < 1 s.

**A targeted run** (`ctest -R rianim`: 22 case tests, 22 cells, no bundle
by `-R`, 4 of them on other machines): 22 sessions of 2.2 to 3.3 s on 8
slots, 22 x 0.2 to 0.4 s of compile in them: under a second. A targeted
run gains only if its tests are compile only (`ctest -R _prev`, the
compile-error cases of `bug_orig_compiler_*`).

## What the coordinator must decide

1. Whether B is worth it for `all` without prev (about 2.5 of 18 min), or
   only as "compile-only tests need no emulator": the prev comparisons of
   the model (680 tests, 3 to 4 min of the run before a push) and the 81
   compile-error cases. That subset has nearly all of the gain and none of
   the cross-runtime risk (both sides of a comparison under volamos, no
   program run).
2. Whether compiles of library tests on a500/a600/68010 cells may move
   (the compile does not depend on the machine) or the machine of a cell
   also binds its compile.
3. `blitz2-cd.tsv`: check once whether the masked hashes come out equal
   under volamos before any `corpus_cd*` test moves; else leave the CD
   tests in the emulator (as a batch they gain nothing anyway).
4. A measured confirmation: the next acceptance run should keep
   `junit-all.xml` (`--output-junit junit-all-1.xml`); `testinfo stats`
   then gives the session times and waits this analysis had to estimate,
   and a run with `BLITZ2_PREV=ON` the real cost of the prev part.

## Appendix

### A1. Case tests of `all` whose compile must stay in the emulator (110, 19 of them skipped in the run)

* **wrap** (32): `blitz2_selftest_model_compile_inject`, `bug_orig_compiler_const_no_value__const_no_value`, `bug_orig_compiler_exe_pad_word__pad_word`, `bug_orig_compiler_fixtypes_nofields__constant_after_empty_type`, `bug_orig_compiler_incbin_leaks__incbin_leaks`, `bug_orig_compiler_incbin_leaks_readerr__incbin_leaks_readerr`, `bug_orig_compiler_insasm_size_byte__long_expression`, `bug_orig_compiler_libsnode_name__long_directory_name`, `bug_orig_compiler_loadalib_readerr__read_error`, `bug_orig_compiler_loadalib_relocread__reloc_read`, `bug_orig_compiler_macro_error_freemem__macro_error_freemem`, `bug_orig_compiler_macro_error_freemem_nested__macro_error_freemem_nested`, `bug_orig_compiler_macro_error_freemem_syntax__macro_error_freemem_syntax`, `bug_orig_compiler_macro_textlen_max__longest_text`, `bug_orig_compiler_macro_textlen_word__textlen_word`, `bug_orig_compiler_macro_uninit_free__uninit_free`, `bug_orig_compiler_macro_uninit_free_noend__uninit_free_noend`, `bug_orig_compiler_macrobuff_freemem__macrobuf_freemem`, `bug_orig_compiler_macrobuff_freemem_large__macrobuf_freemem_large`, `bug_orig_compiler_newtype_self_field__self_field`, `bug_orig_compiler_newtype_self_field_untyped__self_field_untyped`, `bug_orig_compiler_optreqprep_allocmem__optreq_alloc`, `bug_orig_compiler_pushdo_error_leak__pushdo_error`, `bug_orig_compiler_pushput_leak__pushput_leak`, `bug_orig_compiler_resconsts_last_next__resident_constant`, `bug_orig_compiler_resident_stale_bytes__stale_bytes`, `bug_orig_compiler_wb_currentdir__wb_currentdir`, `bug_orig_compiler_wb_exit_permit__wb_exit_permit`, `bug_orig_compiler_wb_info_progfile__wb_info_progfile`, `bug_orig_compiler_wb_info_shortread__wb_info_shortread`, `regression_compiler_macrobuff_nomem__old_buffer`, `regression_compiler_macrobuff_nomem_limit__macrobuf_limit`
* **machine:a500** (22): `blitz2_expr_tsr_quick_to_float__edges`, `blitz2_expr_tsr_quick_to_float__random`, `blitz2_expr_tsr_quick_to_float__rounding`, `bug_orig_deflibs_init_endless_retry__runs`, `bug_orig_riapplib_v36_calls__kickstart_13`, `bug_orig_ricompactdisclib_v36_calls__open_fails`, `bug_orig_ridisasmlib_odd_a3_address_error__odd_target`, `bug_orig_ridoslib_v36_calls__kickstart_1_3`, `bug_orig_rilesdebuglib_findvolume_value__volumes`, `bug_orig_rilesdebuglib_gethexadr_odd__odd_address`, `bug_orig_rilesdebuglib_lowmem_signed__high_addresses`, `bug_orig_rimapshapeslib_kick13_allocvec__kickstart_13`, `bug_orig_rimisclib_v36_ezrequest__kickstart_13`, `bug_orig_rimisclib_v36_ezrequest_gadgets__three_gadgets`, `bug_orig_rimisclib_v36_progpath__kickstart_13`, `bug_orig_risortlib_finit_closelibrary_unchecked__finit_closelibrary`, `bug_orig_risoundlib2_v36_calls__start_and_open`, `bug_orig_ritrackdisklib_disk_nonchip_nomem__no_chip_memory`, `bug_orig_ritrackdisklib_v36_calls__runs`, `regression_ciatrklib_load_open_fails__load_directory`, `regression_compiler_expr_depth__deep_expressions`, `regression_compiler_expr_depth_prec__depth_prec`
* **machine:a500,machine:a500-204** (19): `bug_orig_ciatrklib_v36_calls__load_module`, `bug_orig_popupwinlib_v36_calls__start_and_init`, `bug_orig_popupwinlib_v36_menu__menu_window`, `bug_orig_riamosfunclib_v36_caches__v36_caches`, `bug_orig_riamosfunclib_v36_doslist__v36_doslist`, `bug_orig_riarexxlib_v36_calls__own_port`, `bug_orig_rilesdebuglib_v36_calls__find_volume`, `bug_orig_ristonecrackerlib_v36_calls__stcload_v36`, `bug_orig_ritooltypeslib_v36_calls__icons`, `bug_orig_ritrackdisklib_disk_bootprog__boot_block`, `bug_orig_ritrackdisklib_disk_flush__flush`, `bug_orig_ritrackdisklib_disk_formattrack__format_tracks`, `bug_orig_ritrackdisklib_disk_motor__motor_state`, `bug_orig_ritrackdisklib_disk_nonchip__non_chip_buffers`, `bug_orig_ritrackdisklib_disk_writeboot_bootdata__bootdata`, `bug_orig_ritrackdisklib_disk_writeboot_default__default_block`, `bug_orig_riwbspritelib_v39_calls__sprites`, `bug_orig_riwbspritelib_v39_shape_too_big__wide_shape`, `regression_ritrackdisklib_floppy_key__floppy_in_df1`
* **uae** (13): `bug_orig_blitzcoplib_maxslice_zero__no_slices`, `bug_orig_ciatrklib_decode_chip_signed__decode_high`, `bug_orig_riamosfunclib_count_zero__count_zero`, `bug_orig_ricompactdisclib_cdstatus_cdinfo_short__cdinfo`, `bug_orig_ricompactdisclib_opencd_scsiflag_kept__flag_kept`, `bug_orig_ricompactdisclib_opencd_while_open_leak__second_open`, `bug_orig_ricompactdisclib_playtrack_result__play`, `bug_orig_ricompactdisclib_playtrack_scsi_test_values__tracks`, `bug_orig_ricompactdisclib_readtoc_unchecked__no_answer`, `bug_orig_ricompactdisclib_toc_without_readtoc__no_toc`, `bug_orig_ricompactdisclib_toc_without_readtoc__scsi_toc`, `bug_orig_ricompactdisclib_tracklength_range__track3`, `bug_orig_sortlib_string_null__unassigned_elements`
* **machine:a600** (11): `bug_orig_rianimlib_anim7_odd_data_offset_68000__odd_data_offset`, `bug_orig_rianimlib_chunk_odd_address_68000__odd_address`, `bug_orig_rianimlib_nextframe_odd_offset_anim7_68000__odd_offset`, `bug_orig_rianimlib_nextframe_odd_x_anim7_68000__odd_x`, `bug_orig_riapplib_finit_slot_offset__slot_one_left`, `bug_orig_ribbmaplib_odd_chunk_length_68000__odd_length_chunk_68000`, `bug_orig_ridisplaylib_cmove_absolute_addresses_68000__moves_on_68000`, `bug_orig_rievallib_indirect_odd_long__odd_address`, `bug_orig_rifastseriallib_divul_68000__init_on_68000`, `bug_orig_rishapeslib_lecludgeshapes_odd_cmap_68000__odd_cmap`, `bug_orig_risortlib_priority_odd_read__odd_read`
* **editor-run** (3): `blitz2_selftest_model_editor_run`, `blitz2_selftest_model_editor_run_hang`, `regression_debuglib_setint_runtime_error__setint_error`
* **wrap,jobline-run** (2): `bug_orig_compiler_createproc_fail__createproc_fail`, `bug_orig_rishapeslib_cludged_shape_pop__cludged_shape_pop`
* **machine:a500-68010** (2): `bug_orig_multi_68010_vbr__moved_vbr`, `bug_orig_riseriallib_vbr__vbr`
* **jobline-run** (1): `bug_orig_compiler_data_pad_byte__data_pad_byte`
* **wrap,uae** (1): `bug_orig_compiler_flushlibs_leak__flushlibs_leak`
* **env** (1): `bug_orig_compiler_loaddmod_pointer__loaddmod_pointer`
* **wrap,env** (1): `bug_orig_compiler_wbexit_returncode__wbexit_returncode`
* **wrap,editor-run,env** (1): `bug_orig_dhandlerlib_no_cache_flush__debug_proc`
* **machine:a600,uae** (1): `bug_orig_ricompactdisclib_playtrack_scsi_odd__play_scsi`

### A2. Case tests of `all` with no run part on the side port (98; `asserts.end.run = "not exists"`)

Sessions that would disappear (81): `ab3_literal_whole_overflow__whole_overflow`, `blitz2_asm_short_range_back__range_back`, `blitz2_asm_short_range_fwd__range_fwd`, `blitz2_asm_short_zero__zero`, `blitz2_expr_tsr_div0_trap__byte`, `blitz2_expr_tsr_div0_trap__float`, `blitz2_expr_tsr_div0_trap__mod_byte`, `blitz2_expr_tsr_div0_trap__mod_quick`, `blitz2_expr_tsr_div0_trap__mod_wide`, `blitz2_expr_tsr_div0_trap__mod_word`, `blitz2_expr_tsr_div0_trap__whole_quotient_float`, `blitz2_expr_tsr_div0_trap__word`, `blitz2_expr_tsr_div0_trap__word_print`, `blitz2_literal_data_quick_below__data_below`, `blitz2_literal_data_quick_beyond__data_beyond`, `blitz2_literal_data_quick_big__data_big`, `blitz2_literal_point_beyond_float__beyond_float`, `blitz2_literal_q48_const_bitop__bit_operator`, `blitz2_literal_stray__stray`, `blitz2_literal_stray_expr__stray_expr`, `blitz2_literal_whole_beyond_48__beyond_48`, `blitz2_literal_whole_overflow__whole_overflow`, `blitz2_stop_off__stop_off`, `bug_orig_compiler_compare_right_operand_refused__compare_right_operand`, `bug_orig_compiler_compare_right_operand_refused_const__compare_right_float_constant`, `bug_orig_compiler_compare_right_operand_refused_const_long__compare_right_float_constant_long`, `bug_orig_compiler_compare_right_operand_refused_const_param__compare_right_float_constant_param`, `bug_orig_compiler_compare_right_operand_refused_const_shift__compare_right_shifted_constant`, `bug_orig_compiler_const0_label__const0_label`, `bug_orig_compiler_const_emptyname__const_emptyname`, `bug_orig_compiler_constdiv_byte__constdiv_byte`, `bug_orig_compiler_constdiv_const__constdiv_const`, `bug_orig_compiler_constdiv_float__constdiv_float`, `bug_orig_compiler_constdiv_long__constdiv_long`, `bug_orig_compiler_constdiv_mod_long__constdiv_mod_long`, `bug_orig_compiler_constdiv_mod_word__constdiv_mod_word`, `bug_orig_compiler_constdiv_quick__constdiv_quick`, `bug_orig_compiler_constdiv_word__constdiv_word`, `bug_orig_compiler_copyconst_dc__copyconst_dc`, `bug_orig_compiler_copyconst_dest__copyconst_dest`, `bug_orig_compiler_copyconst_local__copyconst_local`, `bug_orig_compiler_copyconst_overflow__copyconst_overflow`, `bug_orig_compiler_copyconst_source__copyconst_source`, `bug_orig_compiler_dcb_negative__dcb_negative`, `bug_orig_compiler_findlab_emptyname__findlab_emptyname`, `bug_orig_compiler_findlab_emptyname_goto__findlab_emptyname_goto`, `bug_orig_compiler_for_global_string__for_global_string`, `bug_orig_compiler_incdir_overflow__incdir_overflow`, `bug_orig_compiler_incdir_quote_garbage__quote_garbage`, `bug_orig_compiler_include_quote_colon__include_quote_colon`, `bug_orig_compiler_loadres_clash_werror__first_value`, `bug_orig_compiler_macrobuff_size_small__macrobuf_small`, `bug_orig_compiler_makeiname_namebuff__namebuff`, `bug_orig_compiler_makename_overflow__makename_overflow`, `bug_orig_compiler_newtype_field_count_negative__count_negative`, `bug_orig_compiler_newtype_field_count_word__count_word`, `bug_orig_compiler_newtype_forward_cycle3__three_types`, `bug_orig_compiler_newtype_forward_cycle__cycle_two`, `bug_orig_compiler_newtype_forward_early_dim__early_dim`, `bug_orig_compiler_newtype_forward_early_field__early_field`, `bug_orig_compiler_newtype_forward_early_local__early_local`, `bug_orig_compiler_newtype_forward_early_sizeof__early_sizeof`, `bug_orig_compiler_newtype_forward_undefined__undefined`, `bug_orig_compiler_operand_beyond_d7__beyond_d7`, `bug_orig_compiler_operand_beyond_d7_arg7__arg7`, `bug_orig_compiler_operand_beyond_d7_const__const7`, `bug_orig_compiler_operand_beyond_d7_word__word7`, `bug_orig_compiler_procend_kind__endstatement_in_function`, `bug_orig_compiler_procend_kind_endfunc__endfunc_in_statement`, `bug_orig_compiler_procend_kind_funcret__funcret_in_statement`, `bug_orig_compiler_procend_kind_stateret__stateret_in_function`, `bug_orig_compiler_usepath_overflow__usepath_long`, `bug_orig_compiler_whole_literal_wrap__whole_wrap`, `bug_orig_compiler_whole_literal_wrap_byte__whole_wrap_byte`, `bug_orig_compiler_whole_literal_wrap_const__whole_wrap_const`, `bug_orig_compiler_whole_literal_wrap_data__whole_wrap_data`, `bug_orig_compiler_whole_literal_wrap_long__whole_wrap_long`, `bug_orig_speaklib_finit_without_init__init_failed`, `regression_compiler_data_quick_over__quick_over`, `regression_ldivlib_div0_check_const__div0_const`, `regression_wbstartuplib_without_wbstartup__child`

Compile through inject, stay (17): `bug_orig_compiler_incbin_leaks__incbin_leaks`, `bug_orig_compiler_incbin_leaks_readerr__incbin_leaks_readerr`, `bug_orig_compiler_loadalib_relocread__reloc_read`, `bug_orig_compiler_macro_error_freemem__macro_error_freemem`, `bug_orig_compiler_macro_error_freemem_nested__macro_error_freemem_nested`, `bug_orig_compiler_macro_error_freemem_syntax__macro_error_freemem_syntax`, `bug_orig_compiler_macro_textlen_word__textlen_word`, `bug_orig_compiler_macro_uninit_free__uninit_free`, `bug_orig_compiler_macro_uninit_free_noend__uninit_free_noend`, `bug_orig_compiler_newtype_self_field__self_field`, `bug_orig_compiler_newtype_self_field_untyped__self_field_untyped`, `bug_orig_compiler_optreqprep_allocmem__optreq_alloc`, `bug_orig_compiler_pushdo_error_leak__pushdo_error`, `bug_orig_compiler_wb_info_progfile__wb_info_progfile`, `bug_orig_compiler_wbexit_returncode__wbexit_returncode`, `regression_compiler_expr_depth_prec__depth_prec`, `regression_compiler_macrobuff_nomem_limit__macrobuf_limit`
