# Measurements and the judgement of the trial (tasks 5.1, 5.3 to 5.5)

All figures from the build of commit feb20a113 (branch
`compilerlib-routine-linking` rebased onto main 4e16e9e6c, a clean
rebuild without warnings) against its prev build 4e16e9e6c (the state
before group 1), `PREV_NOTLARGER=ON`, `PREV_GROW` empty, `PREV_INTENDED`
the list of `prev-intended.md`, on 2026-12-13.

## The runs (task 5.1)

| Run | Result |
|---|---|
| `ctest --preset all` | 3338 tests, all passed |
| `ctest --preset bug-orig` | 26 tests, the 19 open original bugs fail on purpose (all REPRODUCED), 7 pass |
| `ctest --preset originals` | 1935 tests, 1933 passed; `bug_orig_utillib_taskname_a6__a6_kept_originals` fails (#1337, known: the original's cell crashes instead of halting), `bug_orig_blitzoslib_addbox_string_narrow__string_narrow_originals` ended by timeout once (48 s waiting for an emulator slot) and passes alone |

No result changed: every comparison with prev (executables, outputs,
errors, TED's files, library files) differs only in the listed
executables and `compilerlib.obj`, and every expected output is as
before. No executable is larger than prev's.

The guard of task 2.3 (`internalerr` in `libunitaddr` against placing a
unit while an expression tree is built, `asmlibs.c:1188`) did not fire:
no "Internal Error" in the output of any of the three runs, and a fired
guard would have ended a compile with an error where prev compiled (a
difference every prev comparison reports).

## The five CD programs (D9 item 1)

With the CD's libraries (`corpus_cd_prev`, the size column of the CD
table; the programs compiled as the table does, BEZIER1 with runtime
error checking):

| Program | prev | now | smaller by |
|---|---:|---:|---:|
| BEZIER1 | 45,916 | 44,108 | 1,808 |
| TURBOHOCKEY | 44,368 | 42,756 | 1,612 |
| DEFENDER | 95,420 | 93,740 | 1,680 |
| ZOMBIES | 74,156 | 72,816 | 1,340 |
| STARTREK | 95,084 | 93,336 | 1,748 |

With the port's libraries (`corpusrun cd` with `source=REL|OUT`, pass
files as `corpus_cd.pass` with `blitz2=`, `acidlibs=`, `deflibs=` of this
build and of prev; scratch, as in cd-size-top5-report section 1):

| Program | prev | now | smaller by |
|---|---:|---:|---:|
| BEZIER1 | 59,348 | 57,540 | 1,808 |
| TURBOHOCKEY | 60,060 | 58,448 | 1,612 |
| DEFENDER | 116,380 | 114,700 | 1,680 |
| ZOMBIES | 94,616 | 93,272 | 1,344 |
| STARTREK | 115,112 | 113,364 | 1,748 |

## Over the corpus and the CD (D9 item 2)

From the prev comparisons of the run `all` (sizes of the reports; every
differing executable, none larger):

| Set | sources | smaller | the same | saving: sum | range |
|---|---:|---:|---:|---:|---|
| CD (`corpus_cd_prev`, CD libraries) | 724 | 129 | 595 | 274,368 | 1,288 to 2,640 |
| corpus (`corpus`) | 74 | 17 | 57 | 40,648 | 1,668 to 2,680 |
| corpus with runtime error checking (`corpus_runerr`) | 74 | 17 | 57 | 40,968 | 1,672 to 2,704 |
| serial corpus (`corpus_serial`, `_runerr`) | | 1 + 1 | | 5,256 | 2,616, 2,640 |
| site examples (`site_examples_run`) | | 22 | | 51,208 | 1,296 to 2,684 |
| compiler and model tests (`blitz2_*_prev`, `regression_*_prev`) | | 142 | | 324,268 | 388 to 2,684 |
| `bug_orig_*_prev` | | 94 | | 203,432 | 1,356 to 2,680 |
| `corpus_exprmatrix_*_prev` | | 58 | | 105,124 | 1,516 to 2,552 |
| all | | 481 | | 1,045,272 | 388 to 2,704 |

(The three `ted_ab` entries have no size in the report.) The smallest
savings are programs that use many units (`expr-q48-paths`: 868 bytes;
`expr-nosave`: 388 and 408 bytes).

## Free memory on the A500 (D9 item 3)

`memory_a500` (run `originals`, `build/amiga/tests/memory/memory.txt`;
KB, chip + fast): the port against the original passes.

| Point | port | original |
|---|---:|---:|
| started | 289.1 | 261.3 |
| source loaded | 259.1 | 231.2 |
| after CREATE EXECUTABLE | 178.5 | 170.4 |

The port against prev: the same session (`tests/memory/memory.cmake`'s
script, a500, 512 KB chip + 512 KB slow, from the hard file), run by a
scratch copy of `memory.cmake` with `time` steps of `memdrv` added, three
sessions each, this build and prev (bytes; the free memory at the
points is the same in every session):

| Point | now | prev | now - prev |
|---|---:|---:|---:|
| started | 295,472 | 297,984 | -2,512 |
| source loaded | 264,704 | 267,216 | -2,512 |
| after CREATE EXECUTABLE | 182,184 | 182,120 | +64 |
| lowest during the compile (three sessions) | 177,464 / 176,304 / 176,736 | 176,672 / 176,672 / 176,240 | |
| the executable `memexe` | 126,216 | 128,788 | -2,572 |

The 2,512 bytes after the start are the larger programs: `blitz2-compiler`
234,564 bytes against 232,516 (text +1,916, data +300: the placement code
and the embedded unit table), `ted` 268,260 against 265,716.

## Compile time (D9 item 4)

Emulated time (`DateStamp`, ticks of 1/50 s) of the same sessions, from
the hard file:

| | now (3 sessions) | prev (3 sessions) |
|---|---|---|
| start (`Run blitz2` to the idle editor) | 382, 380, 380 | 382, 380, 380 |
| loading the source | 46, 48, 48 | 46, 48, 48 |
| CREATE EXECUTABLE | 89, 113, 93 | 91, 93, 113 |

From floppy: not measured. The memory test has no floppy session (the
spec `testing/memory-measurement` names one, `tests/memory/` does not
implement it), and a scratch attempt to format an ADF in the session
(Workbench 1.3 `Format` from the script) did not finish within its time
limit.

## Performance (task 5.4)

`ctest --preset perf` (25 tests): all within their budgets of
`tests/perf/budgets.txt`. The loops with Quick products and divisions
(cycles per call, budget in brackets):

| Command | cycles |
|---|---|
| bmath.qmul, qmulw, qmulc | 418.9 (426), 295.0 (301), 197.0 (202) |
| bmath.qdiv, qdivw, qndiv | 1886.1 (1907), 1992.0 (1996), 2273.5 (2299) |
| bmath.mixmul, mixmulw, mixmulc, mixmulh | 475.4 (483), 307.1 (311), 190.9 (196), 299.1 (305) |
| bmath.qqmul, qqmulw, qqmulc | 391.1 (399), 247.2 (251), 165.2 (170) |
| bmath.lqdiv, lqdivw | 1853.9 (1876), 490.6 (499) |
| bq48.lmulq, qmull, xldivq, wldivq, lndivq | 311.8 (318), 282.9 (291), 1913.7 (1916), 1890.5 (1913), 1953.6 (1976) |
| bcompilerlib.q48mul, q48div, q48divw, q48mod | 525.1 (533), 1785.6 (1795), 1087.4 (1102), 1489.2 (1506) |
| bcompilerlib.q48add, l2q48, q48floor, q48sat, f2l, f2q | 87.1 (91), 71.3 (75), 61.3 (67), 87.1 (91), 181.3 (187), 165.4 (170) |

`bcompilerlib` calls the entries with `SysJsr` (inline assembler), so its
loops also run the units of entries that compiled code does not call.

## The judgement of the trial (task 5.5, design D9)

| Criterion (D9) | Figure | Met |
|---|---|---|
| No result changes in `all`, `bug-orig`, `originals` | all: 3338 of 3338 passed; bug-orig: the 19 open bugs REPRODUCED as before; originals: only #1337 (known) and one timeout that passes alone | yes |
| No executable larger | 481 executables differ, all smaller (388 to 2,704 bytes); `PREV_NOTLARGER` found none larger | yes |
| Each of the five CD programs at least 1.3 KB smaller | BEZIER1 1,808, TURBOHOCKEY 1,612, DEFENDER 1,680, ZOMBIES 1,340, STARTREK 1,748 bytes (port's libraries: 1,808, 1,612, 1,680, 1,344, 1,748). ZOMBIES is the closest: 1,340 bytes is above 1.3 KB whether a KB is 1,000 bytes (1,300) or 1,024 bytes (1,331.2), by 40 and 8.8 bytes | yes (ZOMBIES by 8.8 bytes with KB = 1,024) |
| Compile time within noise | start 382/380/380 ticks both; CREATE EXECUTABLE 89/113/93 against 91/93/113 ticks (the same spread); from the hard file only, floppy not measured | yes (hard file); floppy open |
| `memory_a500` not worse | the test `memory_a500` (port against the original) passes; against prev: 2,512 bytes less free memory after the start and with the source loaded, 64 bytes more after CREATE EXECUTABLE | against the original yes; against prev **no** (-2,512 bytes at two of three points) |

Four criteria are met; the memory criterion is met against the original
(the test `memory_a500`) but not against prev: the compiler and TED grew
by the placement code and the unit table (about 2 KB each), more than
the smaller executable gives back during the compile (+64 bytes after
CREATE EXECUTABLE). Which reading D9 means is a question for the user.

## The user's decision and the state of the merge (2026-12-28)

The user accepted the lower free memory as necessary, also as a feasibility
study for later function level linking of the acidlibs
(`rounds/issues-2026-12/decisions.md`).

The figures above are of 2026-12-13. The branch merged with main b8bf5001f,
a clean rebuild without warnings, against that prev build
(`PREV_NOTLARGER=ON`, `PREV_GROW` empty, the list of `prev-intended.md`):

| Run | Result |
|---|---|
| `all` | 3713 of 3714 passed; `compiler_selftest_lost_intended_prev` ended by timeout under load and passes alone (three runs) |
| `bug-orig` | the 19 open original bugs fail on purpose, 7 pass |
| `originals` | 2179 of 2180 passed; `memory_a500` missed main's reference values by 2,376, 2,400 and 1,056 bytes, the accepted cost; its values are lowered in a commit of their own |
| `perf` | 31 of 32 passed; `perf_bselect` over budget in `bytec5` and `default`, alone in `floatv5`: these take one of two values from run to run, main's build exceeds the budget of `floatv5` too (187.5 against 185); budgets corrected in a commit of their own |
| the coverage configuration | builds; the tests of the units pass, `libunits_files` is left out there (gcov's counters are units too) |

After the corrections `host` (278) and the affected tests (51) pass.

The test `units-directmode-linked` expected that a line that failed in
direct mode still assigns its variable; since #1445 the line ends at the
error, in main as well.
