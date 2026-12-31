# Tasks

Tests follow the BASIC test model (`tests/README.md`) and set `extension = N` with the issue of 1.1.
The changed results are named with `-DPREV_INTENDED`. "Both modes" means with and without runtime
error checking.

## 1. The pass as the scope of a handler

- [x] 1.1 Draft one issue for both changed rules for the coordinator; verify that its number stands in this file: #1475
- [x] 1.2 List the tests and site examples with a `SetErr` directly in a loop body, those written by a macro too, and which of them change their result; verify the list with a run after 1.4
- [x] 1.3 Turn the case `next_pass` of `seterr-blocks` round and add the scenarios "In front of the SetErr" and "The condition of the loop" for While, Until and For in both modes; verify that they fail before 1.4
- [x] 1.4 Move the removal to the end of the pass for `Next`, `Next i,j`, `Wend`, `Until` and `Forever`, only in loops with a `SetErr` directly in the body; verify the tests of 1.3, a loop without a pass, a handler that leaves the pass by `Goto`, and that a loop with a `SetErr` only in an inner block keeps its code
- [x] 1.5 Correct `docs/blitz2/deviations.md`, `extensions.md`, `call-frames.md` and the site's pages and two articles on handlers in loops; verify with `ctest --preset site`

## 2. ErrFail

- [ ] 2.1 Refuse `ErrFail` outside a handler with `ErrFail outside SetErr`, in programs without a `SetErr`, in procedures and in EXC lines too, and take its routine out of `seterrlib`; turn the uses in `seterr-passon`, `seterr-passon-calls`, `seterr-passon-none`, `seterr-passon-reported` and `seterr-setint-calls` into tests of the error or into an `ErrFail` in the handler; verify the scenarios, and that the CD's programs with `ErrFail` compile
- [x] 2.2 Correct the documentation and the site on `ErrFail`, the page of errtraplib too; verify with `ctest --preset site`

## 3. Whole change

- [ ] 3.1 Measure a pass and the exit of a loop with a `SetErr` and record them in design.md; verify that programs without a `SetErr` are byte-identical to the prev build
- [ ] 3.2 Run `all`, `bug-orig` and `originals` with a clean rebuild, or together with `scope-cleanup` when nothing is pushed in between; verify that there are no warnings and only the named results changed
