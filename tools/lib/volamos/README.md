# volamos: compiles of the tests on the host

The library `tools/lib/volamos` (header `volamos.h`, the authoritative
description of the interface) runs one compile of a staged test volume
under volamos, an API-level AmigaOS runtime for
the host, instead of in an emulator session. The test runners
(`tests/corpus/runner`) use it for the tests that only compile: the
comparisons with the prev build and their selftests, and the
compile-only cells of the case tests (`tests/README.md`, "Compiles on the
host"; OpenSpec change `volamos-compile-only`). No compiled program runs
under volamos.

## volamos is optional

volamos is an external program like Amiberry: it is found through `PATH`
when a test runs, not at configure time. It is used when

* the environment variable `BB2C_VOLAMOS` is not `0`,
* an executable `volamos` is in `PATH`,
* the first `X.Y.Z` of the first line of `volamos --version` is at least
  `VOLAMOS_VERSION_MIN` (0.25.0; 0.25.0 prints `volamos 0.25.0`). There is
  no upper bound: a newer release is used as it is, and the tests show a
  change of its behaviour as a failure or a fallback;
* the port's `mathffp.library` is built: the file `mathffp.library` in
  the directory `VOLAMOS_LIBS_DIR`, which the m68k build hands to the
  host side (`build/<preset>/tools/mathffplib/libs`,
  [`tools/mathffplib`](../../mathffplib/README.md)). volamos 0.25.0 has
  `--libs-dir`, so the minimum stays.

Otherwise the tests compile in the emulator as they do without this
library, and say why in one line (`no volamos in PATH`, `BB2C_VOLAMOS=0`,
`volamos 0.24.9 below 0.25.0`, `volamos version unreadable: ...`,
`no mathffp.library of the port in DIR (tools/mathffplib)`).
`volamos_available()` checks once per process.

## The call

A compile of a staged volume does what the AmigaDOS script of an emulator
session does, as volamos has no shell:

| Session script | volamos |
|---|---|
| the volume `CORPUS:` of the run | `-V CORPUS:WORK/TAG/vol` |
| the volume `TEST:` with `TEST:cov` (only with `AMIGA_EMULATION_COVERAGE`) | `-V TEST:WORK/TAG/emu/volamos-test` (`test_dir`), after `CORPUS:`: the first `-V` is volamos' default current directory |
| `Assign blitz2: CORPUS:blitz2` | `-a blitz2:CORPUS:blitz2` |
| `Stack N` | `--stack N` |
| the session's time limit | `--timeout T` |
| `blitz2:blitz2 CORPUS:jobs >CORPUS:out/blitz2.out` | `WORK/TAG/vol/blitz2/blitz2 CORPUS:jobs`, standard output to `out/blitz2.out` |
| `Echo "rc=$RC" >>CORPUS:out/blitz2.out` | `rc=N` appended from volamos' exit status |

Every call has `--no-config --volumes-dir WORK/TAG/emu/volamos-sys`:
volamos reads no `~/.volamos` or `.volamos` file and keeps its `SYS:` in
the run directory, so a run neither reads nor writes the user's volamos
state. Every call has `--libs-dir` with the directory of the port's
`mathffp.library`: volamos loads it in place of its built-in mathffp,
whose results differ from the Kickstart ROM's (a tester's comparison of
2026-12-07: in SPAdd, SPSub, SPMul, SPDiv, SPNeg, SPAbs, SPFlt), so that
a Float value the compiler computes through mathffp (a constant fold, a
literal's reading) is the one the emulator's compile writes; the port's
library gives the ROM's results and condition codes. No `--cpu` and no `--jit`: the 68000 interpreter, as in the spike
whose compiles were byte-identical to the emulator's.

`--jit` (volamos 0.27.0, measured 2026-12-20; the executables are the
same) does not pay for the tests. It is slower for a source below about
15 KB (5 KB: 0.51 s against 0.47 s) and faster above (96 KB: 4.4 s against
11.2 s), but there the emulator is faster still: the comparisons with the
prev build of the 47 sources above the size limit of the host compiles
(`CORPUS_HOST_MAX_BYTES`) took 29 s in the emulator and 84 s under volamos
with `--jit` (`ctest -j 4`).

## How a call ends

| volamos | End | The runner |
|---|---|---|
| exit 0 to 96, 99 to 255 | `done` | the compiler's return code, `rc=N` behind its output |
| exit 97 | `timeout` | judged as an emulator session that hit its time limit |
| exit 98, a signal, no start | `failed` | the compile runs in the emulator; volamos' standard error stays in the log file |
| still running at the call's `host_limit` | `slow` | killed; the compile runs in the emulator |

A call's `host_limit` (seconds, 0 = none) is used only when it is below
its `--timeout`: the caller's own limit, after which the emulator would
have been faster (the runners' `host_limit=` pass key, default
`CORPUS_HOST_LIMIT` in `tests/corpus/runner/corpus.h`). A call that has not
ended `VOLAMOS_KILL_GRACE` seconds after its `--timeout` is killed and
counts as `failed`.

## Host slots

The volamos calls of all runners of the machine share host slots, as the
emulator sessions share theirs (`volamos_slot_take`: the flock slots of
`amiga_emulation_slot` in `$XDG_RUNTIME_DIR/volamos-slots`); the wait for
one is the `wait` of the call's `@stat` line. The number:
`BB2C_VOLAMOS_MAX` (0 = no limit), else the file `max` of that
directory (1 to 64), else `VOLAMOS_SLOTS_DEFAULT`, 4.

Why 4: at the end of `ctest --preset all` the comparisons with the prev
build (about 550 tests, nearly all compiled on the host) queue for the
host slots while the emulator slots are idle. Measured 2026-12-05 with
the 621 tests that compile only on the host (`ctest -j16`, volamos
0.25.0, 16 logical CPUs):

| Host slots | Emulator | Wall time | Host compiles (sum) | Longest call |
|---:|---|---:|---:|---:|
| 2 | idle, load average 3 to 5 | 185 s | 358 s | 2.6 s |
| 4 | idle, load average 3 to 8 | 141 s | 546 s | 4.7 s |
| 6 | idle, load average 8 to 17 | 133 s | 779 s | 3.5 s |
| 10 | 6 sessions of other work | 145 s | 1425 s | 9.7 s |
| 4 | saturated (106 emulator tests beside them) | 288 s | 1095 s | 7.3 s |
| 2 | saturated at first (the emulator tests ended after 106 s) | 410 s | 628 s | 5.5 s |

Beyond 4 slots the wall time hardly falls (the runners' own work per
test bounds it), while every call gets slower; no call came near the
host limit of 20 s and none fell back to the emulator. With the 8
emulator slots of this machine, 12 processes run at most.

## Tests

`tools/tests/test_volamos.cpp` against a fake volamos
(`tools/tests/fake_volamos.c`, built as `volamos` in its own directory,
its behaviour set by environment variables `FAKE_VOLAMOS_*`): finding it,
the switch, a version below the minimum, at it, above it and an
unreadable one, the port's `mathffp.library` built and missing, the
argument lists of a plain compile, a `build=` part, a command line with
a second assign and a current directory and `--libs-dir`, the second volume `TEST:` with and without
`--libs-dir` and `--cwd`, the ends of a call (a fake that waits for the
host limit included). The corpus runner's tests use the same fake for the
coverage of the host compiles (`FAKE_VOLAMOS_COV` writes a coverage file
to `TEST:cov`, `FAKE_VOLAMOS_COV_MAGIC` one that is none): `corpus_runner`,
`volamos_coverage_host`, `volamos_coverage_case`, `volamos_fallback_98`
([`tests/README.md`](../../../tests/README.md), "Compiles on the host").
