# Tasks

`defer-block-heads` is built first; if it is dropped, the piece of a `SetInt` block holds eight records of today instead. "Both modes" means with and
without runtime error checking.

## 1. Evidence

- [ ] 1.1 Prototype start and end of a routine and interrupt at every instruction, as `defer-setint-steps` does, on Kickstart 1.3 and 3.1, with nested interrupts; measure a run of the routine and record it in design.md, "Costs"; verify that two controls broken on purpose are found

## 2. SetInt

- [ ] 2.1 Add tests in both modes for the scenarios of the spec, and change `defer-setint`, `defer-setint-steps` and `defer-errors` to the new rule; verify that they fail before 2.2
- [ ] 2.2 Give each `SetInt` block its piece and its start and end, in programs with a `Defer`; verify a procedure called from both, nested interrupts, and that a program with only a `SetInt` is unchanged
- [ ] 2.3 Allow `Defer` in the block and let the general routines work there on a chain of its own only; verify the scenarios and `seterr-setint-calls`
- [ ] 2.4 Put the saved values back when the error handling ends the routine; verify `defer-setint-error` and `frames-setint-error`, and a run under the debugger in `tests/debugger/`
- [ ] 2.5 Describe `Defer` in `SetInt` with its limits in `docs/blitz2/extensions.md` and `call-frames.md` and on the site (the page on `Defer`, interrupts, the article on the handlers): allocation, no DOS commands, an error in the routine, interrupts that are not from `SetInt`; verify with `ctest --preset site`

## 3. Whole change

- [ ] 3.1 Record the final cycles and bytes in design.md; verify with `ctest --preset all` that only the named results differ from the prev build; the run may be shared with `call-memory-cleanup`
