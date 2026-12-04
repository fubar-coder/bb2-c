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
  change of its behaviour as a failure or a fallback.

Otherwise the tests compile in the emulator as they do without this
library, and say why in one line (`no volamos in PATH`, `BB2C_VOLAMOS=0`,
`volamos 0.24.9 below 0.25.0`, `volamos version unreadable: ...`).
`volamos_available()` checks once per process.

## The call

A compile of a staged volume does what the AmigaDOS script of an emulator
session does, as volamos has no shell:

| Session script | volamos |
|---|---|
| the volume `CORPUS:` of the run | `-V CORPUS:WORK/TAG/vol` |
| `Assign blitz2: CORPUS:blitz2` | `-a blitz2:CORPUS:blitz2` |
| `Assign Blitz3: CORPUS:Blitz3`, `Cd CORPUS:src` (`cli=ab3`) | `-a Blitz3:CORPUS:Blitz3 --cwd CORPUS:src` |
| `Stack N` | `--stack N` |
| the session's time limit | `--timeout T` |
| `blitz2:blitz2 CORPUS:jobs >CORPUS:out/blitz2.out` | `WORK/TAG/vol/blitz2/blitz2 CORPUS:jobs`, standard output to `out/blitz2.out` |
| `Echo "rc=$RC" >>CORPUS:out/blitz2.out` | `rc=N` appended from volamos' exit status |

Every call has `--no-config --volumes-dir WORK/TAG/emu/volamos-sys`:
volamos reads no `~/.volamos` or `.volamos` file and keeps its `SYS:` in
the run directory, so a run neither reads nor writes the user's volamos
state. No `--cpu` and no `--jit`: the 68000 interpreter, as in the spike
whose compiles were byte-identical to the emulator's.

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

## Tests

`tools/tests/test_volamos.cpp` against a fake volamos
(`tools/tests/fake_volamos.c`, built as `volamos` in its own directory,
its behaviour set by environment variables `FAKE_VOLAMOS_*`): finding it,
the switch, a version below the minimum, at it, above it and an
unreadable one, the argument lists of a plain compile, a `build=` part
and a `cli=ab3` compile, the ends of a call (a fake that waits for the
host limit included).
