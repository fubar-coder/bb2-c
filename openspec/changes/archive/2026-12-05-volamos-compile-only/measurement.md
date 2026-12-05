# Measurement and checks

## volamos 0.25.0

Task 1.1, 2026-12-04, the volamos the user installed (`~/.local/bin/volamos`,
found through `PATH`).

`volamos --version` (exit 0) prints one line:

```
volamos 0.25.0
```

This is the line D5 parses: the first `X.Y.Z` of the first line,
`0.25.0`, at the minimum `VOLAMOS_VERSION_MIN` (no upper bound).

`volamos --help` (exit 0), the parts the change uses (quoted):

```
Usage: volamos [OPTIONS] <program> [GUEST_ARGS]...

  -V, --volume <NAME:hostdir>
          Map an Amiga volume NAME: onto a host directory (repeatable)

  -a, --assign <NAME:target[+target...]>
          Assign NAME: to one or more Amiga path targets, joined with '+' for a multi-assign search order (repeatable).

      --cwd <AMIGAPATH>
          Initial guest current directory. Default: the first -V volume's root if any -V was given, else the first -a assign's root, else "root:" (relying on --auto-assign to resolve it).

      --volumes-dir <HOSTDIR>
          Where the default SYS: volume lives on the host (default ~/.volamos.d/volumes); ignored with --no-defaults.

      --stack <SIZE>
          Guest stack size in bytes (default 65536); SIZE may be suffixed K (KiB) or M (MiB), e.g. 256K. Values below the runtime's minimum are silently clamped up to it, mirroring real AmigaOS's own stack-size clamp.

      --timeout <SECONDS>
          Stop the run after SECONDS of host (wall-clock) time, fractions allowed. volamos prints where the program was and exits 97, so a harness can tell a run that took too long from one that failed. A program blocked in a host call (reading the console, waiting on a socket) is ended a second later without the guest location.

      --no-config
          Read no config file at all: neither ./.volamos, <program-dir>/.volamos nor ~/.volamos. Only this command line and the built-in defaults apply, which makes a run reproducible on another machine.
```

The head of the help: "volamos exits with the guest program's own exit
code." Exit statuses measured beside the help:

| Call | Exit |
|---|---|
| `volamos --version`, `volamos --help` | 0 |
| a guest program | its own return code |
| `--timeout` or `--max-instructions` reached | 97 (help) |
| `volamos /nonexistent` (no program to load) | 98 |
| `volamos` without a program, `volamos --bogus x` (an unknown option) | 2 (the argument parser) |

The last row is not in D7: an argument list that this volamos refuses
ends with 2, which D7 reads as the compiler's return code 2. blitz2 and
tedstub return 0, 5, 10 or 20 and the argument lists are fixed in the
code, so such a run gives a compile without its RESULT line and the test
fails visibly (not silently passes); a later volamos that drops an option
the change uses would show up that way.

## Host limits

The rework after the full run of task 6.1 (round entries "2026-12-04
Large compiles stay in the emulator; a short host limit as a safety net"
and "2026-12-05 A limit on concurrent host compiles").

### The full run under load

The `all` run with volamos (2026-12-04, 23:10 to 23:32, ctest `-j16`,
emulator slot limit 8): 1377 host compiles, median 0.91 s, p90 7.41 s,
max 65 s; the 162 over 5 s took 3058 of their 4269 s, almost all of them
`corpus_exprmatrix_*_agree*` passes. The emulator sessions of the same
run: 1084, session p10/p50/p90 2.51/3.42/8.35 s, slot wait
p50/p75/p90 0.75/3.50/10.0 s, mean 4.95 s.
`corpus_exprmatrix_i2_i_c_agree_01_prev` hit its 90 s limit under
volamos in both configurations (`end=timeout`, the test failed).

### Quiet machine, the same compiles in both runtimes

2026-12-05, 1-minute load 2.8 to 3.1 during every compile (nothing else
running; AMD Ryzen 9 6900HS, 8 cores, 16 threads), the sample one test
after the other, first all with volamos, then all with `BB2C_VOLAMOS=0`.
Bytes: the tokenised source the pass compiles (the model's driver); R:
runtime error checking on. Times per configuration (clib / prev); the
emulator sessions all started from a warm snapshot (`snapshot=restored`),
wait 0.

| Test (`corpus_exprmatrix_` left out) | Bytes | R | volamos s | emulator s |
|---|---:|:-:|---:|---:|
| `i1_j_c_fix1177_01_prev` | 2591 | R | 0.10 / 0.10 | 1.30 / 1.32 |
| `bug_orig_compiler_float_condition_prev` | 4387 | | 0.27 / 0.27 | 1.42 / 1.31 |
| `i2_i_u_base_01_prev` | 7299 | | 0.79 / 0.79 | 1.50 / 1.52 |
| `pw_b_base_01_prev` | 15241 | | 1.75 / 1.73 | 1.92 / 1.82 |
| `i1_i_c_base_01_prev` | 16758 | R | 1.51 / 1.52 | 1.81 / 1.71 |
| `i2_j_c_base_01_prev` | 19596 | R | 2.06 / 2.05 | 1.81 / 1.81 |
| `i2_i_u_agree_01_prev` | 32393 | | 4.32 / 4.31 | 2.21 / 2.21 |
| `pw_b_agree_01_prev` | 34652 | | 4.34 / 4.35 | 2.33 / 2.31 |
| `pf_a_agree_01_prev` | 46281 | | 4.62 / 4.63 | 2.72 / 2.71 |
| `if_a_agree_01_prev` | 54574 | | 7.28 / 7.21 | 2.64 / 2.62 |
| `i1_j_c_agree_01_prev` | 96226 | R | 11.80 / 11.77 | 4.02 / 3.93 |
| `i2_i_c_agree_01_prev` | 101696 | R | 13.21 / 14.05 | 4.34 / 4.33 |
| `blitz2_asm_short_zero__zero` (a compile-only cell) | | | 0.06 | 1.72 (`single`) |
| `ab3_literal_whole_overflow__whole_overflow` (a cell) | | | 0.14 | 3.27 (`first-save`) |

`bug_orig_compiler_checklib_examine_prev`, `bug_orig_compiler_macro_textlen_max_prev`
and `_word_prev` compiled in the emulator in both modes (`wrap`, a compiler
through inject: D3).

What predicts the time:

- volamos: about 0.13 s per KiB of source (0.10 to 0.14), nearly
  proportional, a little more for the largest; the source's size is the
  predictor.
- Runtime error checking does not make a compile slower per byte (16758
  bytes R 1.51 s against 15241 bytes 1.75 s; 96226 bytes R 0.123 s/KiB
  against 54574 bytes 0.133 s/KiB): no weight for it.
- The emulator: about 1.25 s (the restore of the snapshot, the job) plus
  0.03 s per KiB; the JIT compiles about four times faster than volamos'
  interpreter.
- The number of sources does not apply (D3 allows one); the measured COST
  (`tests/data/test-costs.txt`) has no lines for the `corpus_exprmatrix_*_prev`
  tests and is not known before a test's first measured run, so the rule
  uses the source's size, which the runner reads before the compile.
- Under load both slow down, volamos more: `i2_i_c_agree_01_prev` 13 to
  14 s quiet against 62 to 65 s in the full run (4.7x), its emulator
  session 4.3 s against 8 to 12 s (2 to 3x); `pf_a_agree_01_prev` 4.6 s
  against 20 to 27 s.

### The break-even and the size limit (a)

Host time 0.13 s/KiB against an emulator session of 1.25 s + 0.03 s/KiB
plus the slot wait w:

| Case | Break-even |
|---|---|
| quiet, no wait (w = 0) | about 12.5 KiB (measured: 15 to 17 KB equal, 19.6 KB the emulator faster) |
| quiet, the full run's median wait (w = 0.75 s) | about 20 KiB |
| the full run's load (volamos 4.7x, emulator 2.5x) and its mean wait (w = 4.95 s) | about 15 KiB |

`CORPUS_HOST_MAX_BYTES` = 16384 (16 KiB) in `tests/corpus/runner/corpus.h`:
a source of more bytes compiles in the emulator, with or without runtime
error checking (`corpus_host_refusal`: "a source of N bytes, over the
host's 16384"). Below it volamos is as fast or faster in every case of the
table, and it takes no emulator slot. Of the sample above, the 8 passes
from `i2_j_c_base_01_prev` on stay in the emulator.

### The host time limit (b)

`CORPUS_HOST_LIMIT` = 20 s (pass key `host_limit=`): the largest source
the host takes (16 KiB) compiles in about 2 s quiet and about 10 s under
the full run's load (4.7x); 20 s is twice that and far below the
sessions' limits (90 s for the model's comparisons, 300 s for the old
form). A volamos call still running then is stopped
(`VOLAMOS_SLOW`) and the pass compiles in the emulator, one line
`corpus: CONFIG: volamos stopped (longer than the host limit of 20 s): the
pass compiles in the emulator`; a host compile no longer ends a test with
`end=timeout` when the session's limit is above 20 s. volamos' own
`--timeout` stays the session's limit (97 = `timeout`).

### The host slots

The analyst's sweep (2026-12-05): with all 16 logical CPUs busy Amiberry
needs about 5 times the CPU time for the same work (SMT, the notebook's
clock); the volamos times under load above show the same factor. The
emulator sessions have a slot limit (here 8, the file `max` of the slot
directory = the 8 cores); the host compiles had none. They now take a
slot of their own (`volamos_slot_take`: the flock slots of
`amiga_emulation_slot` in `$XDG_RUNTIME_DIR/volamos-slots`), and the time
until a configuration has its slot is the `wait` of its `@stat` line
(checked: `BB2C_VOLAMOS_MAX=1`, a pass of two configurations, prev
`wait=2.66` after clib's 2.66 s).

`VOLAMOS_SLOTS_DEFAULT` = 2 (`tools/lib/volamos/volamos.h`; changed by
`BB2C_VOLAMOS_MAX`, 0 = no limit, or by the file `max` of the slot
directory). A volamos call keeps one core busy; the compiles under the
size limit take at most about 2 s quiet, and the host part of a full run
is about 1200 s of compile time under load (the 1215 compiles of at most
5 s), so two slots carry it within the run's 22 minutes, even at the
load's slowdown, while one would be busy for most of the run. With 8
emulator slots and 2 host slots, 10 processes run at most, the
`amiga_emulation` default for 16 logical CPUs (60 %), but more than the
8 cores; a machine that should keep both within its cores lowers one of
the two `max` files (e.g. 6 emulator slots and 2 host slots).

The check of task 7.6 (`ctest -j8`: the 81 A2 cases, the prev selftests,
`volamos_*` and all 94 `corpus_exprmatrix_*_prev`, 194 tests, 112 s, all
passed): 197 host compiles, median 0.12 s, max 5.41 s; 40 passes refused
by the size limit, 11 cells whose program runs, 5 fallbacks of exit 98
(hangstub), 1 of the host limit (`volamos_fallback_slow`), 1 of an
executable (`volamos_fallback_exe`); the waits for the 2 host slots
together 127 s, at most 11.5 s for one configuration.

## The full run (tasks 6.1 and 6.2)

`volamos --version` before the measurement: `volamos 0.25.0` (as in 1.1).

### The run

The acceptance run of the final code (main 19f483728, a clean rebuild,
`-DBLITZ2_PREV=bde5d8b8f`, `ctest --preset all`, volamos on, the size
limit 16 KiB, the host limit 20 s, 2 host slots, 8 emulator slots,
ctest `-j16`; 2026-12-05 00:28 to 00:51): `Total Test time (real)` 1296.5 s
(21.6 min), 3188 tests including the site tests; the data are the JUnit
file and `all.log` of the coordinator's scratchpad (`accept3/`). The two
earlier runs with volamos had no limits and another prev commit:

| Run | Contents | Total | Host compiles (sum) | Emulator sessions (sum) |
|---|---|---:|---|---|
| 2026-12-04 22:21 (`accept/`) | volamos without limits, prev = HEAD^ | 1460.8 s | not kept | not kept |
| 2026-12-04 23:10 (`accept2/`) | without limits, 3187 tests | 1231.7 s | 1377, 4269 s | 1084, 7098 s |
| 2026-12-05 00:28 (`accept3/`), the run of 6.1 | with the limits, 3188 tests | 1296.5 s | 1233, 779 s | 1230, 8273 s |

The runs are not like for like: the machine's load differed (other work
ran beside the first two), the third has the site tests inside `all`, and
its prev commit (bde5d8b8f) differs from more results (101 failures, all
intended printlib executable differences, against 102 and 1), so more
failure output and a rerun. The totals therefore say little about the
limits themselves; the third run is the one of the final code.

### 6.1: the verdicts

* The run passes apart from the intended prev differences: 101 failures
  = 90 `*_prev` tests plus `corpus`, `corpus_runerr`, `corpus_req`,
  `corpus_serial`, `corpus_serial_runerr` and five `site_examples_*`
  (`failed.txt`), all comparing against the prev build's printlib
  executables. The rerun of exactly these 102 with `PREV_INTENDED` (the
  intended differences named): all passed except `ted_ab` (not run in
  the full run: its fixture `corpus` had failed). Its own comparison
  showed 14 cases whose compiled executable (`Cc` against `Pc`) differs
  by printlib; with those named (`ted_ab:CASE:Cc-Pc`) it passed together
  with `corpus` and `prev_results`. No test failed for a verdict that
  differs from the emulator path.
* The `verdict=` of the 1233 host `@stat` lines is `same`, `differs` or
  `done` as the tests expect; there is no test whose host verdict differs
  from its emulator verdict other than the intended prev differences.
* The samples without volamos (`BB2C_VOLAMOS=0`: the tests of 3.3 and 4.3,
  prev selftests, A2 cases, the sample of "Host limits") are those of
  groups 3, 4 and 7; their verdicts equal the host ones, so no difference
  needs analysis here.
* One finding of the full run: `bug_orig_compiler_reloc32_one_block_prev`
  hit the host limit
  in both configurations (`volamos stopped (longer than the host limit of
  20 s)`), compiled in the emulator (session 118.6 s and 137.7 s, test
  264 s with the slot wait) and passed; the 20 s are the price of the
  limit for a source the size rule did not catch (a small source, a long
  compile). That is the one real use of the limit in the run; it did not
  change a verdict. (In the `originals` run the test
  `bug_orig_compiler_reloc32_one_block__reloc_block_originals` failed
  once; that run is the emulator only and not part of this change.)

### 6.2: figures of the run

Host compiles (volamos, `machine=volamos snapshot=host`): 1233 sessions
(one per configuration of a pass), session sum 779 s, p50 0.44 s, p90
1.30 s, max 5.74 s (a compile that ends after the host limit has no such
line). Slot wait for the 2 host slots: sum 2782 s, mean 2.26 s, p50 0.09
s, p90 6.27 s, max 65.0 s; these waits overlap with other work of the
runners, they are not 2782 s of the run. 589 clib and 588 prev passes
announce `volamos (host)`.

Emulator sessions (`@stat` lines of the run), session time by machine:

| Machine, snapshot | Sessions | Sum s | p50 s | p90 s | Wait sum s | Wait mean s | Wait p90 s |
|---|---:|---:|---:|---:|---:|---:|---:|
| a1200, restored | 1128 | 7767 | 3.12 | 8.15 | 7660 | 6.79 | 14.3 |
| a1200, first-save | 9 | 119 | 5.56 | 71.4 | 8 | 0.86 | 4.5 |
| a1200, single | 34 | 171 | 4.61 | 7.15 | 321 | 9.45 | 26.5 |
| a500, restored / cold / first-save | 34 / 9 / 2 | 82 / 83 / 15 | 2.22 / 8.65 / 7.76 | 3.22 / 12.7 / 7.76 | 61 / 19 / 2 | 1.78 / 2.11 / 0.75 | 4.0 / 18.5 / 1.5 |
| a500-68010, a600 | 2 + 12 | 36 | 2.8 / 2.2 | - | 49 | - | - |
| volamos, host | 1233 | 779 | 0.44 | 1.30 | 2782 | 2.26 | 6.27 |
| emulator, all | 1230 | 8273 | - | - | 8119 | 6.60 | - |

The earlier run without limits (`accept2/`): a1200 restored 989 sessions,
sum 6613 s, p50 3.41 s, wait sum 4750 s (mean 4.80 s, p90 10.0 s); its 1377
host compiles had p50 0.91 s, p90 7.57 s and the 65 s one. The size limit
sends 71 sources back to the emulator (more emulator sessions, 1230 against
1084) and takes the host compile sum from 4269 s to 779 s: no host
compile above 5.74 s remains. The emulator wait sums are higher
(8119 s against 5366 s) with the 8 slots; they are the queue of the
`-j16` runners, not 8119 s of the run (each wait overlaps the others).

Slot-seconds and waits per test group of the run (the groups of
compile-share.md by test name; the prev tests are inside their group;
tests run in parallel, the "test s" is the sum of the tests' own durations):

| Group (by name) | Tests | Test s | Host sessions (s) | Emulator sessions (s) | Emulator wait s |
|---|---:|---:|---:|---:|---:|
| `bug_orig_*` | 1606 | 7412 | 520 (247 s) | 584 (2579 s) | 3549 |
| `ab3_*` (the model's AB3 cases) | 412 | 3282 | 273 (251 s) | 114 (650 s) | 1285 |
| `blitz2_*` | 592 | 2933 | 279 (168 s) | 298 (1232 s) | 1007 |
| `corpus_exprmatrix_*` | 194 | 1434 | 108 (98 s) | 94 (639 s) | 537 |
| `regression*` | 90 | 600 | 40 (14 s) | 58 (202 s) | 311 |
| `compiler_selftest_*` | 9 | 219 | 13 (2 s) | 4 (69 s) | 146 |
| `ab3_bb2_equivalence*` | 2 | 849 | 0 | 4 (1538 s) | 10 |
| `corpus_cd*` | 5 | 837 | 0 | 18 (854 s) | 196 |
| `corpus`, `corpus_runerr`, ... | 35 | 757 | 0 | 30 (336 s) | 509 |
| `site_*` | 27 | 760 | 0 | 14 (74 s) | 19 |
| `ted*` | 20 | 192 | 0 | 7 (90 s) | 545 |
| `volamos_*` | 3 | 46 | 0 | 5 (10 s) | 6 |
| libs, the rest | 193 | 1290 | 0 | 0 | 0 |
| **Total** | **3188** | **20612** | **1233 (779 s)** | **1230 (8273 s)** | **8119** |

(The host sessions of the first columns are per configuration; the batches
`ab3_bb2_equivalence*`, `corpus_cd*`, `corpus*` and the TED passes stay in
the emulator by D3, as planned.)

Fallbacks and refusals:

| What | Count | Detail |
|---|---:|---|
| Pass refused before the compile (D3), tests | 136 | a source over the host's 16384 bytes 71; compiler through inject (`wrap`) 31; more than one source (2 to 45) 28; machine a500 2; `jobline=run` 2; `jobline=menu` 1; `uae` settings 1 |
| Fallback, volamos failed (exit 98, the hangstub tests) | 5 | `compiler_selftest_lost_intended_prev`, `_lost_unnamed_prev`, `volamos_fallback_98`, `blitz2_selftest_model_differs_prev`, `_intended_prev` |
| Fallback, host limit | 3 | `volamos_fallback_slow` (limit 2 s, fake) and `bug_orig_compiler_reloc32_one_block_prev` in both configurations (20 s) |

### Against the estimate

compile-share.md estimates the run with a prev build at about 22.5 min
without volamos (an estimate, not measured: the measured emulator run had
no prev build, 17.9 min) and 15 to 18.5 min with it, a saving of 4.5 to 7.5
min. The measured run is 21.6 min: **below the estimate of the saving by a
wide margin; the data show about 1 min (5 %) against the estimated
baseline and nothing that can be told apart from the differences of load
between the runs** (1231.7 and 1296.5 s for runs without and with the
limits; 1460.8 s for the first).

Reasons, from the data:

* The emulator slots are still the bound of the run: the emulator
  sessions add up to 8273 s of 10368 s the 8 slots offer in 1296 s
  (80 %), and the session p50 is 3.1 s against 1.5 to 1.8 s for the same
  warm session on a quiet machine (compile-share.md; "Quiet machine"
  above): the machine is saturated by 8 Amiberry processes, 2 volamos
  compiles and 16 runners, so every session is about twice as slow as
  the figure the estimate used (the estimate did not count the slowdown
  of its remaining sessions).
* What the host took over was 1233 sessions of 779 s together. The tests
  that stay in the emulator are the ones with a long run or a batch
  (`ab3_bb2_equivalence*` 1538 s, `corpus_cd*` 854 s, `bug_orig_*` 2579 s,
  `blitz2_*` 1232 s): the savings of (a) and (b) in compile-share.md were
  420 to 980 slot-seconds, which is 5 to 10 % of the 8273 s that remain,
  consistent with a gain of 1 to 2 min on a run that is bound by its
  slots and not much more.
* The host compiles cost CPU that the 8 emulators need: 779 s of host
  session time on the same 16 threads (the size limit took it down from
  4269 s), and the 2 host slots hold waits up to 65 s for a pass's first
  configuration, so the saving shows up as a smaller slot queue rather
  than as a shorter run.
* No second full run without volamos exists (the task excludes it), so the
  saving cannot be given as a measured difference; the figures above are
  the run's own. What can be said: the 1233 sessions went to the host, the
  size limit and the host limit removed the pathological cases of the
  first run (the 65 s compile, the `end=timeout` test), and the total is
  within the range of the earlier runs; a saving of the estimated size is
  not visible.
