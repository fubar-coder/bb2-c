# Tasks

`defer-error-continues`, `defer-block-heads` and `defer-in-setint` are built first; group 2 depends on none of them. Tests follow the BASIC test model (`tests/README.md`). "Both modes" means with and
without runtime error checking. Each group names its changed results with `-DPREV_INTENDED` and runs with the
port's and, where it says so, the CD's libraries.

## 1. Evidence

- [ ] 1.1 Prototype the short way and the memory in the head of a call as 68000 code and measure start and end with no, one and five blocks, `bproc.pstr`, `brec.rec20` and the size; keep it in `prototype/` of this change and record the values in design.md, "Costs". Stop and ask the user if start and end together cost more than 150 cycles above today
- [ ] 1.2 Add procedures with local memory to the prototype of `defer-in-setint`, with `firstdata` switched, and interrupt at every instruction outside the ROM on Kickstart 1.3 and 3.1; verify no lost memory and no wrong list, and that a control broken on purpose is found
- [ ] 1.3 Find out with the same test whether an interrupt that is not from `SetInt` can call a procedure with local memory by the order of the writes alone, and record the answer in design.md, decision 7; if it cannot, report it to the user before group 3
- [ ] 1.4 Find out whether a program with only local memory can do without errtraplib, and record the way and the bytes in design.md, decision 9
- [ ] 1.5 List the libraries of the CD and of `archive/` that call `$C000` or `$C001`, the two unassigned places in the CD's `acidlibs` among them, and say for each whether it keeps a block beyond the call; verify that each has a line in `libraries.md` of this change
- [ ] 1.6 Run a `Dim` directly in a `SetInt` block that interrupts a procedure with local memory; record in design.md whether the array is freed with that procedure, and draft an issue for the coordinator if it is

## 2. Which procedures need local memory

Built with `newmem` and `freelast`, one fix commit for each issue by `docs/development.md`, "Fixing an original bug".

- [ ] 2.1 Draft an addition to #1461 for the coordinator: a procedure that only assigns a global string, or calls `MaxLen` for one, gets an empty list every time
- [ ] 2.2 Mark a procedure that allocates local memory where the compiler emits the local form, `Dim` among them, instead of by the mark of memlib (fixes #1467); verify `compiler-local-array-leak` with `fixed-orig = 1467`, the scenarios of "A call frees its local memory", and the same test with the CD's libraries
- [ ] 2.3 Mark one that uses a library with local memory, by its tokens, those of the libraries it calls and its `!libs`, and `TokeJsr`; verify "Local memory of a library command belongs to the calling procedure" with a test library for each of the ways, and that `InitBank` and `Str$` mark nothing
- [ ] 2.4 Give no list to any other procedure (fixes #1461); verify the scenarios of "A procedure without local memory pays nothing" with a counter in the test, both orders of the definitions and both passes
- [ ] 2.5 Write the kind-F entries in `docs/blitz2/deviations.md` and the entries on the site for a fix that a program can notice; verify with `fix-scope` and `ctest --preset site`

## 3. The memory in the head of a call

- [ ] 3.1 Add tests in both modes for the scenarios on the order behind the `Defer`s, a failing `Defer`, a missing entry and the second recursion; verify that those on the order fail before 3.3
- [ ] 3.2 Add the two entries of memlib and the header flag, and keep `err1`, `$C006` and the end of the program right when `firstdata` leads into the stack of the chain; move the offsets in the plan of `memlib-object-allocator`; verify the library tests of memlib and the `KEEPS` cases
- [ ] 3.3 Add the routine that frees a list, the field in the head and the short way to seterrlib, and put `firstdata` back when the head of a call that was left is dropped; verify 3.1, and with a test that the short and the general way leave the same chain and the same free memory
- [ ] 3.4 Write the new calls at the start and end of a procedure, and `newmem` and `freelast` without the flag; verify the result of a numeric and a string Function, six parameters in registers, a procedure without a frame, and programs with the CD's memlib
- [ ] 3.5 Take `release` out of the path of an error; verify `seterr-*` and `defer-*`, "Out of Memory!" with and without a handler, and that the program can run twice without being loaded again
- [ ] 3.6 Describe the local memory of a call in `docs/blitz2/call-frames.md`, `docs/libs/cmdlibs-port.md` and `docs/libs/deviations.md` and in the site's article on the records; say in "The rule for A4" of `call-frames.md` and on the site's page on inline assembler that a procedure with local memory leaves with `AsmExit` and not with its own `RTS`, and what is lost otherwise; verify with `ctest --preset site`

## 4. SetInt

- [ ] 4.1 Add tests in both modes for "Local memory in a SetInt routine"; verify that they fail with group 3 alone, and keep `regression/memlib-headers-interrupt`
- [ ] 4.2 Switch `firstdata` with the chain of the routine, and give the switch to programs with a `SetInt` and local memory; verify 4.1, a local string in nested interrupts, the `Dim` of 1.6, and that a program with a `SetInt` and neither local memory nor a `Defer` is unchanged
- [ ] 4.3 Free the memory of the calls in the routine when the error handling ends it; verify that the error is reported and nothing stays allocated, with rundebuglib and in `tests/debugger/`
- [ ] 4.4 Add local memory to what `docs/blitz2/call-frames.md` and the site say on `SetInt`; verify with `ctest --preset site`

## 5. Whole change

- [ ] 5.1 Measure the final code as in 1.1 and record it in design.md; verify the budgets of `tests/perf` and that `memory_a500` is within its values, or ask the user to accept new ones
- [ ] 5.2 Verify that programs without local memory, `SetErr` and `Defer` are byte-identical to the prev build, and that every other difference is in `prev-intended.txt` of this change
- [ ] 5.3 Run `all`, `bug-orig` and `originals` with a clean rebuild; verify no warnings and only the named differences
- [ ] 5.4 Correct `local-variable-cleanup`, `memlib-object-allocator` and `string-memory-management` by what was built; verify that their designs name the fields of the head and the offsets as they are
