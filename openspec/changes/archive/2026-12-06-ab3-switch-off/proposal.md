# Proposal: switch AB3 mode off

## Why

The user decided (decisions repository, `rounds/first-release/decisions.md`,
the decision "AB3 out of build and tests until it is taken up again",
2026-12-06): "Wir sollten blitz-ab3 erstmal von der Entwicklung ausnehmen.
Der AB3-Modus war voreilig." — meaning "Out of build and tests"; with the
clarification "Ich würde im Compiler-Code sogar die AB3-spezifischen
Hooks entfernen/auskommentieren (#if(n)def)". The place, the form of the
hooks and the handling of the open changes were decided in
`rounds/first-release/decisions.md`, entry "2026-12-06 AB3 switch-off:
place, hooks, open changes" (Q1 "Own change, after 4.6 (Recommended)",
Q2 "Switch only in ext.h (Recommended)", Q4 "Move when taken up
(Recommended)"), and, while AB3 is off, the earlier AB3 answers (formerly D-029, D-030) are
shown to the user when AB3 is taken up again and do not apply on their own
(Q3 "Active, AB3 part paused (Recommended)", recorded in that decision). The plan this change follows:
`tasks/ab3-switch-off-plan.md` of the decisions repository.

## What Changes

Group 1 — the switch (after task 4.6 of `compiler-static-library`,
before its task 4.7):

- A CMake option `BLITZ2_AB3`, default `OFF`. Only with it `ON` are
  `blitz2-ab3`, `tedstub-ab3`, `tests/ab3`, `corpus_cd_ab3`(`_prev`),
  the testlib macro set of blitz2-ab3, `basictest_macros_tokens_ab3`, the
  host test `blitz2_ab3date`, the bundle self-test's AB3 case and the
  install of `blitz2-ab3` configured. The AB3 sources, tests, docs and
  specs stay in the tree.
- The a4-area build check moves from `blitz2-ab3` to `blitz2-compiler`.
- The BB2-mode cases that only `tests/ab3` runs today (the type warnings,
  the `*_bb2` command-line cases, the model's `source-mode = "bb2"`
  tests) get a test on `blitz2-compiler` or `tedstub-c` before
  `tests/ab3` is switched off.
- The preset `oracle` stays; with the option off it runs no test.
- Docs, `TODO.md`, the site: AB3 mode marked suspended, not removed.
- `compiler-static-library`: task 5.1 drops
  `PREV_INTENDED=ab3_cli_prev:warn_unknown`, its "prev identical" filter
  drops `ab3_cli`, and its spec delta `compiler/command-line-compiler`
  states `-w`/`-werr` without referring to `blitz2-ab3`.
- The open AB3-only changes `ab3-libs-variant` and `ab3-mode-g5` get a
  "paused" line in their proposals.

Group 2 — the AB3-specific hooks compiled out (after task 4.7):

- With `BLITZ2_AB3` off, the AB3-specific extension points of
  `programs/blitz2/src/ext.h` are `static inline` functions whose bodies
  are those of `ext_bb2.c`, moved verbatim; the switch is only in
  `ext.h`. No chunk file changes. `checkcore.cmake` allows the switch in
  `ext.h` only.

Not in scope:

- Deleting `src/ab3*.c`, `tests/ab3/`, `docs/ab3/`, the `ab3-compat`
  specs or the AB3 site pages.
- Keeping `blitz2-ab3` building or passing with the option on (one build
  with it on is recorded at the switch-off, no more).
- Re-targeting the open changes that work through `blitz2-ab3`
  (`console-break-option`, `blitz-coverage`, the both-modes parts of
  `compiler-function-optimizer`, `single-expression-emitter`,
  `acidlibs-on-demand`): by Q4 when their work starts.
- CLAUDE.md, the agent definitions and the memory note: open question
  Q6 (design.md); not edited by this change until the user answers.
- The GitHub issues #1246, #1247: already labelled `backlog` and
  commented (entry "2026-12-06 Group 4's report: …", rule (4)).

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `testing/ab3-tests`: the AB3 tests and the AB3 programs are built and
  registered only with the option `BLITZ2_AB3`; the default build and
  every preset run without them.
- `compiler/warnings`: the console scenarios are compiled with
  `blitz2-compiler` instead of `blitz2-ab3`.
- `compiler/debug-constant`: the release-build example names
  `blitz2-compiler -r`.

## Impact

- Results (CLAUDE.md rule 3): none change in either group. No
  `PREV_INTENDED`.
- Programs: group 1 builds no `blitz2-ab3` and no `tedstub-ab3`; the
  others unchanged. Group 2 may change `ted`, `blitz2-compiler` and
  `tedstub-c` (the inlined no-ops); the launcher `blitz2` unchanged.
- Tests: about 640 ctest names with `ab3` leave the default build;
  the host tests of the AB3 file formats (tokenizer, `bbsrc ab3`,
  `xtra_ab3`, `ab3args`) stay.
- Files: `CMakeLists.txt`, `programs/blitz2/CMakeLists.txt`,
  `programs/blitz2/checkcore.cmake`, `programs/blitz2/src/ext.h`,
  `ext_bb2.c` (+ a new `ext_bb2.h`), `programs/blitz2/tests/host/`,
  `tests/corpus/CMakeLists.txt`, `tests/corpus/amiga/CMakeLists.txt`,
  `tests/corpus/runner/bundle-selftest.cmake`,
  `libs/userlibs/testlib/CMakeLists.txt`, `cmake/basic-test-model.cmake`,
  `cmake/check-a4-area.cmake`, `cmake/test-subset.cmake`,
  `CMakePresets.json`, `tests/blitz2/`, README, `tests/README.md`,
  `docs/development.md`, `docs/structure.md`, `docs/architecture.md`,
  `docs/ab3/README.md`, `TODO.md`, `site/`, the open changes named above.
- Overlaps with other open changes: design.md, "Overlaps".
