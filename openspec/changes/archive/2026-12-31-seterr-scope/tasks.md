# Tasks

Tests follow the BASIC test model (`tests/README.md`). Each group names its
changed results with `-DPREV_INTENDED`. "Both modes" means with and without
runtime error checking.

## 1. Evidence

- [x] 1.1 Prototype the records, `drop` and the changed Return and Pop Gosub of design D2 and D3 as 68000 code and run them on the emulated 68000 and 68040, in both modes and behind `RunErrsOff`; verify nested Gosubs, a reused address, the same Gosub again, `On..Gosub`, recursion to depth 20, one and two `Pop Gosub`, and that all registers are kept. Stop and report to the user if a handler starts on a wrong stack or a Return goes astray
- [x] 1.2 Prototype the hook of design D5, the entry for the CD's errtraplib and the call of memlib's release; verify with a test program that runs with both library sets and one that does not link memlib, and record in design.md how the compiler tells the library sets apart and how the call is linked
- [x] 1.3 Check the test for a SetInt routine (design D7) on Kickstart 1.3 and 3.1, from Shell and Workbench and in Blitz mode; verify with a SetInt routine that calls a subroutine with a SetErr while the program runs SetErr in a loop, and record the stack ranges in design.md
- [x] 1.4 Run the three probes of #1466 with the CD's compiler and libraries in both modes, and record the results in `probes.md` of this change; verify that each symptom is marked as inherited or as the port's own
- [x] 1.5 Find the start value of the string base slot and how recovery restores slot and A3; verify with the string probe of #1466, whose four variants print 0
- [x] 1.6 Draft one issue text per inherited bug for the coordinator and assign the tasks below to the issues and to the extension; verify against `docs/development.md`, "Fixing an original bug"
- [x] 1.7 List every `SetErr`, `ClrErr` and `ErrFail` of `tests/` and the site's examples whose result changes, with those that run on behind `End SetErr`; verify that the list names the reason for each

## 2. The repeated pass

- [x] 2.1 Collect the data of design D4 in the first pass and repeat it; verify with a dump of the numbers of both passes over all test sources, and for a SetErr behind a label, in front of all labels, in a loop (`For` too) with a label behind it, in an include and in a macro, an empty SetErr, and a `Pop For` in front of the SetErr; also with the generated source of the expression matrix that has 1103 `SetErr`
- [x] 2.2 Compare the counts of both passes at the end; verify with a build that counts wrongly on purpose, that warnings come once, and that compile-and-run, "smallest" and enlarged object buffers work
- [x] 2.3 Verify that programs without a `SetErr` are byte-identical to the prev build, also those with `ClrErr`, `ErrFail` or `Pop Gosub`, when both are compiled with the same libraries (tasks 4.3 and 5.2 change errtraplib and memlib themselves), and that a program with only empty `SetErr` contains no code of the runtime; the last one and a handler only in front of all labels need sources outside the test model, whose cases are subroutines

## 3. Records and blocks

- [x] 3.1 Add tests in both modes for the scenarios of `compiler/error-handlers` on blocks, `Pop`, `Goto`, re-entry, siblings at the same depth and an error inside a handler; verify that those of new behaviour fail before the change
- [x] 3.2 Add the embedded runtime with its records and its init, and the depth and K of design D1; verify a second run from the editor, the tests on installation and repeated passes, and that the body of a handler adds no depth
- [x] 3.3 Emit the removal at the ends of all blocks, at the first `Case`, `Default` or `End Select` of a `Select` (string and number) and at every `Pop` that needs it; verify loops with none, one and several passes, `Next i,j`, one-line `If`, every branch, and `Pop Gosub : Pop If : Goto` into a block of the caller
- [x] 3.4 Emit the removal at a `Goto` that leaves a block; verify jumps forwards and backwards, out of a handler, inside the same block, out of nested blocks, with and without `Pop For`, and behind `Pop Gosub`
- [x] 3.5 Add further blocks of records; verify nine and more handlers by recursion, a failing allocation, and that nothing stays allocated after the end
- [x] 3.6 Make `ClrErr`, `ErrFail` and `End SetErr` follow design D2 and D5; verify their scenarios, a handler that traps a second error in a subroutine before its `End SetErr`, a recursion that passes an error on, the scenarios of the empty `SetErr`, and in the emulator that an error passed on without an outer handler reaches the debugger
- [x] 3.7 Adapt the four files that go on behind `End SetErr` ([affected-tests.md](affected-tests.md)): the tests `frames-setint-seterr`, `memlib-err1-null-list` and `memlib-err1-null-list-deep` with their header comments, and `examples/errhandler.bas`, whose comments teach the old way; verify that the tests check the same as before and that the example prints what it printed
- [x] 3.8 Compile lines of the debugger as design D7 says; verify Goto, ClrErr, a block and Return as EXC lines in a program with handlers
- [x] 3.9 Refuse `SetErr` in a SetInt routine and in an EXC line, and a block that ends inside a handler it began in front of or is still open at the `End SetErr` of the handler it began in; add the two warnings of design D8; an error of today keeps its place in front of the new ones (`Case inside another block`, `select-case-block.test/seterr.bas`); verify the scenarios of both specs, and that the FAST21 pattern gives `seterrreturn` (a source of our own: `FAST21.BB2` does not compile, with 2.10 neither)

## 4. Subroutines and errors

- [x] 4.1 Add tests in both modes for handlers of ended and running subroutines: the cases of 1.1, a `SetErr` inside a `For` of the subroutine, a loop at the start of the program entered by a Gosub, errors in nested procedures, exits by `Goto` and `Pop Gosub`, each followed by an error in a library function that reserves stack; verify that they fail before the change where the behaviour is new
- [x] 4.2 Emit the tests of design D3 in the programs of design D4; verify the tests of 4.1, `frames-setint-seterr` and `for-list`, and with `runerrs-calls`, which has no `SetErr`, that nothing changed there
- [x] 4.3 Build the hook into errtraplib and the entry for the CD's errtraplib (design D5); verify that an error without a live handler reaches the debugger at its place, the scenario on the original libraries, and that a program compiled by the original compiler works with the port's errtraplib as before (`systest_runtime`, the cells `compiler=orig210, libs=clib`)
- [x] 4.4 Make every operation of the runtime leave the records alone in a SetInt routine (design D7); verify the scenario of a subroutine called from an interrupt routine, on Kickstart 1.3 and 3.1, and the case `setint_gosub` of `frames-setint-seterr`
- [x] 4.5 Restore the string work area and keep D0 (design D7); verify the string probe and a handler that reads the message

## 5. Memory

- [x] 5.1 Extend `memlib-free-seterr` and `memlib-err1-null-list-deep` to check live allocations inside the handler, and correct their headers, which say who frees the lists; add failures of `localloc`, `globalloc`, `globfree` and a `newmem` bucket at depth; verify that they fail before the change
- [x] 5.2 Add memlib's entry that frees down to a given list and call it before the handler (design D6); verify the first requirement of the `libs/local-memory` delta in both modes
- [x] 5.3 Keep global memory in `err1` while a live handler exists, and keep `firstdata` through the errors of `globalloc` and `globfree`; verify the second requirement, the KEEPS cases of memlib, and `ctest --preset originals` for memlib
- [x] 5.4 Update `docs/libs/deviations.md` and record memlib's new size for `memlib-object-allocator`; verify the perf budgets of the procedure calls

## 6. Whole change

- [x] 6.1 Document the scopes, `End SetErr`, the limits of the design and the alternative to a helper in `docs/blitz2/deviations.md`, `extensions.md`, `call-frames.md` and the site's pages on SetErr, inline assembler and `gosub-and-loop-lists.md`, and in the further places [affected-tests.md](affected-tests.md) names; verify with `ctest --preset site`
- [x] 6.2 Measure code size, stack bytes and 68000 cycles of `SetErr`, the block end, Return, Pop Gosub and the recovery, and record them in design.md; verify that `Return` and `Next` of a program without the tests have the cycles of the prev build
- [x] 6.3 Run `all`, `bug-orig` and `originals` with a clean rebuild; verify that there are no warnings, only the named results changed (25 programs of the CD among them) and `memory_a500` is within `tests/memory/budgets.txt`, whose values are set to the measured total here (the user accepted the memory this change takes, 2026-12-30; group 2 took 1776 bytes)
- [x] 6.4 Check `memlib-object-allocator` and `string-memory-management` against the final recovery contract and list contradictions for the user ([contradictions.md](contradictions.md)); known: the places 16 and 20 of `membase` (design D6)

## 7. After the acceptance run

- [x] 7.1 Rework `seterrlib` and the calls of the compiler for speed without a change of the specs' behaviour: push, pop or replace by A7 and then the depth, an early exit when nothing is to be removed, linked records, fewer saved registers, the interrupt check inline, the arguments of `SetErr` in registers (`SetErr` may change d0, a0 and a1; everything else keeps the registers); the message stays in the record. Verify the rule against the one before with the reference model (`debate/sim`) and random programs, a test that an error reaches the outer handler when the inner one has changed d0 before `ErrFail` and before `End SetErr`, and the new costs in design.md
- [x] 7.2 Write an in-depth article for the site: every scope of a handler and how long the handler lives, with figures; verify with `ctest --preset site`
- [x] 7.3 Write an article on the SetErr handlers for the site's chapter on the internals of the compiler, after 7.1: the structure and its basic operations, what the compiler emits and why it compiles such a program twice, the records and the way of an error through errtraplib and memlib, the costs, and the alternatives that were rejected, with figures; verify with `ctest --preset site`
