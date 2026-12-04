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
