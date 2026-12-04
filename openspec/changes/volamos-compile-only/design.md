# Design

## Context

See proposal.md, "Why". The facts this design rests on:

- Every compile of the candidates goes through one staged volume per
  configuration or cell: `corpus_stage` (`tests/corpus/runner/corpus.c`)
  copies the compiler, `ted` (tedstub), `deflibs`, `acidlibs`, the files
  and the sources into `RUN/CONFIG/vol/` and writes the job list
  `vol/jobs` (`log=`, `defaults=`, `runerr=off`, `overflow=on`, `job=`,
  `build_job=`, the `jobline=` lines, an editor `run=`). The AmigaDOS
  script (`compile_part`, `build_parts`) only assigns `blitz2:`, sets the
  Stack, calls `blitz2:blitz2 CORPUS:jobs >CORPUS:out/blitz2.out` and
  appends `rc=$RC`. The command-line form (`cli=ab3`) also assigns
  `Blitz3:` and changes into `CORPUS:src`.
- A comparison with the prev build is a pass with `run=off` and the
  configurations `clib` and `prev|exe:clib`, run by `corpus_run`: the
  model's `PREFIX_ID_prev` through `corpusrun case --prev` (`prev_run`,
  `cr_prev_pass` in `caserun.c`), the old-form `NAME_prev` and
  `compiler_prev` through `corpusrun pass` (`cmake/prev.cmake`), the
  selftests `compiler_selftest_*_prev` through `compiler_prev_selftest`
  (`tests/corpus/CMakeLists.txt`) and `blitz2_selftest_model_*_prev`
  through `prev_model_test_command` (`tests/blitz2/CMakeLists.txt`).
- A case test runs its cells in `run_set` (`caserun.c`): cells are
  grouped by `tc_session_key` (`tools/lib/testconf/testmatrix.c`: machine,
  rtg, timeout, hang-after, uae, floppy, mount, own) and each group runs in
  one session (`run_session`, script `cr_session_script`: compiles first,
  then runs). Compile-only cases (they assert `end.run`) run alone and
  are never bundled (`tj_bundle_case`, `tj_case_alone`).
- Amiberry is found at run time through `PATH` (`find_program` in
  `tools/lib/amiga_emulation/amiga_emulation.c`); a session ends as
  `done`, `timeout`, `halt`, `exited` or `failed`, and each session writes
  an `@stat` line (`tools/lib/teststats/statline.h`: unknown keys are
  ignored, `machine` and `snapshot` are free values;
  `teststats.c` counts only `snapshot=restored` as warm).
- volamos 0.25.0 (spike-report.md): exit status = the guest's rc, 97
  timeout, 98 a failed run (CPU stop, unhandled library call); no
  AmigaDOS shell, so the runner does the script's work; `--no-config` and
  `--volumes-dir` keep the user's `~/.volamos*` out. The spike's command:
  `volamos --no-config --volumes-dir WORK/sys -V CORPUS:WORK/vol -a blitz2:CORPUS:blitz2 --stack 40000 --timeout 300 WORK/vol/blitz2/blitz2 CORPUS:jobs`.

## Goals / Non-Goals

**Goals:**
- No emulator session for a candidate that volamos can compile; the same
  verdict as in the emulator for every test in scope.
- Nothing changes for a machine without volamos.

**Non-Goals:**
- A preset of its own (option B of the spike named one, `quick`; the
  user's choice is the narrow B inside the existing presets).
- Parallel volamos compiles inside one batch pass (the batches stay).
- Changing the ctest registration of the tests in scope (names, labels,
  time limits, fixtures).

## Decisions

### D1 One library, two integration points

`tools/lib/volamos/` (C, rule 6) holds: finding `volamos` in `PATH`, the
version check (D5), building the argument list from a staged volume
(D4), running it with its stdout to a file and its stderr to
`volamos.log`, the time it took, and the mapping of its exit status
(D7). Two callers: `corpus_run` (all passes of the candidates: the prev
comparisons and their selftests) and `run_set` in `caserun.c` (the cells
of compile-only cases). The staging (`corpus_stage`, the job list) is
used unchanged, so both runtimes read the same volume.

Alternative: a fake "session" behind the `amiga_emulation` API, so that
`corpus_run` and `run_session` stay as they are. Rejected: that API
carries an AmigaDOS script, mounts and snapshots; volamos has no shell, and
the runner would have to parse its own script back.

### D2 Candidates are marked, not guessed

A pass is a candidate only with the new pass key `host_compile=on`
(`corpus.h`; `corpus_parse` refuses it together with `run=on` unless the
pass is a cell pass, `cell=on`). It is written by `prev_compile_test`
(`cmake/prev.cmake`, every `NAME_prev`), `cr_prev_pass` (every model
`PREFIX_ID_prev`, its selftests included) and `compiler_prev_selftest`.
`prev_compile_plain_pass` (`compiler_prev`) does not write it. A case
cell is a candidate when it is on the side port and its effective
`end.run` assertion is `not exists` (a new `tj_compile_only` in
`tools/lib/testjudge`, beside `tj_bundle_case`), and nothing of the case
says that its program runs: no assertion other than a default on what
only a run shows (`requester`, `output`, `serial`, `inject`,
`run.NS.NAME` and its `rc` and `output`), no `!ExpectError` and no
`!RunProgram` in the case. `end.run` `not exists` alone also holds for a
program that stops at a runtime error before the end entry of its run;
such a cell is excluded before the host compile is tried (round entry
"2026-12-04 Findings of the implementation: hangstub and runtime-error
cases": "Vorab ausschließen"), and the output names the reason. The rule
comes from the case's own assertions, so no key has to be kept up to date;
of the 81 cases of compile-share.md, appendix A2, it keeps out exactly the
11 whose program runs (9 assert the requester "Software Failure", one the
report of inject, one starts a program). The fallback of D6 for a compile
that writes the executable stays as a safety net.

Alternative: every `run=off` pass. Rejected: it would take in the site
example compile groups, `compiler_prev` and the equivalence passes, which
the user's decision does not name and which lose as batches
(compile-share.md).

### D3 The selection rule

`corpus_host_refusal(pass)` returns NULL (host) or the first reason:
`machine` other than the default, `uae`, `rtg`, `floppy`, `mount`,
`serial=on`, `wrap`, `editrun=on`, a `jobline=` with `run=` (or `menu=`),
`remove`, `defaultdbug`, `cli=amiblitz3`, a configuration whose compiler
is not this build's or the prev build's (original material), more than
one source, a source of more than `CORPUS_HOST_MAX_BYTES` (16384) bytes
(round entry "2026-12-04 Large compiles stay in the emulator; a short
host limit as a safety net": "(a) mit (b) als Sicherheitsnetz"; the
break-even of a host compile against a warm emulator session,
measurement.md, "Host limits"; runtime error checking does not change
the time per byte, so it has no weight). The keys of a run (`launcher`, `runwrap`, `gate`, ...) do not
count: the host never runs them. A case cell is first turned into its
pass (`cr_cell_pass`, as now) and judged by the same function, so the
rule exists once. `build=` parts (data sources) are allowed: each is one
more volamos call. Every condition has a case in `test_corpus.c` (D10).

### D4 The volamos call

A call starts only with a host slot (D11). Per configuration or cell, in
the order of the AmigaDOS script: each
`build=` part, then the main compile. Arguments: `--no-config
--volumes-dir RUN/CONFIG/emu/volamos-sys -V CORPUS:RUN/CONFIG/vol -a
blitz2:CORPUS:blitz2` (a part: `CORPUS:PART/blitz2`) `--stack N --timeout
T`, the compiler's host path and `CORPUS:jobs` (a part: `CORPUS:PART/jobs`).
`cli=ab3`: also `-a Blitz3:CORPUS:Blitz3 --cwd CORPUS:src` and the
arguments of `compile_part` (`-s`, `-e`, `-r`). stdout goes to
`out/blitz2.out` (a part: `PART/blitz2.out`), then `rc=N` is appended as
the script's `Echo` does. No `--cpu` and no `--jit`: the spike's
byte-identical results were made so; task 6.1 checks the rest.

### D5 The minimum version

`VOLAMOS_VERSION_MIN` 0.25.0 (inclusive) in
`tools/lib/volamos/volamos.h`; there is no upper bound (round entry
"2026-12-04 No upper bound for the volamos version": "Umsetzen, aber
keine Obergrenze"). The runner runs `volamos --version` once per process
and parses the first `X.Y.Z` of its first line (0.25.0 prints `volamos
0.25.0`, task 1.1). Below the minimum or unreadable: no host compile,
one line `volamos X.Y.Z below 0.25.0: compiles in the emulator` (or
`volamos version unreadable: ...`). A newer release is used as it is;
the tests in scope show a change of its behaviour as a failure or a
fallback.

Alternative: check at configure time (CMake). Rejected: `PATH` at test
time decides, as for Amiberry, and a configure check would go stale when
volamos is installed or updated without a reconfigure.

### D6 Fallback and one runtime per comparison

All configurations of a pass run under volamos or all in the emulator: if
one ends with a fallback reason (D7), the pass stops the host compiles
still running, discards every host result, re-stages (`corpus_stage`) and
runs as today. A case cell falls back
alone (cells are judged against expectations, not against each other).
A compile-only cell whose host compile leaves the executable its run
would start (`out/NAME`) falls back too: in the emulator it would have
run, and the verdict must not depend on the runtime. Without volamos,
below the minimum or with `BB2C_VOLAMOS=0`, nothing is tried. 77 comes only
from the emulator path, as today ("Decisions of the user" below).

### D7 Ends and reports

| volamos | Session end | What happens |
|---|---|---|
| exit 0 to 96, 99 to 255 | `done` | the compiler's rc; `rc=N` behind `blitz2.out` |
| exit 97 | `timeout` | judged as an emulator timeout (the prev comparison's "no result" path, the hangstub selftests) |
| exit 98, a signal, exec fails | - | fallback (D6), `volamos.log` kept in the run directory, one line naming it |
| still running at the host limit | - | killed by the runner (`VOLAMOS_SLOW`), fallback (D6), one line `volamos stopped (longer than the host limit of N s)` |

The host limit is `CORPUS_HOST_LIMIT` (20 s; the pass key `host_limit=`
sets another, e.g. 2 s in `volamos_fallback_slow`), used only when it is
below the session's limit: about twice the time the largest source the
host takes needs under a full run's load (measurement.md, "Host limits";
round entry "2026-12-04 Large compiles stay in the emulator": "(a) mit
(b) als Sicherheitsnetz"). It is a kill by the runner, not a lower
`--timeout` of volamos, so that 97 keeps meaning the session's limit
(coordinator, 2026-12-05). With the limit below the session's, a host
compile never ends a test as `timeout`; a compiler that never ends falls
back and ends in the emulator as before.

One `@stat` line per host compile group (a configuration or a cell):
`machine=volamos snapshot=host session=T wait=W timed=T limit=L
end=E` (W: the wait for the host slot, D11), the verdict as the emulator
path writes it. `teststats.c` counts
`snapshot=host` like `restored`. A pass prints `corpus: CONFIG: volamos
(host)` where it now prints `emulator session`. A guest rc of 97 or 98
cannot be told from volamos' own: blitz2 and tedstub return 0, 5, 10 or
20, so this is accepted (risk below).

### D8 Scheduling

`tc_session_key` is unchanged. `run_set` first runs the host candidates
of the set, one after the other (0.2 s each), then groups the rest and
the fallbacks by session key as now. `corpus_run` runs the configurations
of a host pass at most `parallel` at a time, like sessions, with host
slots of their own (D11). The ctest properties stay (label `emulator`, the time limit with
`EMULATION_QUEUE_WAIT`): every candidate may fall back. Host compiles are
bounded by the host slots (D11), not by `AMIGA_EMULATION_MAX`. The measured
COST (`tests/data/test-costs.txt`) of the tests that move drops with the
next refresh (task 6.3); until then ctest only starts them earlier.

### D9 The switch

`BB2C_VOLAMOS=0` turns host compiles off for one ctest run (the samples
of the old path in tasks 3.3, 4.3 and 6.1). No cache option: the
runtime decides, as for Amiberry.

### D10 Tests

Host (preset `host`): `tools/tests/test_volamos.cpp` with a fake
`volamos` (`tools/tests/fake_volamos.c`, a host C program whose version,
exit status, output and a file it writes are set by environment
variables): not in `PATH`, below the minimum, at it, above it (used),
unreadable,
`BB2C_VOLAMOS=0`; the argument list of a plain, a `build=` and a `cli=ab3`
volume; exit 0, 5, 97, 98, a signal; `rc=N` appended. `test_corpus.c`:
`corpus_host_refusal` with one broken pass per condition of D3 and the
plain pass; `host_compile=on` with `run=on` refused by `corpus_parse`.
`test_caserun.c`: `tj_compile_only` (default `end.run`, `not exists`, a
deviation only on the side originals, an assertion on what only a run
shows, `!ExpectError`), a host cell not in any session
group, the fallback cell back in its group. `teststats`: a `snapshot=host`
line counted warm. `compiler_selftest_volamos_timeout_prev` (label emulator, no session:
the fake ends prev with 97, the real volamos compiles clib; skipped
without volamos). Emulator label (they need Amiberry for the fallback):
`volamos_fallback_98` (fake exits 98 for `prev`: the pass runs both
configurations in the emulator and passes), `volamos_fallback_exe` (fake
writes `out/NAME` for a compile-only case: the cell runs in the emulator),
`volamos_fallback_slow` (fake waits 60 s for `prev`, `host_limit=2`: the
pass falls back as for 98). The rework (group 7): `test_volamos.cpp` with
the host limit (killed, slow; a limit at or above `--timeout` not used)
and the host slots (the limit's sources and broken values, a full set
without wait, the measured wait); `test_corpus.c` with a source at the
size limit and one byte over it, with and without runtime error checking,
and `host_limit=`.

### D11 Host slots

Round entry "2026-12-05 A limit on concurrent host compiles" ("Ja,
begrenzen (Recommended)"): the volamos calls of all runners of the
machine hold slots of their own, the flock slots of
`amiga_emulation_slot` in `$XDG_RUNTIME_DIR/volamos-slots` (else
`/tmp/volamos-slots-UID`): `volamos_slot_take` in `tools/lib/volamos`.
The limit: `BB2C_VOLAMOS_MAX` (0 = no limit), else the file `max` of that
directory, else `VOLAMOS_SLOTS_DEFAULT` = 2 (measurement.md, "Host
slots"). A pass waits for a slot only while none of its configurations
runs; with one running it takes a free slot or tries again after an end
(as a runner with emulator sessions does), so it cannot block itself. A
call frees its slot at its end. The time from a configuration's first
try to its slot is its `wait`.

Alternative: host compiles take slots of the emulator's directory, so
that both share one limit within the cores. Rejected: a slot there
belongs to a session with a supervisor and snapshot directories; a
volamos call holding one would be a holder that code does not know.

### Overlaps with open changes

| File | Open change |
|---|---|
| `tools/lib/teststats/statline.h` (doc comment), `teststats.c`, `teststats.h` | `buffer-access-annotations` (`statline.c` `put_value`, header annotations of `teststats`) |
| `tools/lib/testjudge/testjudge.h`, `tools/lib/testconf/` headers, the new `tools/lib/volamos/volamos.h` | `buffer-access-annotations` (annotates the headers of `tools/lib/`) |
| `tools/tests/CMakeLists.txt` | `ab3-libs-variant` (new snitch tests), `buffer-access-annotations` |
| `tests/README.md` | `ab3-libs-variant`, `ab3-mode-g5`, `blitz-coverage`, `coverage-ted-libs` |
| `TODO.md` (if a line is added) | `ab3-libs-variant`, `ab3-mode-g5`, `blitz-coverage`, `buffer-access-annotations`, `coverage-ted-libs` |

`ab3-mode-g5` edits `tests/corpus/runner/cmd_cd.cpp`, which this change
does not touch. No order is set (choice below).

### Choices of the planning agent (D-011 (b); for coordinator-decisions)

- Candidates marked by a pass key and `tj_compile_only` (D2), not every
  `run=off` pass. `Point: the marking misses a test the user meant — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`.
- Old-form `NAME_prev` and `compiler_selftest_*_prev` are in scope: the
  round entry's wording names "the *_prev comparisons" and "the prev
  selftests" without restricting them to the model. `compiler_prev` is
  out as a batch. `Point: the user meant only the model's comparisons — L2 Possible / I2 Medium / E2 Reasoned → Plan`.
- One source per candidate pass (D3). `Point: a one-source rule leaves a small multi-source pass in the emulator that would gain — L2 Possible / I1 Low / E2 Reasoned → Monitor`.
- Every machine but the default stays, a500-204 included (the round
  entry lists a500/a500-68010/a600 as examples of "the cells bound to the
  emulator"; volamos models Kickstart 3.1 only). `Point — L1 Unlikely / I1 Low / E3 Proven (spike-report.md, "What volamos is") → Monitor`.
- Mounts stay in the emulator (no read-only volume in volamos is known).
  `Point: many compile-only cells carry a mount and fall back — L2 Possible / I1 Low / E1 Assumption → Monitor` (task 6.2 counts the refusals by reason).
- 98 falls back instead of mapping to `halt` (D7). `Point — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`.
- 97 maps to `timeout` (D7). `Point: a compile that the emulator finishes times out under the slower interpreter — L1 Unlikely / I2 Medium / E3 Proven (0.2 s per small compile against limits of 90 s and more) → Monitor`.
- A compile-only cell that writes an executable falls back (D6).
  `Point — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`.
- Minimum 0.25.0 in a header, no upper bound (D5): the user's decision
  ("Decisions of the user" below), not a choice of the planning agent.
- The measurement's "before" comes from the emulator `@stat` lines of
  existing data (`tests/data/test-costs.txt`, compile-share.md), and the
  path without volamos is checked by samples with `BB2C_VOLAMOS=0`: the
  user's decision ("Decisions of the user" below).
- No order with the overlapping open changes; the second to merge
  rebases (text and header annotations only). `Point — L2 Possible / I2 Medium / E3 Proven (their tasks.md) → Plan`.

By precedent (step 1): compiles of library tests on a500, a500-68010 and
a600 stay in the emulator in this change (round volamos-tests, "A plus the
narrow B", 2026-12-04: "the cells bound to the emulator (inject, editor
run, a500/a500-68010/a600, uae settings, TED, ab3_cli, originals) stay in
the emulator"); whether they may move later (compile-share.md, question 2)
stays open and is not needed here.

## Risks / Trade-offs

- [A compile that opens a requester: the emulator session hangs until its
  limit, volamos' stub intuition answers and the compile goes on] → none
  seen in the spike's compiles; task 6.1 compares the verdicts of every
  test in scope in both runtimes.
- [volamos is before 1.0 and changes weekly; a newer release is used
  without a check of its own (D5, no upper bound)] → a change of its
  behaviour shows as a failure or a fallback of the tests in scope;
  `BB2C_VOLAMOS=0` or an older volamos in `PATH` takes it out.
- [Executables with runtime error checking differ between runtimes] → one
  runtime per comparison (D6); no committed data hold such an executable
  unmasked (compile-share.md, "Executables compared with recorded data").
- [A guest rc of 97 or 98 is read as volamos' own] → blitz2 and tedstub
  never return them; a wrong reading gives `timeout` or a fallback, both
  visible in the output.
- [Host CPU: compiles beside 8 to 10 emulators on a notebook] → a small
  compile is 0.165 s CPU; the prev part adds about 400 to 700 s CPU per
  run (compile-share.md); task 6.2 measures the wall time.
- [The interplay with the snapshot and slot logic] → host compiles take
  no emulator slot and no snapshot (slots of their own, D11); fallbacks
  use the normal path.
- [A compile that is faster in the emulator runs on the host] → the size
  limit of D3 keeps the large sources in the emulator; one that is slow
  anyway (load) is stopped at the host limit (D7) and falls back, the
  host time spent so far lost (at most 20 s per configuration).
- [Emulator and host slots together are more than the cores] → 8
  emulator slots (this machine's `max`) and 2 host slots are 10
  processes on 8 cores; lowering either `max` file keeps them within
  (measurement.md, "Host slots").

## Migration Plan

Nothing to migrate: without volamos the tests run as before. Rollback:
revert the change, or `BB2C_VOLAMOS=0`.

## Decisions of the user

Round entry "2026-12-04 Without volamos: the emulator; the user installs
volamos" (decisions repository, `rounds/volamos-tests/decisions.md`):

- Without volamos, or with a version below the minimum, the
  compile-only tests compile in the emulator; a test returns 77 only when
  neither volamos nor an emulator is there. The user's answer: "Emulator
  (Recommended)" (the plan's option a). The entry "A plus the narrow B"
  names the tool as optional and found through `PATH`; "77 without it" was
  the coordinator's wording there, not the user's answer.
- The user installs volamos 0.25.0 into `PATH` on this machine ("Ich
  selbst"). Agents do not install it: tasks 1.1 and 6.2 check
  `volamos --version` and stop and report to the coordinator when it is
  below the minimum.

Round entry "2026-12-04 No upper bound for the volamos version": "Umsetzen,
aber keine Obergrenze". The version check has the minimum 0.25.0 only
(D5); there is no `VOLAMOS_VERSION_BELOW`, no commit that raises a pin
and no case of a version above a range.

Round entry "2026-12-04 One full all run, samples without volamos" (the
user's counter-question: "warum zwei volle all-Läufe? ..."): task 6.1 is
one full `all` run with volamos (`BLITZ2_PREV=ON`, clean rebuild); the
path without volamos is checked by samples with `BB2C_VOLAMOS=0` (the
tests of 3.3 and 4.3 and about 10 candidates of the different kinds:
prev comparisons, compile-only cases, prev selftests). The "before"
figures of 6.2 come from the emulator `@stat` lines of existing data
(`tests/data/test-costs.txt`, compile-share.md), not from a second full
run.

## Findings of the implementation (2026-12-04)

- hangstub (the prev compiler of the "lost" selftests,
  `compiler_selftest_lost_*_prev`, `blitz2_selftest_model_differs_prev`,
  `_intended_prev`) calls `Wait(0)`; volamos 0.25.0 ends that at once with
  exit status 98 ("Wait(0x00000000) would deadlock: no other task is
  runnable"), not by `--timeout`. By D7 that is a fallback: the pass
  compiles both configurations again in the emulator, where hangstub runs
  into the session's limit as before; the verdicts are the same. The
  user's decision ("Spec anpassen"): the spec gets the scenario "A deadlock
  falls back to the emulator"; the timeout scenario (97) stays and is
  checked by `compiler_selftest_volamos_timeout_prev`: a fake volamos
  (`FAKE_VOLAMOS_REAL` runs the real one for clib) ends prev with 97, the
  pass reports `session prev: timeout` and the compile without a result
  (intended), and its `@stat` line has `end=timeout`. hangstub is
  unchanged. The test sets up its own `PATH` and unsets `BB2C_VOLAMOS`, so
  it compiles on the host also in a run with `BB2C_VOLAMOS=0`; without a
  real volamos it is skipped.
- `end.run = "not exists"` holds for a compile that fails and for a program
  that ends before the end entry of its run. Of the 81 cases of
  compile-share.md, appendix A2, 70 only compile; 11 (the nine
  `blitz2_expr_tsr_div0_trap__*`, `bug_orig_speaklib_finit_without_init`,
  `regression_wbstartuplib_without_wbstartup`) compile and run a program
  that stops at a runtime error. The first implementation found them only
  by the fallback of D6 (their host compile wrote the executable). The
  user's decision ("Vorab ausschließen") excludes them before the host
  compile: D2 now also asks that nothing of the case says its program runs.
  The rerun: 70 on the host, 11 in the emulator with the reason ("the
  program runs (requester asserted)" 9, "(inject asserted)" 1,
  "(!RunProgram in the case)" 1), no fallback of the executable kind.
  compile-share.md's estimate counts the 11 as saved sessions.
- `blitz2_selftest_model_local_data_prev` and
  `_local_data_differs_prev` compile the driver with its data sources in
  one pass (2 and 3 sources): by D3 they stay in the emulator. D3 stands
  (coordinator, 2026-12-04); task 3.1's check names them as refused.
- volamos ends with exit status 2 when it refuses its argument list (an
  unknown option); D7 reads that as the compiler's return code 2. The
  argument lists are fixed in the code and blitz2 never returns 2, so such
  a run shows as a compile without its RESULT line (a visible failure).
  `measurement.md`, "volamos 0.25.0".
