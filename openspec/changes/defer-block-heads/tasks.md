# Tasks

`defer-error-continues` is built first. No expected result of a test changes.

## 1. Evidence

- [ ] 1.1 Prototype open, add, close and unwind as 68000 code with both places for the data of a handler; measure the rows of design.md, "Costs", with the method of `scope-cleanup` ([perf-built.bas.in](../archive/2027-01-01-scope-cleanup/prototype/perf-built.bas.in)); keep it in `prototype/` of this change, record the values and settle the open question. Stop and ask the user at the limit named there
- [ ] 1.2 Check with the prototype that a routine can put an entry with values back and that an error in its statement finds the second routine; verify with a statement that itself adds entries

## 2. The runtime

- [ ] 2.1 Rewrite the chain of `libs/seterrlib/seterrlib.c` with heads and entries, and its description in the header; verify all `seterr-*`, `defer-*`, `frames-*` and `debugger_defer` tests in both modes with unchanged expected results
- [ ] 2.2 Add a test for a block whose `Defer`s go over the end of a piece, with an error, with a `Defer` reached again and with a failing allocation there; verify that nothing stays allocated after the end
- [ ] 2.3 Adapt `defer-setint-steps` to the new form; verify no invalid chain at any instruction, and that its two controls broken on purpose are found
- [ ] 2.4 Verify `seterr-*` and `defer-cdlibs*` with the CD's libraries
- [ ] 2.5 Describe the structure in `docs/blitz2/call-frames.md` and in the site's article on the handlers, its tables of records among them; verify with `ctest --preset site`

## 3. Whole change

- [ ] 3.1 Measure the final code and record it in design.md; verify the size of seterrlib and `memory_a500` against today, or ask the user to accept new values
- [ ] 3.2 Verify with `ctest --preset all` that only `seterrlib.obj` and programs with a `SetErr` or a `Defer` differ from the prev build; the run may be shared with `defer-error-continues`
- [ ] 3.3 Correct `defer-in-setint`, `call-memory-cleanup` and `local-variable-cleanup` by what was built; verify that they name the fields of the head as they are
