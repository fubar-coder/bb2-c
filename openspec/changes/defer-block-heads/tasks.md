# Tasks

Tests follow the BASIC test model (`tests/README.md`). "Both modes" means with and without runtime error checking. Group 4 is one
commit: the runtime, the code of the compiler and the tests that read the structure change together.
What the code does today at the places that change stands in [code-facts.md](code-facts.md).

## 1. Evidence

- [x] 1.1 Check the rules for the places, for `Return` and for an error on a host model, against a literal reading of the spec and against the runtime of today ([model.md](model/model.md))
- [x] 1.2 Write a prototype of the runtime, run the programs of the model on it and measure it with the code the compiler will write ([prototype.md](prototype/prototype.md))

## 2. Tests first

- [x] 2.1 Add tests in both modes for what places could break, each with the order of all its statements: a `SetErr` in a `For` left open inside a `While`; two subroutines that an `On..Goto` connects; an `On..Goto` out of an `If` with a `Defer` inside a program block with a `Defer`; a `Goto` back that executes two `Defer`s in the other order; a `Defer` behind a `Pop Gosub` whose subroutine stands in front of its caller; a procedure with a `Gosub` and an `If` that holds its first label between two `Defer`s; a procedure whose only `Defer` stands in a subroutine of its own, left by `End`; a subroutine in the text of the `For` that calls it. For a program block left without its end in each of the ways of decision 2, with a second one beside it, check only that each `Defer` runs once and not at the jump. Verify that all pass with the runtime of today
- [x] 2.2 Add the same for the main program in front of its first label, as programs of their own, since the test model calls each case by `Gosub`; verify that they pass with the runtime of today

## 3. The compiler gives out the places

No result changes in this group.

- [x] 3.1 Collect in the first pass what the decisions 2 to 4 need (`errscope`): the program blocks with a `Defer` or `SetErr`, the subroutines, and for each label and jump the program blocks around it. A program without a `Defer` and with only empty `SetErr`s allocates nothing for it. Verify with `test_errscope.cpp`: a case for each row and each point of decision 2, for both kinds of code of decision 3 and for each point of decision 4
- [x] 3.2 Give out the places at the end of that pass, N for each procedure, for the main program and for the store, and add them to what the compiler of the test runs compares between the passes; verify that every executable is byte-identical to the prev build

## 4. Runtime and code

- [x] 4.1 Rewrite `libs/seterrlib/seterrlib.c` after [runtime.s](prototype/runtime.s), its structure described in the header; verify with 4.3 to 4.7
- [x] 4.2 Adapt the tests that read the structure of today: `defer-setint-steps` gets a `SetInt`, since only a program with one tests for the system stack, and walks the new structure at each instruction, with two controls broken on purpose; `defer-memory*` and `seterr-records` count Defer blocks, and the recursion that runs out of memory is one by `Gosub`; `defer-setint` expects the `Defer`s of a Statement in an interrupt to run; the case `own_rts` of `defer-procedures` goes. Verify that no other expected result changes
- [x] 4.3 Statement and Function: the Defer block in the frame, in and out of the chain, its own subroutines at its end, the comparison with its own stack pointer, and the chain around a `SetInt` routine, saved in front of `gosup` and restored behind the label that `intcleanat` holds; verify `defer-procedures`, `defer-setint*` and the first scenario of "No memory for a Defer"
- [x] 4.4 Main program and subroutines: `Defer`, `SetErr`, `ClrErr`, `End SetErr`, `ErrFail`, `Goto`, the `Pop`s and the ends of program blocks, directly or by the stack pointer. The bytes at A5 are taken with `usevars`, also in a program without a variable. A line of direct mode writes none of this code. Verify group 2, a program whose only statements are a `Defer` and `End`, and all `seterr-*`, `defer-*`, `frames-*` and `debugger_defer` tests in both modes
- [x] 4.5 `Return` and `Pop Gosub` with the test only where decision 4 asks for it, in a line of direct mode when the program has seterrlib; verify the scenarios of "A Return where nothing can wait" by the instruction at the `Return`
- [x] 4.6 The CD's errtraplib: the call behind each `SetErr` and each end of a handler, the chain behind an error; verify `seterr-*` and `defer-cdlibs*` with the CD's libraries, and an error out of a procedure with a `Defer`, followed by another such procedure and `End`
- [x] 4.7 Let debuglib call the runtime before it resets the stack behind a failed line of direct mode; verify with a debugger session that evaluates a Function with a `Defer` that fails, goes on into another procedure with a `Defer` and ends
- [x] 4.8 A `Goto` out of a `For` without `Pop For` in a program with a `Defer` or `SetErr`: the compiler writes the `Pop For` and warns; adapt the tests that expect the loop to stay open, each named in the report; verify the scenarios of "A Goto out of a For ends the loop" in both modes
- [x] 4.9 The memory for the labels while a program is compiled: a label keeps the number of its region and a position in 32 bits; what only the start of a subroutine needs goes into a table per region. It stays at two passes. Measure the bytes per label before and after; verify that every executable and the places are the same as before

## 5. Documentation

- [x] 5.1 `docs/blitz2/call-frames.md`, `extensions.md` and `deviations.md`, `docs/libs/bb2-readme.md`: the structure, its costs and the limits that design.md documents under "Risks"; verify that no text names a record of 32 bytes, eight entries or a token of seterrlib that is gone
- [x] 5.2 The site: the page on `Defer`, that on inline assembler, the article on the handlers with its tables and that on the lists of `Gosub` and the loops; verify with `ctest --preset site`

## 6. Whole change

- [x] 6.1 Measure the final code with the programs of `scope-cleanup` and record it in design.md, "Costs"; stop and ask the user at the limit named there
- [x] 6.2 Measure the size of seterrlib and `memory_a500`, and show new values to the user
- [ ] 6.3 Run `all`, `bug-orig` and `originals` with a clean rebuild; verify no warnings, and that only seterrlib, debuglib and programs with a `Defer` or a `SetErr` differ from the prev build, each named in `prev-intended.txt` of this change
- [x] 6.4 Mark `defer-in-setint`, `call-memory-cleanup` and `local-variable-cleanup` as not to be built before they are reworked for the Defer block; the rework itself follows when this change is archived
- [x] 6.5 Let readers who had no part in it check the finished work, and run random programs through the compiler and the library; correct what they find. 5146 programs ran as the model says
