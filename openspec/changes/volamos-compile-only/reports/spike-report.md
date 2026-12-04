# Spike: volamos instead of the emulator for a set of tests

Date 2026-12-04. Repository state: main = 9fd1f586e, the existing build
`build/amiga` (rc27), read-only. volamos v0.25.0 (release of 2026-12-03,
`volamos-v0.25.0-x86_64-unknown-linux-musl.tar.gz`, SHA-256
`48b125a0...3867918`), the prebuilt binary, nothing else run from the
archive. All runs one job at a time while another agent ran emulator tests
(load average 11 to 22 on 16 CPUs), so wall times are pessimistic for both
sides; CPU times are named where measured.

The spike used throw-away scripts in the scratchpad (a staging script that
reads a corpus pass file, a harness that calls `corpusrun case
--print-config` / `--write-driver` and runs the port/clib cell of a model
test, a replay of a retained `ab3_cli` session). They are removed; what
they did is described where their numbers are used.

## Short answer

* **Compiling works and is byte-identical.** blitz2 (port), blitz2-ab3
  through ab3cli and the original BLITZ2 2.10 run unchanged under volamos
  (tedstub as `blitz2:ted`, the job file as in the corpus runner) and write
  the executables the emulator runs write, except for the known
  layout-dependent longs of runtime error checking (below).
* **Running the compiled programs is not ready.** Four gaps of volamos
  0.25.0 hit ordinary Blitz programs, not only hardware or GUI programs:
  no trap delivery to `tc_TrapCode` (every program with runtime error
  checking stops at its first statement), the condition codes of mathffp
  `SPCmp` are the reverse of the ROM's (every Float comparison goes wrong),
  mathtrans results are not bit-exact, `SuperState` is missing (any
  program with environlib on `--cpu 68010` and up). All four are things
  upstream could fix; none can be worked around in the project without
  changing what the tests test.
* **Speed:** a session costs 10 to 40 ms instead of 0.8 to 13 s, so a
  small case is about 0.2 s instead of 1 to 2.4 s, and there are no slots.
  The CPU itself is slower than Amiberry's JIT: batches (the corpus
  compile, the 200 `ab3_cli` cases) take as long or up to 6 times longer
  serially.
* **perf: no.** See "The perf question".

## What volamos is, as far as the tests care (docs and measured)

| Question | Answer | Source |
|---|---|---|
| CPU models | 68000 (default) to 68060; `--cpu` | `--help` |
| JIT | off by default (interpreter is the reference); `--jit` gave the same 74 executables | measured |
| Code generated and run at compile time (constant evaluation) | works without and with `--jit` (74 of 74 corpus executables identical in both) | measured |
| `CacheClearU`, `SetFunction`, `Supervisor`, `CreateNewProc`, `SystemTagList` | implemented; reqtrap (SetFunction on intuition, SystemTags) runs | `userdocs/Supported-Libraries.md`; measured |
| `SuperState`/`UserState` | not implemented: `unhandled library call ... exec.library/SuperState (-150)`, exit 98 | measured (environlib's VBR read on 68010+, `libs/acidlibs/environlib.c:106`) |
| TRAP #n | taken through the guest's vector table at address 0 if the guest wrote a vector there; **not** delivered to `tc_TrapCode`: `unexpected CPU stop ... Trap { trap_num: 1 }`, exit 98 | `Supported-Libraries.md` ("A `TRAP` instruction is not delivered to `tc_TrapCode`"), `docs/plan.md` ("Real M68K hardware exception delivery"); measured |
| Address error on a 68000 (odd word access) | the CPU raises it (68000 and 68010; 68020 does the access), but there is no exec handler: the run ends in `unexpected CPU stop ... Illegal` (68000) or runs into the timeout (68010); no "Software Failure" requester, no alert | measured (a `Poke.w` to an odd address) |
| Kickstart version | 3.1/3.1.4 behaviour only; V36+ calls always there | README; measured (the `riamosfunclib-v36-*` cases, whose a500 cells expect the calls to be absent, get them) |
| intuition | headless stub: `AutoRequest`/`EasyRequestArgs` return a fixed answer, windows are structures only; no graphics.library, no custom chips, no CIA, no interrupts (VBlank never fires) | docs; measured |
| Hardware register reads | 0, writes dropped, nothing aborts | `userdocs/Differences-from-vamos.md` |
| Timing model | `--clock-mhz N`: a cycle-counting interpreter path (the m68k crate's "transaction-exact" path); the count drives `ReadEClock` and is printed at exit; no bus wait states, native library handlers cost 0 cycles; `--cache`/`--mem-wait` are models for 68020+ caches only (no-ops on a 68000) | `userdocs/CLI-Reference.md`, "`--clock-mhz N`"; measured |
| Volumes | `-V NAME:hostdir`, `-a NAME:target`, `--cwd`; `--volumes-dir` and `--no-config` keep it out of `~/.volamos.d` and `~/.volamos` | `--help` |
| Shell | none without a Kickstart shell segment (`--shell`, experimental): no AmigaDOS script; the runner calls each program itself | `--help` |
| Exit codes | the guest's rc; 97 timeout (`--timeout`, `--max-instructions`); 98 a failure of the run (CPU stop, unhandled call) | `--help`; measured |

## 1. Compiling

| Sample | Result |
|---|---|
| `corpus` (74 sources of `corpus.pass`, runtime error checking off, port + C libraries), one `blitz2 CORPUS:jobs` call, against one Amiberry session (a1200) on the same staged volume | 74 of 74 executables byte-identical; `session.log` and `defaults.xtra` identical; the same with `--jit` |
| Original BLITZ2 2.10 with the CD's libraries, and the port with the CD's libraries (first 12 sources of `corpus_originals.pass`) | 12 of 12 compile; the SHA-256 prefixes of both executables of all 10 "exe differs" programs equal the ones in the emulator's report `build/amiga/tests/corpus/corpus_originals.txt`, the 2 "exe identical" programs are identical here too |
| blitz2-ab3 through ab3cli: replay of the retained session `build/amiga/tests/ab3/ab3_cli/test` (200 cases, the compiler of 2026-11-11 staged there, so the same binaries on both sides) | compile output (text and rc) identical in 196 of 200; executables: 26 identical, 113 differ, 61 cases without an executable on both sides. The 4 text differences are the 4 cases the script runs through `inject datestamp=...` (not replayed) |
| 58 retained model cases (`build/amiga/tests/model-runs/*/run-*`, mostly RWE library tests, 68000 and 68020 cells) recompiled from their staged volumes | 54 identical, 4 differ |

**Why executables differ:** every differing executable seen is one compiled
with runtime error checking. The code holds `TRAP #1` (`4E41`) followed by
a long that is an address of the compiler's memory at compile time
(emulator `4003C8D8`, volamos `00271280`, then line data). In 3 of the 4
model cases all differing bytes are in such longs (36 to 48 bytes); the
fourth (220 bytes) and the 113 ab3 cases were only spot-checked (the
dumped ones are the same pattern), not proven. volamos is deterministic
for them (two runs: the same file) and layout-dependent like the emulator
(another `--stack`: another file). So a byte comparison is valid inside
one runtime (`prev` against `clib`, both under volamos), not across
runtimes, for runtime-error executables.

**Time:**

| Item | volamos | Emulator |
|---|---|---|
| one small source (compile) | 0.20 s wall, 0.165 s CPU (`--jit`: 0.85 s, the JIT costs more than it saves) | a session start alone is 0.8 to 1.5 s from a snapshot, 1.2 to 3.6 s cold (`tools/lib/amiga_emulation/README.md`) |
| start of blitz2 with no job | 0.05 s | - |
| corpus compile, 74 sources | 67 s wall / 50 s CPU; `--jit` 37 s / 25 s | about 33 s to `compile.done`, start included |
| `ab3_cli`, 200 compiles + runs | 115 s + 58 s, one after the other | 28 s for the whole session (file times 08:28:49 to 08:29:17) |

So: per-case tests gain a factor of 5 to 10, batches lose unless they are
split and run in parallel (each volamos call is independent, there is no
slot limit; 16 jobs would bring the corpus compile to a few seconds).
Guess: the interpreter runs at 10 to 30 MIPS (600 M instructions in 20 s
measured under `--clock-mhz`).

## 2. Running the compiled programs

### What works

Programs without runtime error checking that only use dos, exec, strings,
integer and Quick arithmetic, files and memory. reqtrap runs as the
launcher (`SetFunction`, `SystemTags`); files to `CORPUS:`/`RAM:` land in
the mapped host directories; the rc comes back as the exit code. A run
costs 12 to 14 ms.

### What differs, and why

| Cause | Effect | Evidence | Whose |
|---|---|---|---|
| No trap delivery to `tc_TrapCode` | every executable with runtime error checking stops at its first statement (`TRAP #1`), every announced runtime error (`TRAP #0`, `!ExpectError`) and the requester path of a runtime error cannot run. The port takes its traps through `tc_TrapCode` since a2ce5279d (#1069); the old executables of the `ab3_cli` replay (compiler of 2026-11-11, vectors written to the table at 0) do run with `TRAP #1` under volamos | `unexpected CPU stop at ...: Trap { trap_num: 1 }`, exit 98; reqtrap then returns rc 20 with no output | volamos gap (documented by it) |
| mathffp `SPCmp` condition codes | Blitz branches on the flags after `SPCmp`; under volamos `If a<b` with 1.5 and 2.5 is false, a Float `For` loop does not run | probe program (C, `jsr -42(a6)` then `sgt/slt/seq/scs/smi/svs`), Kickstart 3.1 in Amiberry against volamos: `d1=1.5 d0=2.5 -> d0=-1`, flags ROM `GT`, volamos `LT MI`; reversed in all 12 unequal pairs, `SPTst` agrees. volamos sets the flags from D0, the ROM leaves the flags of the opposite comparison | volamos bug |
| mathtrans not bit-exact | `1.5^2` prints `2.249999` with the ROM library, `2.25` under volamos; `log10`, trigonometric values differ in the last digits | `t02_float`, `t11_math` | volamos by design ("transcendental-function rounding noise"); `--libs-dir` with a real `mathtrans.library` file would give the ROM's values (not tried) |
| mathffp on unusual bit patterns | `libs_tests "[mathstr]"`: 16 of 58632 cases differ (floatquicklib's `floattoquick` and `domodfloat` on arbitrary longs as FFP values) | `results libs-compare` | volamos (guess: unnormalised mantissas) |
| `SuperState` missing | with `--cpu 68010` and up any program that links environlib (also every program with runtime error checking) ends at start-up; with `--cpu 68000` it starts, but the tests' machine is the a1200 (68020) | exit 98, "unhandled library call" | volamos gap |
| No graphics, no hardware, stub intuition | bitmaps, blits, shapes, sprites, screens, windows, gadgets, menus, audio, serial, trackdisk, ARexx: the program prints nothing further or other values, silently (no message, rc 0 or 20), or waits until the timeout (`VWait`, Blitz mode) | 50 of the 74 corpus programs | out of scope by definition |
| dos details | `Exists` of an empty file (`fileiolib-exists-empty-file`, `t50_fileio`: `readfile new only -1 0` against `-1 -1`); a path `VOL:/name` (a `/` right after the colon) is not found, the emulator's file system finds it (`libs_tests` builds `PROGDIR` + `/name`) | measured | open: which side is right for `VOL:/name` on a real FFS is not checked |
| Environment | the task is `volamos` with CLI number 7 instead of `Background CLI`; the Workbench screen is 640x200x1 | `t12_util`, `t13_env` | by design |
| Crash handling | a crash ends the run with exit 98 and a message on stderr, or in the timeout; there is no "Software Failure" requester for reqtrap to answer and no halted CPU | the odd-address probe | by design |

### Numbers per sample

"Passes" below means: the program compiled under volamos writes a result
file in which every check is `ok`, the run ended, rc 0, no requester (the
port/clib cell, runtime error checking off, default machine). That is the
default assertion of the model, not the real judge: declared deviations
and assertions on output are not evaluated, so a few of the "differs" may
be declared behaviour. Tests the simple harness could not stage (data
files, compiled children, wrap, inject, RWE libraries, other axes) are
"not tried".

| Sample | Cells | Passes | Compile error as the test asserts | Differs | Cannot run (runtime error checking on) | Not tried |
|---|---|---|---|---|---|---|
| `tests/blitz2` (120 sources) | 127 | 82 | 11 | 8 | 26 | 14 sources |
| `tests/bug-orig/compiler` (278) | 218 | 123 | 51 | 24 | 20 | 62 |
| `tests/bug-orig/exprmatrix` (94) | 94 | 72 | - | 10 | 12 | - |
| `tests/bug-orig/regression` (52) | 18 | 9 | 1 | 4 | 4 | 34 |
| `tests/bug-orig/libs`, the compute, string, file and print libraries (79 sources) | 69 | 44 | - | 11 | 14 | 10 |
| corpus programs run (74, checking off), output against the emulator's | 74 | 24 identical | - | 50 (about 40 hardware/GUI, the rest the causes above) | - | - |
| `ab3_cli` replay, run part | 200 | 176 identical text | - | 24 | - | - |

The "differs" of the compiler groups that were looked at are Float
comparisons and `^` (`cond-branch`, `expr-tsr-compare`, the `df`/`pf`
rows of the matrix, `compiler-expr-1189-*`): the `SPCmp` flags and
mathtrans. Serial wall time of the harness under load: `tests/blitz2`
71 s, compiler 111 s, exprmatrix 261 s, regression 25 s, libs subset 55 s
(0.1 to 0.7 s per cell, the matrix drivers 3.4 s).

### The cases the brief names

* **Runtime error checks and a runtime error (requester path):** do not
  run (trap delivery).
* **FFP/IEEE Float output:** printing and arithmetic agree (`+ - * /`,
  conversions, `SPFlt`); comparisons and transcendental functions do not.
  IEEE was not tried.
* **A bug-orig test that depends on the 68000 (odd address):** the CPU
  part is there, the system's reaction is not; such a test would see "the
  run failed" instead of the requester or halt its expectation names.
* **Kickstart 1.3:** not possible; cells of the machines `a500`,
  `a500-68010` (and what `a500-204` checks about 2.04) stay in the
  emulator.

## 3. libs_emulator

`libs_tests` (snitch, libnix20) starts under volamos with the shell
variable given as `--var LIBSET=obj` and the files next to it, but only
from a subdirectory of the volume (the `VOL:/name` difference above).

| Filter | Result (`results libs-compare --set obj`) | Time |
|---|---|---|
| `[libtest]` (ldivlib, lmullib, compilerlib) | 3 programs equal | 40 s (CPU-bound) |
| `[sys]` (memlib, datalib, strings1lib, ...) | equal | 0.14 s |
| `[mathstr]` | 58616 of 58632 cases equal, 16 differ (mathffp, above) | 11 s |
| `[runtime]`, `[cmd]` | stop: `Trap { trap_num: 0 }` on a 68000, `SuperState` on a 68020 | - |
| `[system]` | hangs in `_supercall` until the timeout | - |
| `[blit]`, `[gfx]`, `[med]`, `[tracker]`, `[rwe]` | not tried in a usable form (hardware; the RWE programs need their libraries staged) | - |

The emulator's time for the same filters was not measured (the whole
`libs_emulator` test costs about 119 s in `all`).

## The perf question

**Answer: the perf tests cannot be moved to volamos, and it is not
realistic to make them movable.** Three independent reasons, each enough.

1. **The bench programs do not run.** All 20 read the CIA-B timers at
   `$BFD400`-`$BFD700` in `tod`, which reads again while timer A is within
   8 ticks of its underflow; volamos returns 0 for every CIA read, so
   `tod` never returns. All 20 also use `BLITZ` and `VWait`; `VWait` never
   returns (no VBlank, `VPOSR` reads 0). Measured: `bgfx`, `bdisp`,
   `bmisc`, `binput`, `bmod` unchanged except for `tod` run into the
   timeout; without `BLITZ` four of them do not compile ("Only Available
   in Blitz mode").

2. **Native library calls cost zero cycles.** This is documented
   ("native library handlers run in zero emulated cycles", also guest
   callbacks that volamos single-steps: `RawDoFmt`'s PutChProc, the
   `Supervisor` routine) and measured. volamos prints the calls it did
   not bill at exit (`21434 native library calls ran in zero emulated
   cycles: mathffp.library/SPFlt x10000, ...`). There is no option to
   bill them; the only way to get real cycles for a library is to load
   the real 68k library file with `--libs-dir`, which works for disk
   libraries (mathtrans) and not for what is in the ROM (exec, mathffp,
   dos, graphics) unless one extracts ROM modules.

   Which measured loops call the OS (from `-v`, the calls between the two
   `ReadEClock` of each loop, for the seven programs that could be made
   to run):

   | Loop | Native calls per 2000 iterations | Emulator | volamos |
   |---|---|---|---|
   | `bmath.fmul`, `fdiv`, `fadd` | `SPMul`/`SPDiv`/`SPAdd` x2000 | 546.6 / 724.2 / 309.6 | 82.4 each |
   | `bmath.l2f`, `bmath.abs` | `SPFlt` x2000 | 446.4 / 750.8 | 66.4 / 362.4 |
   | `bmath.fndiv` | `SPFlt` x6000, `SPDiv` x4000 | 2760.4 | 266.4 |
   | `bmath.fpow`, `fpown` | mathtrans `SPPow` x500 | 14044 / 14030 | 108 / 270 |
   | `bcmp.iffl` | `SPCmp` x2000 | 330.3 | 76.4 |
   | `bstr.val` | `SPFlt` x2000 | 1615.7 | 1424.4 |
   | `bproc.pstr`, `fstr`, `pgrow` | `AllocMem`+`FreeMem` x4000 to x6000 | 8018 / 8090 / 11028 | 3696 / 3768 / 4870 |
   | `brec.rec20` | `AllocMem`+`FreeMem` x2200 | 5301.6 | 2288.5 |

   All other loops of `bmath` (59 of 67), `bstr` (35 of 36), `bcmp` (13 of
   14), `bq48` (38) and `bcompilerlib` (23) make no OS call. The 13
   programs that could not be run were not traced; from their commands:
   `bmapshapes` (BltBitMapRastPort, graphics), `binput` (Inkey$, Sound:
   intuition, audio hardware), `bmisc`, `bdisp`, `bgfx` `Print` loops and
   whatever opens or allocates per call go through the OS; the blits,
   `Cls`, `Circle`, PlayModule are hardware (guess, by reading the
   command lists in `tests/README.md`, "The benchmark").

3. **There is no A500 bus or chipset timing.** volamos models no chip-RAM
   DMA contention at all: "volamos's memory bus has no wait states",
   `FlatMemory` is a flat array, there are no custom chips, no blitter and
   no interrupts. `--cache` and `--mem-wait` model 68020+ caches and are
   no-ops for a 68000. Its own documentation gives the error against
   cycle-paced hardware as 1.02x to 25x, growing with memory traffic.

**What the cycle counter is worth, measured.** For the spike seven
programs were changed outside the repository: `BLITZ`, `AMIGA`, `VWait`
and the CIA pokes removed, `tod` replaced by `ReadEClock` of timer.device
through inline assembler (its unit is 709379 Hz, the same E-clock unit of
10 cycles as the CIA counter at `--clock-mhz 7.09379`), then `results
perf --budgets` on the output and a comparison with the emulator's table
of today (`build/amiga/junit-perf.xml`, 16:50):

* 184 loops ran (`bmath`, `bstr`, `bcmp`, `bq48`, `bcompilerlib`,
  `bproc`, `brec`), each program in 0.1 to 0.5 s instead of 5 to 13 s;
  three runs of `bmath` give identical output (no variation at all).
* The empty loop is 122.0 cycles per iteration against 126.0 on the
  A500. Of the 163 loops without an OS call only 34 are within the
  budget rule (1 % + 3 cycles) of the emulator's value; the median ratio
  is 0.970.
* Multiplied by 126/122 (the empty loops' ratio), 161 of the 163 are
  within 1 % + 3 cycles. The two that are not: `bmath.rnd` (251.9 against
  303.9) and `bmath.rndn` (cause not looked up; guess: Rnd reads a
  hardware register). So the 68000 instruction cycle counts of volamos'
  core agree with Amiberry's cycle-exact 68000; the A500 adds a uniform
  3.3 % on this kind of code (guess: interrupts and bus alignment; not
  analysed).

**What would have to change, and why it is not realistic:** a second
timing source in every bench program (`ReadEClock` instead of the CIA,
which needs timer.device V36 and so does not run on the A500 of the perf
tests: two variants of each program), all Blitz-mode set-up removed, a
second budget table in another unit (ideal 68000 cycles, not A500
cycles), and the loss of every loop that waits for the blitter, follows
the frame, plays a module, or calls the OS: of 310 budget lines at most
the 163 measured plus the CPU-only loops of `bzone`, `bstc`, `bchunky`,
`bsnow` (not tried) would remain, and the Float loops, the string
procedure loops and `Val` drop out because the ROM routines are not
billed. The targets of the original (`perf-original`) would have to be
measured again in the new unit too. The result would be a second,
incomplete benchmark beside the first, not a replacement.

**What it could be instead (an option, not a recommendation):** a quick
deterministic developer measure for integer, Quick and string code, where
a change of even one cycle shows without tolerance and a program takes
0.3 s. It would be a tool beside `perf`, never the budget check.

## What the project would need

For any use, by rule 6 of CLAUDE.md (only C/C++ and CMake):

* volamos as an optional external program found through `PATH`, like
  Amiberry: a test returns 77 without it. Because it is before 1.0 and
  changes fast (0.25.0 one day old), a version check
  (`volamos --version`) with a known-good range, and 77 or an error
  outside it.
* A second session backend in C beside `tools/lib/amiga_emulation`: there
  is no AmigaDOS shell, so the runner does what the script does today
  (the assigns as `-a`, `CORPUS:`/`TEST:` as `-V`, `Stack` as `--stack`,
  the redirections, `rc=N` from the exit code, `If EXISTS`), one volamos
  call per compile and per program. Session states map: exit 97 =
  `timeout`, 98 = the run failed (nearest to `halt`), anything else the
  guest's rc. Always `--no-config --volumes-dir WORK/...` so that
  nothing depends on or writes to the user's `~/.volamos*`.
* A cell property that says where a cell may run (for example a machine
  name `volamos`, or a selection rule: runtime error checking off, default
  machine, no serial, no editor run, no hardware library), and a test with
  broken input for the new check, as for every check.
* The expected data stay the emulator's: a volamos run only compares.

## Open risks

* **Kickstart 1.3, 2.04 and the 68000/68010 machines** have no
  counterpart; everything judged there stays in the emulator.
* **68000 address errors and crashes:** only "it crashed" is observable.
* **Silent wrong results:** a program that needs something volamos does
  not have mostly does not fail loudly, it prints other values (stub
  intuition, hardware reads 0, `SPCmp`). A test that passes under volamos
  therefore proves less than under the emulator unless the selection rule
  is strict; a test that fails needs a look at which side is wrong.
* **Before 1.0:** behaviour changes between releases (the changelog shows
  fixes of this kind weekly); results may move with an update. The pin
  above limits it.
* **Layout-dependent executables** with runtime error checking: byte
  comparisons only within one runtime.
* **Not tried:** `--jit` for runs, IEEE libraries, real library files
  through `--libs-dir`, the coverage builds, macOS/Windows, parallel
  runs, TED (needs intuition for real: out of scope).
* A side observation, not caused knowingly: `~/.volamos.d/volumes/sys`
  exists since 2026-11-05 (not from this spike); its modification time
  changed at 18:56 today although every recorded call of the spike had
  `--volumes-dir` and `--no-config`. Its content is unchanged (empty
  `C`, `Devs`, `Libs`, `Prefs`, `S`).

## What upstream would have to fix for the run tests

In the order of weight; each is a small, well-defined report, with the
probe data above. Nothing was filed.

1. Deliver CPU exceptions (TRAP #n, address error, ...) to the task's
   `tc_TrapCode` as exec does (unlocks runtime error checking: 135
   `corpus_runerr` programs, about a fifth of the model cells seen here,
   every `!ExpectError` case).
2. `SPCmp` condition codes as the ROM leaves them (unlocks Float
   comparisons; the largest group of "differs").
3. `SuperState`/`UserState` (unlocks 68010+ runs of anything with
   environlib).
4. mathffp on unnormalised values; mathtrans rounding (or documented use
   of the real library file).
5. `VOL:/name`, `Exists` of an empty file: first check against a real
   Kickstart which side is right.

## Recommendation and options

Recommendation: **do not move run tests now; decide only about the
compile side.** The spike's question "everything that needs no hardware
and no GUI" fails today on trap delivery and `SPCmp`, which cut through
exactly that set.

Options for the user:

* **A. Nothing in the repository now; report 1 to 3 upstream and repeat
  the run part of the spike when they are fixed.** Cheapest; the harness
  of this spike showed that about 70 to 80 % of the cells with checking
  off already pass, so with 1 and 2 fixed most compiler, matrix and
  compute-library cells should run (an estimate, not measured).
* **B. A fast compile-only preset now** (name for example `quick`): the
  compiles whose result is a file or a message, under volamos: the prev
  comparison of executables (`clib` against `prev`, both compiled in the
  same runtime), the compile-error and warning cases, the corpus and CD
  compile tables. `all` with the emulator stays the acceptance; `quick`
  is the edit-compile-check loop for compiler work. Needs the backend and
  the selection rule above; the gain is per-case start time and no slot
  limit, not CPU speed. Risk: low, since every result here was
  byte-identical (or hash-identical) to the emulator's.
* **C. B plus the run of the cells that pass today** (checking off, no
  Float comparison, no hardware). Not recommended: the selection rule
  would have to know about Float comparisons, and silent wrong results
  are the failure mode.
* **D. Way B of IDEA.md (a native blitz2)** is not made more urgent or
  less by this spike; way A is confirmed as workable for compiling.
* **perf:** stays on the cycle-exact A500. Optional and separate: the
  developer measure described above, if wanted at all.

To decide: A or B (or both), and whether to file the upstream reports
(they would be public issues at `sidick/volamos`; wording and who files
them is the user's call).

## Evidence kept

Nothing outside this file; the scratch directory and the volamos binary
are removed. To repeat: the release archive named at the top, the staged
volume layout of `tests/corpus/runner/corpus.c` (`blitz2/`, `src/`,
`out/`, `jobs`, `run`), and

```
volamos --no-config --volumes-dir WORK/sys -V CORPUS:WORK/vol \
        -a blitz2:CORPUS:blitz2 --stack 40000 --timeout 300 \
        WORK/vol/blitz2/blitz2 CORPUS:jobs
volamos --no-config --volumes-dir WORK/sys -V CORPUS:WORK/vol \
        --stack 40000 --timeout 20 WORK/vol/run CORPUS:out/NAME
```
