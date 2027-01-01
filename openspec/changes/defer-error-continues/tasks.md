# Tasks

Tests follow the BASIC test model and keep `extension = 1477`. "Both modes" means with and
without runtime error checking.

## 1. The runtime

- [x] 1.1 Change the expected results of `defer-handled` (`other_defers`, `two_blocks`), `defer-end-handler` (`drops_first`, `drops_to_the_handler`) and `defer-reported` to the new rule, rename the cases whose names say "drops", and add cases for "The last error is the one that arrives" in both modes; verify that the changed and new cases fail before 1.2
- [x] 1.2 Take the first walk out of `leave` and correct the description in the header of `libs/seterrlib/seterrlib.c`; verify all `defer-*`, `seterr-*` and `debugger_defer` tests, an `End` in a deferred statement while others wait among them
- [x] 1.3 Keep only D0 in `final` and use the common code with `start`; change `defer-place` so that it checks the place, the stack pointer and D0; verify it and `defer-reported` on the a1200 and the a600, with an error inside a procedure and inside a library
- [x] 1.4 Describe the new rule in `docs/blitz2/call-frames.md` ("At an error") and `docs/blitz2/extensions.md`; verify that `grep -rn drop` in both finds no text on the old rule
- [x] 1.5 Correct the page on `Defer` ("When the deferred statement itself fails", with its example and output) and the article on `SetErr` handlers ("An error in a deferred statement"); verify with `ctest --preset site`

## 2. Whole change

- [x] 2.1 Measure an error past no, one and five `Defer`s and the size of seterrlib with the method of `scope-cleanup` ([perf-built.bas.in](../archive/2027-01-01-scope-cleanup/prototype/perf-built.bas.in)), and record them in design.md, "Costs"; verify that no value is higher than today
- [x] 2.2 Name the changed results with `-DPREV_INTENDED`; verify with `ctest --preset all` that only `seterrlib.obj` and programs with a `SetErr` or a `Defer` differ, or that this run is shared with `call-memory-cleanup`
