# Tasks

Every commit that changes results names them (`PREV_INTENDED`; a long list in
this directory).

## 1. Before the change

- [x] 1.1 Tests of today's Select on main: the scenarios of `compiler/select-case` that hold today, every pair of types of value and Case, calls of a library, a Function and an OS routine in a Case, nested Selects, Selects in procedures and SetInt routines. Verify: they pass on the unchanged compiler, with checks on and off.
- [x] 1.2 A perf bench of Select (each type, constant and dynamic Cases, first and last match, none; a string; with and without checks) and the bytes per Case. Verify: today's values are in design.md.
- [x] 1.3 Find out whether the evaluator keeps d0 (d0/d1) for every Case expression when it is evaluated as a right operand, and whether the statement trap, EVL and EXC keep it between two Cases. Verify: the finding is in design.md, with the exceptions of decision 2 named.

## 2. What the compiler refuses

- [x] 2.1 `Case behind Default` and the second Default (P3), with the entry in `docs/blitz2/deviations.md` and on the site: the error, why, and both ways to share the Default body as site examples. Verify: the scenarios of "Default is the last part" pass; the CD's sources compile as before; `ctest --preset site`.
- [x] 2.2 A Case in an inner block (P5), with its entry. Verify: its scenario passes; the CD's sources compile as before.

## 3. The value

- [x] 3.1 Numbers in the register, constant Cases as immediates; the push for code before the first Case. Verify: 1.1 and the scenarios for numbers pass; a debugger session with SKP over the first statement behind Select leaves the stack right.
- [x] 3.2 Strings freed where the search ends. Verify: the string scenarios pass, also with the CD's `acidlibs`; the bench before and after is in design.md.
- [x] 3.3 Pop Select, Goto and Return in a body; `sE` and the calls of `casechkw` and `casechkl` removed. Verify: "A body can be left by a jump" passes; `runerrs-layout` passes, its Select cases adapted.
- [x] 3.4 `docs/blitz2/deviations.md`, `extensions.md` and `expression-types.md`; the site's page on program flow (Pop Select, code before the first Case, empty and repeated Cases). Verify: `ctest --preset site`; current state only.

## 4. Acceptance

- [ ] 4.1 Clean rebuild without warnings; `ctest` presets `all`, `bug-orig`, `originals`, `perf`, `site`. Verify: no failure beyond the known ones; the outputs of the corpus are unchanged; a change of `memory_a500` is shown to the user.
- [ ] 4.2 The report for #1441: cycles, code size, stack use on the A500, before and after. Verify: in this directory.
- [ ] 4.3 `openspec validate compiler-select-case --strict`. Verify: passes.

## Workflow follow-up

- A comment on #1441 and on #1430 (nothing on the stack in a Select), the texts shown to the user first.
- Archive the change.
