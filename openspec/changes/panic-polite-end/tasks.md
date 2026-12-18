# Tasks

## 1. The polite end

- [x] 1.1 `shared/progrun/progrun.c`: `debugproc` also returns the service table; a new `askend()` asks once through `ltable[6]` (`run_call`), starts a timer request of 2 s whose reply port uses the signal bit of `panicmask`, waits with `Wait(panicmask)` and ends on `runended`, on a second !PANIC! (a set `panicvar` and `run_panic()` reports the gadget: hard end) or at the limit; once the debugger's process is gone it waits for `runended` without a limit (design 2-4; the timer request aborted on every way out). `progrun_run` calls it after `run_panic()` and before the hard end; a polite end goes on as a normal end (design 6). Verify: `ctest --preset host` and the sessions of 2.x.
- [x] 1.2 Host call `run_waiting()` in `shared/progrun/progrun.h`, implemented by TED (`programs/ted/src/compui/stopreq.c`: the requester text `QUITTING!` in place of `EXECUTING`) and by the headless editor (`shared/edstub/run.c`: a line). Verify: a teddrive session sees the text while a blocking program is panicked (2.3).
- [x] 1.3 The #24 comment in `progrun.c` and the doc comments of the new functions name the current behaviour (polite with the debugger, hard otherwise). Verify: review of the diff; the build has no warnings.

## 2. Tests (`tests/debugger`, teddrive, each session with a `@twin`)

- [x] 2.1 Polite, running: a program with a screen, a file opened for writing and a `VWait` loop; !PANIC!; then a check that the screen is gone and the file can be opened for writing; RUN again works. Verify: the test fails without 1.1 and passes with it.
- [x] 2.2 Polite, stopped: the program stopped in the port's debug module (BRK or `Stop`); !PANIC! ends it politely; another program runs. Verify: as 2.1.
- [x] 2.3 The limit: a program in `VWait 500` with the debugger; !PANIC!; the waiting text is shown; the editor is back after 2-3 s; another program compiled and run. Verify: passes; the time is within the session's limit.
- [x] 2.4 Second click: the program of 2.3; !PANIC! twice; the editor is back at once. Verify: passes; well under the 2 s.
- [x] 2.5 Without the debugger: the program of 2.3 with runtime error checking off; !PANIC! removes it at once. Verify: passes.
- [x] 2.6 `debugger_panic` and `debugger_panicstop` keep testing the hard end (#1431, #1433, #1434, #1436; design 7): `panic.bas` blocks in `VWait 500`, `panicstop.drv` clicks !PANIC! twice. Verify: each of them fails with the corresponding fix reverted, as before.
- [x] 2.7 Kickstart 1.3: one polite session (2.1's program) through `tests/debugger/ks13.cmake`; `tests/memory/memdrv.c` gets a way to press the untitled !PANIC! requester if needed. Verify: passes on the a500 configuration.
- [x] 2.8 The CD's debug module: a running program ends politely, a stopped one is removed after the wait. Verify: one session with the CD's DEFAULTDBUG (label `originals`), passes.

## 3. Results, docs, site

- [x] 3.1 `tests/memory/budgets.txt`: the reference values measured anew with this build, lowered by what the change costs; the commit message names the lowering. Verify: `ctest -R '^memory_a500'` passes.
- [x] 3.2 `docs/architecture.md` 3.8, `docs/defaultdbug/README.md` (!PANIC! with the module), `docs/blitz2/extensions.md` (the extension, #1437), `tests/README.md` (the new debugger sessions). Verify: review; texts current state only.
- [ ] 3.3 Main spec: the delta of `compiler/host-interface` applied at archive. Verify: `openspec validate panic-polite-end`.
- [x] 3.4 Proposal for the coordinator: the site entry (editor/debugger page and the extensions list; an author notices it). Verify: named in the report.

## 4. Acceptance

- [x] 4.1 `ctest --preset host`, the `debugger_*` and `ted_ab*` tests, `memory_a500*`, in the foreground with `-j`; the prev comparison shows no changed result (rule 3). Verify: all pass, `prev_results` passes.

## Workflow follow-up

- The coordinator: the site entry, closing #1437 after the push, the archive of the change.
