# Tasks

## 0. Answers

- [x] 0.1 The user's answers to Q1-Q5 (design.md, "Open Questions") recorded by the coordinator in `rounds/first-release/decisions.md`; the spec `editor/debugger`, design and these tasks adjusted with `openspec-update-change` where an answer differs from the recommendation. Verify: `openspec validate debugger-c-port --strict` passes; no open question left in design.md.

## 1. The original's behaviour

- [x] 1.1 Run the CD's `BLITZ2/DEFAULTDBUG` in the emulator (a one-off session with `amiga_emulation`, `SCREENSHOT`; the CD is fetched, nothing is checked in) with a program that stops (`Stop`), steps, traces through a Gosub and a For loop, runs into a runtime error, and with `<<`, `>>`, the level toggle, SKP, EVL, EXC, Esc and the close gadget; the screenshots and a short description per gadget into `openspec/changes/debugger-c-port/reports/original-module.md`. No code or bytes of the module are taken over. Verify: the report names what each gadget shows; any difference to the spec of this change is sent to the coordinator as a question before group 2 starts.

## 2. The module

- [x] 2.1 `programs/defaultdbug/` with `CMakeLists.txt` (D1: frame options, no `-fbaserel`, libgcc helpers only, `hunkcheck start` 0:4efa and `checklink-ks13` after every link, both with a broken twin in ctest), `add_subdirectory` in the top-level `CMakeLists.txt`, the frame (entry, `l2` with the handler table, cleanup, the UI process's loop), `docs/structure.md` row. Verify: a clean `cmake --build --preset amiga` without warnings; the twins fail with their message.
- [x] 2.2 The OS-free core `programs/defaultdbug/src/core/` (D4, D5, D6, D7): detokenising into a bounded buffer with the token list (tokens, `$90 cc`, umlaut codes 26-31, "?????"), the column of an offset, the history ring and its view (`<<`, `>>`, "AT END OF BUFFER" at both ends), the level test, the text model's rows: the source lines around the shown statement (the item list's `prev`/`next`, its ends), the part of a long line that holds the statement, the included-file line; host tests in `programs/defaultdbug/tests/host/` (snitch, one program per test file). Verify: the host tests pass in `ctest --preset host` and with `-DHOST_SANITIZE=ON`.
- [x] 2.3 The handlers (D2, D3): the state handler in assembler (ring write, stop word, level), the event queue, the super/user/eval/cleanup handlers, the wait handler with the flag test of the state block. Verify: a `tests/debugger/` emulator test (2.7) stops at `Stop` and EVALUATE is served while stopped.
- [x] 2.4 The window (D7): one resizable window "Blitz Debugger" with the gadget row BRK STP OVR SKP TRC RUN `<<` `>>` EXC EVL (IDs 1-10; OVR steps over, D6), the gadget row alone at the start, one source line and the message line at the first output, more lines when taller; the EVL/EXC input window; disabled gadgets; the front screen check; Esc and the close gadget end the program; at an error DisplayBeep, ScreenToFront, ActivateWindow; the help of the gadget under the pointer in the title (`dbg_hit`, `dbg_title`, host test `defaultdbug_gadgets`); drawing of the text model in topaz 8, the model in `UserData`. Verify: the tests of 2.7.
- [ ] 2.5 The stack of the UI process: the low-water mark of the 4096-byte stack measured once in the emulator (A500 1.3 and A1200) with a probe build in the scratchpad, the result in design.md (D11). Verify: the measured reserve is noted; below 1 KB free goes to the coordinator.
- [ ] 2.6 Size: the size of `defaultdbug` in design D11 and the measured work disk blocks. Verify: `ls -l build/amiga/programs/defaultdbug/defaultdbug` against the estimate; above 20 KB goes to the coordinator.
- [x] 2.7 `teddrive`: a command `dbgtext ["TEXT"]` on the named window (`win "TITLE"`, task 1.1): its text model's rows into the log, with TEXT waiting until a row holds it; fails without the model's magic; `tests/debugger/` (label `emulator`): the sessions of design D8 (Stop with context, STP, OVR over a Gosub and a For loop, SKP, runtime error, `<<`/`>>`/"AT END OF BUFFER" at both ends, EVL/EXC and a direct-mode error, TRC then BRK, the close gadget to the idle editor), the title help after a `wmouse` over OVR (a synthetic MOUSEMOVE); each with a broken twin; `tests/README.md` section. Verify: the tests pass on the A1200 machine; the twins fail with their reason.
- [x] 2.8 `docs/defaultdbug/README.md`: the protocol of design "Context" (with file:line), the behaviour per gadget, the differences to the original module (task 1.1), to `dhandler.bb2` and to the manual (e.g. the title, "AT END OF BUFFER" at both ends, the line at `Stop`, lines in included files, the history size, OVR and its `Select` limit), the known limits (Risks). Verify: read against the spec and design.

## 3. Release and tests of the release

- [ ] 3.1 `cmake/release.cmake` stages the built `defaultdbug` (D9); `cmake/release/defaultdbug.cmake` becomes the test `dhandler_bb2_compile` (label `release`: the port's `blitz2-compiler` compiles `archive/sources/dhandler-2.10/dhandler.bb2` to an executable) with its broken twin; `archive/` untouched. Verify: `cmake --build --preset amiga --target release-packages`; the work disk holds the C module (`hdftool list`, size); `ctest -R dhandler_bb2_compile` passes, the twin fails.
- [ ] 3.2 `memdrv` steps `dbgtext TITLE TEXT` (wait until the text model of window TITLE has a row with TEXT) and `wclose TITLE` (CLOSEWINDOW to the window TITLE: the gadget ID 1 is BRK now, not END); `release_start_a500`/`release_start_a1200` check the row `a(i)=1` at the runtime error (D8) and end both programs with the close gadget; `release_start_nodebugger_broken` unchanged. Verify: `ctest --preset release` emulator tests pass on both machines.
- [ ] 3.3 The site: `compared-with-original/running-blitz2.md` a section on the debugger module (what it shows, the gadgets, the differences of 2.8, the source of the original not available). Verify: `ctest --preset site` passes.
- [ ] 3.4 `TODO.md`: the entry "`defaultdbug` built by the port" corrected (the C port replaces "Translating the debugger to C is a project of its own, after the port"); the user's later wish (design "Later work") as an open item. Verify: read.

## 4. Integration

- [ ] 4.1 The checks of CLAUDE.md rule 5 for this change: `ctest --preset host`, the tests of `tests/debugger/`, the release tests; the prev build shows no difference (`prev_results`, corpus: no `PREV_INTENDED`). Verify: the logs' summaries in the report.

## Workflow follow-up

- After the merge: `first-release` revised with `openspec-update-change` (design D10, Q5): proposal, design Q1 paragraph, floppy table and non-goal, tasks 2.5, 4.6, 5.2, the deltas `tooling/release-packages` and `testing/release-checks`.
- A GitHub issue for the finding of D4 (`dodetoke`/`dofindoff` and the `$90 cc` pair), if the coordinator files one.
