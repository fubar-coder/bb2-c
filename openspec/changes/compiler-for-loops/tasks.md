# Tasks

Every commit that changes results names them (`PREV_INTENDED`; a long list in
this directory).

## 1. Before the loops

- [x] 1.1 Tests of today's loops on main: the scenarios of `compiler/for-loops` that hold today, all counter types, step 0, Byte and Word wrap, `Next j,i`, order of evaluation, shared procedure locals, loops in SetInt routines, `RunErrsOff`/`RunErrsOn` between For and Next. A case that the original does otherwise declares it. Verify: they pass on the unchanged compiler, with checks on and off.
- [x] 1.2 The second head in all frames (procedures, main program, SetInt, SetErr) with `ctrlcend`, always 0; `docs/blitz2/call-frames.md`. Verify: `frames-*`, `runerrs-*`, the Ctrl-C tests and `debugger_*` pass with both library sets; executables without runtime error checking are byte-identical.
- [x] 1.3 A perf bench of the loop forms (constant, dynamic end, dynamic step, negative step, each counter type, array counter; with and without checks). Verify: the values of today's compiler are in design.md.

## 2. The loops without runtime error checking

- [x] 2.1 Constant end and step in the instructions, simple counters addressed directly. Verify: 1.1 passes; the scenario "A constant loop" passes.
- [x] 2.2 Dynamic values and computed counters on the stack. Verify: 1.1, "A dynamic end value" and "Recursion through Gosub" pass.
- [x] 2.3 Measure the comparison at the start against the end of the loop and take the faster. Verify: the bench before and after is in design.md; budgets set; no other bench is slower.
- [x] 2.4 Pop For with the marks per block. Verify: the scenarios of "Pop For removes a loop" pass.

## 3. The loops with runtime error checking

- [x] 3.1 The list instead of `fO`; the check in gosublib. Verify: the scenarios of "Open loops form a list" and "Next and Pop For check the open loop" pass, also with the CD's `acidlibs`; the test fails with the check taken out.
- [x] 3.2 SetErr and SetInt with open loops. Verify: "An error in a loop" and "Loops in both" pass.
- [x] 3.3 Return and Pop Gosub in an open loop. Verify: `return_open_for` in `frames-gosub` passes unchanged, also for a constant loop.
- [x] 3.4 The debugger: OVR on a For (U1). Verify: `tests/debugger/scripts/flow.drv` passes unchanged; if that needs extra work, OVR may stop in the body (the user: not required if it gets too complicated), and the spec `editor/debugger`, `flow.drv` and the debugger's docs are amended.
- [x] 3.5 debuglib: when a line of EVL or EXC ends with a runtime error, `direrr` takes its open loops out of the list, as it does its Gosubs (#1445). Verify: a debugger session in which the line calls a Function or a subroutine that fails inside a For, while the program is stopped inside a loop of its own; the program's next Next runs without an error. It fails without the change.
- [x] 3.6 `docs/blitz2/call-frames.md`, `deviations.md` and `extensions.md`. Verify: review; current state only.

## 4. Jumps

- [x] 4.1 Loops of labels and jumps recorded; the errors for a jump between loops and for On..Goto. Verify: the scenarios pass, forward and backward; `memory_a500` passes or its change is named.
- [x] 4.2 The warnings `forenter`, `popforstay` and `forleave`, with their entries wherever the docs and the site list the warnings, each with an example and what to change (`popforstay`: an If block with Pop For and no Goto, Return or End behind it). Verify: the scenarios of `compiler/warnings` pass; the CD's sources compile with the same results, and the list of their warnings is in this directory.
- [x] 4.3 The site: the errors with what to change, the warnings, Pop For. Verify: `ctest --preset site`.

## 5. Acceptance

- [x] 5.1 Clean rebuild without warnings; `ctest` presets `all`, `bug-orig`, `originals`, `perf`, `site`. Verify: no failure beyond the known ones; the outputs of the corpus are unchanged. Done 2026-12-27 on 74f05f06c: no warnings; `all` 3598/3598, `originals` 2124/2125 (`memory_a500`; it passes with the reference values lowered by the user's decision), `bug-orig` the 19 known ones, `perf` 30/30, `site` 25/25.
- [x] 5.2 The report of #1440: cycles, code size, stack use on the A500, before and after. Verify: in this directory.
- [x] 5.3 `openspec validate compiler-for-loops --strict`. Verify: passes.

## Workflow follow-up

- A comment on #1440 and on #1430 (the second list), the texts shown to the user first.
- Archive the change.
