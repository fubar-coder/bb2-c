# Tasks

`seterr-pass-scope` is built first: there a handler already ends with each pass.

Tests follow the BASIC test model (`tests/README.md`); a test of `Defer` sets `extension = 1477`
(issue #1477). What needs a step or a skip in the debugger is tested in `tests/debugger/`.
Each group names its changed results with `-DPREV_INTENDED`. "Both modes" means with and
without runtime error checking. The facts with file and line are in the analysis of 2026-12-31
([analysis.md](analysis.md)).

## 1. Evidence

- [x] 1.1 Draft the issue of `Defer` for the coordinator; copy the analysis and the review into this change as `analysis.md` and `review.md`; verify that both hold no quotes of the user, that the design links them and that the issue number stands in this file
- [x] 1.2 Check the rule "the handler is the newest entry of its block" on a host model: random programs of blocks, loops, Gosubs, procedures, handlers and `Defer`s with an error at every point, against a reference that follows the decisions 13, 14, 15, 17, 18 and 25 literally; keep the model in this change, it is no part of the build; verify that both agree, and that the model finds a rule broken on purpose
- [x] 1.3 Prototype the runtime with records as 68000 code and measure the rows 1 to 7, 9 and 10 of the plan in the analysis and the list in design.md, "Costs"; settle the order in which the head is written, and check that an entry fits the 32 bytes of a record; record cycles and bytes in design.md, "Costs". Stop and report to the user if a `Defer` costs clearly more than a `SetErr`, with the place in the frame as the alternative
- [x] 1.4 Run a cleanup with a library call at an error raised inside a library, inside a Function in a string expression and three procedures deep, on Kickstart 1.3 and 3.1; verify A4, A5, the string work area and that the handler starts as before
- [x] 1.5 Prototype an error without a handler that is raised again at its place; verify that the requester shows the same message as without a `Defer` and that the trap handler gets the place of the error, and in `tests/debugger/` that the debugger stops with nothing unwound and goes on by step, skip and run
- [x] 1.6 Find how Ctrl-C can run the open `Defer`s without changing programs that have none; if that needs a change of runerrlib or exitslib, name the changed results and their bytes in design.md and ask the user before 4.5

## 2. The statement

The interface of the runtime for `Defer` is in the header of `libs/seterrlib/seterrlib.c`. Changed results: `libs/seterrlib/seterrlib.obj`;
the compiler of the commit before does not know the word, so `blitz2_defer_*_prev` differ.

Until group 3 is done a `Defer` compiles but does not run its statement: groups 2 and 3 are merged together.

- [x] 2.1 Add the token `Defer` with a number that AmiBlitz3 does not use, and its help text; verify that TED and the compiler read and write it in text and tokenised sources, and that a name such as `deferred` stays a name and that the numbers between stay unknown tokens
- [x] 2.2 Compile the deferred statement out of line with its debugger trap, and refuse everything the spec does not allow, `Defer(`, a `Defer` in SetInt and in an EXC line; verify the scenarios of "A Defer holds one call" and "Where a Defer is refused", a macro as the statement, `Free`, a numeric and a string function of a library (a new way to compile them, design), and each refused statement in a test of its own
- [x] 2.3 Count a `Defer` in the data of the first pass, in procedures too; verify with the dump of both passes over all test sources, and with a `Return`, `Pop` and `Goto` in front of the `Defer` in the source

## 3. The chain

- [x] 3.1 Add tests in both modes for the scenarios on blocks, leaving a block, order and calls; verify that they fail without the runtime
- [x] 3.2 Add cleanups to the records of `seterrlib`: add, link below the handler of the block, reached again, run at a removal with the registers of design.md, "The structure", kept; split the operation of `ClrErr` and `SetErr`, which keep the `Defer`s of their block, from that of a block end; run them at the end of a pass in a loop with a `Defer` directly in its body; put the removal at the first `Case` in front of taking the value off the stack; verify the tests of 3.1 on blocks and order, and that a program with a `SetErr` and no `Defer` behaves as before
- [x] 3.3 Run the `Defer`s at Return and Pop Gosub before the entry of the Gosub and the return address are touched, in a recursion and in a subroutine of a procedure too; verify the scenarios of "Each call has Defers of its own", and that a Return without a `Defer` to run changes no register
- [x] 3.4 Run them at the one end of a procedure, in front of the freeing of its memory; verify every way out, a local string as an argument, "A string result", and a procedure without parameters and locals, which needs a frame
- [x] 3.5 Run the statement at once and raise "Out of Memory!" when an entry gets no memory; verify a failing allocation without a handler, nine and more entries, and that nothing stays allocated after the end (with a handler: 4.2)
- [x] 3.6 Leave the chain alone on the system stack; verify the scenario of a subroutine called from an interrupt routine, with the interrupt running while the main program adds and removes entries, on Kickstart 1.3 and 3.1

Changed results: `libs/seterrlib/seterrlib.obj` and every program with a `SetErr` (740 bytes more, the library) or a `Defer`.

## 4. Errors and the end of the program

- [x] 4.1 Add tests in both modes for the scenarios on errors and the end of the program; verify that they fail before 4.2 to 4.5
- [x] 4.2 Unwind down to the handler before the stack pointer goes back, with the memory of the calls freed behind it, and drop the other `Defer`s of the block of one that fails; verify the scenarios of "An error runs the Defers it leaves", "An error in a deferred statement" and "No memory for a Defer"
- [x] 4.3 Run the open `Defer`s at `End` and at the end of the source, in front of "End of Program"; verify `End` in a block, a subroutine, a procedure and a deferred `Statement`
- [x] 4.4 Run them at an error without a handler as designed for each of the three cases, and keep the memory for them at "Out of Memory!"; verify the scenarios without the debugger, and in `tests/debugger/` those of "The debugger goes through Defers in order"
- [x] 4.5 Run them after Ctrl-C by the way found in 1.6; verify the scenario and the return code 20
- [x] 4.6 Verify the scenario on the original libraries, and that an error there drops the `Defer`s without a crash

Changed results: `libs/seterrlib/seterrlib.obj` and every program with a `SetErr` (976 bytes more than before the change) or a `Defer`
([prev-intended.txt](prev-intended.txt)).

## 5. Texts

- [x] 5.1 Describe `Defer` in `docs/blitz2/extensions.md`, `deviations.md` and `call-frames.md`, with the limits: variables that change, a loop of `Goto`s, `On..Goto`, a `For` left without `Pop For` and what it does to the blocks around it, a `Goto` out of a `Select` in front of its first `Case` without `Pop Select`, a `Pop Gosub` with a `Goto` out of the block of the Gosub, an assembler `RTS`, SetInt, an error in a SetInt routine, an error in a run from the editor without `blitz2:defaultdbug`, a handler that takes an error of a `Defer` at `End` or after Ctrl-C, Blitz and Amiga mode, the CD's libraries, an error in a `Defer`, a one-line `If` (the statement runs at once), a macro of several statements (only the first is deferred), a CPU exception, an error in supervisor mode, `Use`, and the difference between a run with and without the debugger; verify that each limit of the design is named
- [x] 5.2 Write the site's pages: the entry of the token, `Defer` in the language chapter with examples for a file, a bitmap and a `Statement`, and the common chain in the two articles on handlers; verify with `ctest --preset site`

## 6. Whole change

- [x] 6.1 Measure the final code as in 1.3 and record it in design.md; verify that programs without `Defer` and `SetErr` are byte-identical to the prev build except for what 1.6 names, and that `memory_a500` is within its budget or the user has accepted the new value
- [x] 6.2 Run `all`, `bug-orig` and `originals` with a clean rebuild; verify that there are no warnings and only the named results changed
- [x] 6.3 Correct `call-memory-cleanup` and `local-variable-cleanup` by what was built, the place of their entries above all; verify that their designs name the chain as it is
