# Tasks

The tests are `runerrs-*` in `tests/blitz2` (`extension = 1438` with the
original's values as deviations, where it differs).

## 1. The name of the flag

- [x] 1.1 Rename `callframes` to `chklayout` (code and `docs/blitz2`), a commit of its own. Verify: build without warnings, `prev_results` and the prev compile tests without intended changes.

## 2. Data, For and Select

- [x] 2.1 Data and Read: the type word by the layout, the unchecked Read skips it. Verify: the cases `read_unchecked`, `data_unchecked`, `restore_mixed` and `mismatch` of `runerrs-layout` pass with both library sets.
- [x] 2.2 For, Next and Pop For. Verify: `for_checked`, `for_unchecked` and `pop_for_unchecked` pass, extended by byte, quick and float counters and a nested loop.
- [x] 2.3 Select with words, longs, strings and 48.16 values. Verify: `select_checked`, `select_unchecked` and `pop_select_unchecked` pass, the unchecked Select also with a string and a 48.16 value.
- [x] 2.4 `docs/blitz2/extensions.md` ("RunErrsOff and RunErrsOn switch only the checks") and the row in `deviations.md`. Verify: review; current state only.

## 3. Modes, procedures and SetInt

- [x] 3.1 The mode flag and `$D500` by the layout. Verify: `blitz_unchecked` passes; an AMIGA case with a command that has an Amiga mode check fails before and passes after.
- [x] 3.2 Procedures: the note at the start. Verify: both `procedure_ends` cases pass, also with a second procedure before and after; find out whether the compile or the program failed before, and write it into design.md.
- [x] 3.3 SetInt always prepared. Verify: `setint_ends_unchecked`, a routine that starts unchecked and ends checked, and an unchecked routine that calls a checked Statement pass with both library sets.
- [x] 3.4 The remaining uses of `debugga` gone through once more (`grep -n debugga programs/blitz2/src`), each a check or a statement trap. Verify: the list with the verdicts is in design.md.
- [x] 3.5 The docs of 2.4 extended by modes, procedures and SetInt. Verify: review.

## 4. No change elsewhere

- [x] 4.1 A test that a source with the directives, compiled without runtime error checking, gives the same executable as without them. Verify: passes; fails with a deliberately different source.
- [x] 4.2 Directives in the middle of a line (design.md, "Risks"). Verify: the program's output equals that of the source without them.
- [x] 4.3 The site: "Extensions". Verify: `ctest --preset site`.

## 5. Acceptance

- [x] 5.1 Clean rebuild without warnings; `ctest` presets `all`, `bug-orig`, `originals`, `site`; `prev_results` without intended changes, or each one named. Verify: no failure beyond the known ones. Done 2026-12-20 on cf28bae4d: no warnings; `all` 3484/3484, `originals` 2046/2046, `bug-orig` the 19 known and #1446; `site` 25/25.
- [x] 5.2 `openspec validate runerrs-layout --strict`. Verify: passes.

## Workflow follow-up

- A comment on #1438 (the statement traps move to #1430) and on #1430, the texts shown to the user first.
- Archive the change.
