# Tasks

Every commit that changes results names them (`PREV_INTENDED`; a long list in
this directory). Groups 3 to 6 are independent of each other behind group 2
and get a commit each.

## 1. Before the change

- [x] 1.1 Tests on main (`tests/blitz2/expr-strings.test.bas` or a file beside it): the scenarios of the spec deltas as far as they state results; these hold today. Verify: they pass on the unchanged compiler, with runtime error checking on and off.
- [x] 1.2 Bench loops in `tests/perf/bench/bstr.bas` for the forms without one: `r$="literal"`, `r$=a$(i)`, `r$="literal"+a$`, `*p\name=a$+b$`, `If a$="literal"`, `If a$(i)<a$(j)`, `Len` and `Asc` of `*p\s$`, `v(i)\s$` and `ll()\s$`; a string Case is in `bselect`. Verify: budgets from main; today's cycles are in design.md.
- [x] 1.3 Find out which registers and what of the stack the compiler holds live at each place of a new call (a comma list of assignments, a comparison deep in an expression, Select's string), and whether an address of an operand can be kept while the other operand is evaluated. Verify: the register contract of each routine is in design.md.

## 2. The routines

- [x] 2.1 Host models of assign, concat2 (both entries) and compare against the general path: lengths 0, 1 and around the allocated length, no memory yet, parts in the target's memory for the entry that always allocates, characters from `$80`. Verify: the host tests pass before the 68000 code is written.
- [x] 2.2 The entries in compilerlib from `$D61C` on, each a unit of its own or sharing code only with its own kind; `KEEPS` cases and value tests in the library tests. Verify: a clean build without warnings; `blitzlib units --report` shows each entry's closure; no executable changes.

## 3. Assignment

- [x] 3.1 The test "read without a call" on the expression tree, shared by groups 3 to 6, with host tests for each kind of node, for a call in an index and for a pointer anywhere in a path. Verify: they pass.
- [ ] 3.2 Assignment with one copy. Verify: its scenarios pass; `bstr.asg_s` and the new loops are faster, their budgets tightened.
- [ ] 3.3 Concatenation of two strings, new memory where a pointer is in a path, the present code where the target is named as an operand and, inside a procedure, where the target goes through a pointer (#1455). Verify: its scenarios pass, also with the CD's `acidlibs`; the bench before and after.

## 4. Comparisons

- [ ] 4.1 Both operands in their own memory, then one operand in the work area; the order of decision 2a. Verify: the scenarios pass; the conditions still end in `Bcc.w`; `bstr.strcmp` and the new loops are faster.
- [ ] 4.2 The length test in front of `=` and `<>` with a literal: inline, in the routine or not at all. Verify: cycles and bytes of the three are in design.md, the choice named.

## 5. Case

- [ ] 5.1 A string Case through compare. Verify: its scenario and the tests of `compiler/select-case` pass; `bselect.string*` are faster.

## 6. Len and Asc

- [x] 6.1 The intrinsics for fields and elements. Verify: the scenarios pass, with the runtime errors as before; `bstr.lenel`, `lenfld`, `ascfld` and the new loops are faster.

## 7. Documentation

- [ ] 7.1 `docs/blitz2/expression-tree.md` (step 3e), `docs/blitz2/deviations.md` (the overflow of the work area that these forms no longer have), `docs/libs/bb2-readme.md` (the entries of compilerlib). Verify: current state only.

## 8. Acceptance

- [ ] 8.1 Clean rebuild without warnings; `ctest` presets `all`, `bug-orig`, `originals`, `perf`, `site`. Verify: no failure beyond the known ones; every output unchanged; a change of `memory_a500` is shown to the user.
- [ ] 8.2 A report: cycles before and after for each form, the sizes of the corpus and CD executables (smaller, larger, the largest growth). Verify: in this directory, shown to the user.
- [ ] 8.3 `openspec validate string-direct-paths --strict`. Verify: passes.

## Workflow follow-up

- Archive the change.
