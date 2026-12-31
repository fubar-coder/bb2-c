# Tasks

Tests follow the BASIC test model (`tests/README.md`); a test of `Defer` sets `extension = N`.
Each group names its changed results with `-DPREV_INTENDED`. "Both modes" means with and
without runtime error checking. The facts with file and line are in the analysis of 2026-12-31
(`tasks/scope-cleanup-analysis.md` in the decisions repository).

## 1. Evidence

- [ ] 1.1 Copy the analysis into this change as `analysis.md`; verify that it holds no quotes of the user and that the design links it
- [ ] 1.2 Check the rule "the handler is the newest entry of its block" on a host model: random programs of blocks, loops, Gosubs, procedures, handlers and `Defer`s with an error at every point, against a reference that follows the decisions 13, 14, 15, 17 and 18 literally; verify that both agree, and that the model finds a rule broken on purpose
- [ ] 1.3 Prototype the runtime with records as 68000 code and measure the rows 1 to 7, 9 and 10 of the plan in the analysis; record cycles and bytes in design.md, "Costs". Stop and report to the user if a `Defer` costs clearly more than a `SetErr`, with the place in the frame as the alternative
- [ ] 1.4 Run a cleanup with a library call at an error raised inside a library, inside a Function in a string expression and three procedures deep, on Kickstart 1.3 and 3.1; verify A4, A5, the string work area and that the handler starts as before
- [ ] 1.5 Prototype an error without a handler that is raised again at its place; verify that the requester shows the place, and that the debugger stops with nothing unwound and goes on by step, skip and run
- [ ] 1.6 Find how Ctrl-C can run the open `Defer`s without changing programs that have none; if it needs a hook in runerrlib, name the changed results and their bytes in design.md

## 2. The pass as the scope of SetErr

- [ ] 2.1 List the tests and site examples with a `SetErr` directly in a loop body, those written by a macro too, and which of them change their result; verify the list with a run after 2.3
- [ ] 2.2 Turn the case `next_pass` of `seterr-blocks` round and add the scenarios "In front of the SetErr" and "The condition of the loop" for While, Until and For in both modes; verify that they fail before the change
- [ ] 2.3 Move the removal to the end of the pass for `Next`, `Next i,j`, `Wend`, `Until` and `Forever`; verify the tests of 2.2, loops without a pass, and that a loop without a `SetErr` in its body stays byte-identical
- [ ] 2.4 Correct `docs/blitz2/deviations.md`, `extensions.md` and the pages and two articles of the site on handlers in loops; verify with `ctest --preset site`

## 3. The statement

- [ ] 3.1 Add the token `Defer` with a number that AmiBlitz3 does not use, its help text and the site's entry for it; verify that TED and the compiler read and write it in text and tokenised sources, and that a name such as `deferred` stays a name
- [ ] 3.2 Compile the deferred statement out of line with its debugger trap, and refuse everything the spec does not allow, `Defer(`, a `Defer` in SetInt and in an EXC line; verify the scenarios of "A Defer holds one call" and "Where a Defer is refused", a macro as the statement, and each refused statement in a test of its own
- [ ] 3.3 Count a `Defer` in the data of the first pass, in procedures too; verify with the dump of both passes over all test sources, and with a `Return`, `Pop` and `Goto` in front of the `Defer` in the source

## 4. The chain

- [ ] 4.1 Add tests in both modes for the scenarios on blocks, leaving a block, order and calls; verify that they fail without the runtime
- [ ] 4.2 Add cleanups to the records of `seterrlib`: add, link below the handler of the block, reached again, run at a removal with all registers kept; verify the tests of 4.1 on blocks and order, and that a program with a `SetErr` and no `Defer` behaves as after group 2
- [ ] 4.3 Run the `Defer`s at Return and Pop Gosub, in a recursion too; verify the scenarios of "Each call has Defers of its own" and "Registers at a Return"
- [ ] 4.4 Run them at the one end of a procedure, in front of the freeing of its memory; verify every way out, a local string as an argument, and "A string result"
- [ ] 4.5 Raise "Out of Memory!" when an entry gets no memory; verify a failing allocation and nine and more entries, and that nothing stays allocated after the end
- [ ] 4.6 Leave the chain alone on the system stack; verify the scenario of a subroutine called from an interrupt routine, with the interrupt running while the main program adds and removes entries, on Kickstart 1.3 and 3.1

## 5. Errors and the end of the program

- [ ] 5.1 Add tests in both modes for the scenarios on errors and the end of the program; verify that they fail before 5.2 to 5.5
- [ ] 5.2 Unwind down to the handler before the stack pointer goes back, with the memory of the calls freed behind it; verify the scenarios of "An error runs the Defers it leaves" and "An error in a deferred statement"
- [ ] 5.3 Run the open `Defer`s at `End` and at the end of the source, in front of "End of Program"; verify `End` in a block, a subroutine, a procedure and a deferred `Statement`
- [ ] 5.4 Run them at an error without a handler as designed for each of the three cases, and keep the memory for them at "Out of Memory!"; verify the scenarios without the debugger, and with the script of the debugger module those of "The debugger goes through Defers in order"
- [ ] 5.5 Run them after Ctrl-C by the way found in 1.6; verify the scenario and the return code 20
- [ ] 5.6 Verify the scenario on the original libraries, and that an error there drops the `Defer`s without a crash

## 6. Texts

- [ ] 6.1 Describe `Defer` in `docs/blitz2/extensions.md`, `deviations.md` and `call-frames.md`, with the limits: variables that change, a loop of `Goto`s, `On..Goto`, a `For` left without `Pop For`, an assembler `RTS`, SetInt, Blitz and Amiga mode, the CD's libraries; verify that each limit of the design is named
- [ ] 6.2 Write the site's pages: `Defer` in the language chapter with examples for a file, a bitmap and a `Statement`, and the common chain in the two articles on handlers; verify with `ctest --preset site`

## 7. Whole change

- [ ] 7.1 Measure the final code as in 1.3 and record it in design.md; verify that programs without `Defer` and `SetErr` are byte-identical to the prev build except for what 1.6 names, and that `memory_a500` is within its budget or the user has accepted the new value
- [ ] 7.2 Run `all`, `bug-orig` and `originals` with a clean rebuild; verify that there are no warnings and only the named results changed
- [ ] 7.3 Correct `call-memory-cleanup` and `local-variable-cleanup` by what was built, the place of their entries above all; verify that their designs name the chain as it is
