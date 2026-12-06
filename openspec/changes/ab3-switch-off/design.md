# Design: switch AB3 mode off

## Context

See proposal.md, "Why". The inventory (build targets, the 69 extension
points and their call sites, the tests, docs, specs, site, issues) is in
the plan `tasks/ab3-switch-off-plan.md` of the decisions repository,
section 1; this design names only what shapes the approach.

The user's answers this change rests on (quoted by name, not reworded):

- `rounds/first-release/decisions.md`, "2026-12-06 AB3 out of build and
  tests until it is taken up again", with its clarification of
  2026-12-06 and its Q3 on the earlier AB3 answers (formerly D-029,
  D-030).
- `rounds/first-release/decisions.md`, "2026-12-06 AB3 switch-off:
  place, hooks, open changes" (Q1, Q2, Q4).
- same file, "2026-12-06 Group 4's report: #1007 rc, readings of (D), the
  menu leak, AB3 issues", rule (4) (#1246, #1247: done by the
  coordinator, nothing in this change).
- same file, "2026-12-06 #1276: text includes, the shared module, a task
  of compiler-static-library" (the shared include module, "and
  blitz2-ab3 when it is built again").
- same file, "2026-12-06 compiler-static-library: Q1, Q3, Q5, Q7" (Q7
  (a): no `ted-ab3`).

The planning choices P1-P10 and M1-M3 are recorded in
`rounds/first-release/coordinator-decisions.md`, "2026-12-06
ab3-switch-off: the planning agent's choices (P1-P10, M1-M3)"; their
ratings are in the plan, section 3. The decisions below cite them.

State of main at planning (94a40c03f): `compiler-static-library` group 4
including task 4.6 is merged; task 4.7 (#1276) is decided but not yet in
its `tasks.md`.

## Goals / Non-Goals

**Goals:**

- The default configure builds and tests no AB3 mode; every remaining
  test stays green; no result changes.
- The BB2-mode behaviour that only `tests/ab3` checks today keeps a test.
- The AB3-specific extension points cost nothing in the remaining
  programs (group 2), with the switch only in `ext.h`.
- What a later take-up needs stays in the tree, and its starting point is
  recorded (one build with the option on).

**Non-Goals:**

- Keeping `blitz2-ab3` working while off; deleting AB3 code.
- Re-targeting other open changes (Q4: when their work starts).
- CLAUDE.md, agent definitions, memory (open question Q6).

## Decisions

### D1 Order and groups (user, Q1)

Q1: "Own change, after 4.6 (Recommended)". Group 1 after task 4.6 of
`compiler-static-library` (merged) and before its task 4.7; group 2
after 4.7. Group 1 includes the edit of `compiler-static-library` that
its task 5.1 and its delta need (D7). Task 4.7, when the coordinator
writes it into `compiler-static-library/tasks.md`, has no AB3 tests: no
`ab3_cli`/`ab3_cli_prev` checks, only a build with `-DBLITZ2_AB3=ON`.
`ab3inc.c` uses the shared module `cliinc.c` (its copy of the include
line counting goes, `cliinc` is in `BLITZ2_AB3_SOURCES`): the user's
decision "Task 4.7: ab3inc.c on the shared module; extension marks",
(1), which takes precedence over the earlier "no accessor in `ab3inc.c`,
`cliinc` not in `BLITZ2_AB3_SOURCES`" of this paragraph.

### D2 The option (P1)

`option(BLITZ2_AB3 "..." OFF)` in the top `CMakeLists.txt`, before
`programs/blitz2` is added. Text: "blitz2-ab3, tedstub-ab3 and the AB3
tests; AB3 mode is suspended until it is taken up again, not maintained,
may not build". With it on, `message(STATUS ...)` says the same. Under
`if(BLITZ2_AB3)`: the list of plan 2.2 step 2. A generator expression on
`blitz2-ab3` that stays outside the `if()` fails the generate step, so
`cmake/basic-test-model.cmake` writes its `ab3 =` key only with the
option, and `libs/userlibs/testlib` drops the set `^blitz2-ab3@80DB` and
its dependency without it.

### D3 What stays registered (M2) and the presets (M3)

The host tools and host tests of the AmiBlitz3 file formats stay
(`shared/ab3job` + `ab3args`, `shared/xtra` incl. `xtra_ab3`, `bbsrc
ab3`, `tools/xtra`, testreg's AB3 cell support and its tooltest,
`shared/tokenizer`): blitz2-compiler links `ab3args.c` and `xtra_ab3.c`
itself, and they are not tests of blitz2-ab3. The preset `oracle` stays
with its `displayName` naming `-DBLITZ2_AB3=ON`; with the option off it
selects no test (the self-test `t_oracle` lives in the scratch project of
`cmake/emulation-owner-test.cmake`). `all`, `host`, `emulator`,
`bug-orig`, `originals`, `perf`, `coverage`: unchanged, the AB3 tests are
simply not registered.

### D4 The a4-area check (P3)

The POST_BUILD `check-a4-area.cmake` moves from `blitz2-ab3` to
`blitz2-compiler` (always, under `BLITZ2_BASEREL`); its broken-input
tests exist (`blitz2_a4area_*`). The comments of the check and of
`docs/development.md` follow.

### D5 The test gap (P4)

Before the `if()` removes `tests/ab3`, each BB2-mode case that only it
runs gets a test on `blitz2-compiler` (`tests/blitz2/compiler-cli`) or
`tedstub-c` (the model's `compile.warnings`), or the report names the
existing test that covers it:

- the type warnings: `warn-*` of `tests/ab3/model` (`warn-datafrac`,
  `-datafrac-bb2`, `-datafrac-inc`, `-datafrac-many`, `-divfrac`,
  `-divfrac-many`, `-divquick`, `-floattop`, `-longwrap`, `-none`,
  `-quickwrap`, `-shift`) and `typewarn`, `typewarn_err`, `typewarn_off`,
  `typewarn_r`, `typewarn_werr` of `tests/ab3/cli` — as BB2 sources on
  `blitz2-compiler` (console, `-w`, `-werr`, `-r`);
- the BB2-mode cli cases `asm_bra_l_bb2`, `asm_short_range_bb2`,
  `asm_short_zero_bb2`, `chr_bb2`, `funcstmt_bb2`, `incother_bb2`,
  `inctext_bb2`, `macthen_bb2`, `proc_bb2_at`, `proc_bb2_ntret`,
  `proc_bb2_seven`;
- the model's `source-mode = "bb2"` tests `bb2`, `esc-bb2`,
  `esc-dcb-bb2`, `proc-bb2-fast`, `warn-datafrac-bb2`.

`inctext_bb2` and `incother_bb2` overlap #1276 (task 4.7: text includes
in blitz2-compiler); what 4.7 adds counts as their cover if it is merged
first, else the report names the gap and 4.7 closes it. A case whose
expected output on `blitz2-compiler` differs from blitz2-ab3's BB2 mode
(not only the source name) is not adjusted: it goes to the coordinator
as a finding. `tests/README.md` ("The type warnings are judged by the
tests of `tests/ab3`") and the header of `tests/blitz2/warn-types.test.toml`
name the new place.

### D6 The switch-off state recorded (P5), the off state (M1)

Once, at the commit of group 1, a build with `-DBLITZ2_AB3=ON` (no test
run): builds or not, recorded in `reports/switch-off.md` of this change
with the commit. No test of the off state of its own: every default
configure is it.

### D7 compiler-static-library (K3, the delta)

Group 1 edits `openspec/changes/compiler-static-library/`:

- `tasks.md` 5.1, the sentence on the prev build, becomes: "with the
  prev build of origin/main 30b323aa8 (group 1, commits c1e48c9ac and
  f2aa97ac8, accepted with the full run of the entry "2026-12-06 The
  full acceptance together with compiler-static-library group 1") and no
  `PREV_INTENDED`: group 4's only intended change since then
  (`blitz2-ab3`'s usage line, task 4.4, commit 620d881eb) is in a
  program that the change `ab3-switch-off` no longer builds; any
  difference goes to the coordinator." The rest of 5.1 unchanged.
- `tasks.md`, the "prev identical" filter in the head: `ab3_cli|` is
  removed (`ctest -R 'prev|corpus|compiler_|site_examples|ted_ab'`); the
  done tasks' "Verify" texts that name `ab3_cli` stay as the record of
  what was run.
- `specs/compiler/command-line-compiler/spec.md`, "Warnings on the
  console": "`-w` and `-werr` SHALL select the warnings as in
  `blitz2-ab3`." becomes "`-w LIST` SHALL set the warnings shown and
  `-werr LIST` the warnings that are errors, in place of the source's
  setting; LIST SHALL be `all`, `none`, `NAME` or `-NAME`,
  comma-separated, read left to right." — taken from blitz2-compiler's
  usage text (`tests/blitz2/compiler-cli/usage.txt`, `compargs.c`); no
  behaviour changes. If the implementer finds the code does otherwise,
  that goes to the coordinator, not into the sentence.

### D8 Docs (P7), site (P8), specs (P9), the AB3 changes (P10)

Docs: `docs/ab3/README.md` a head note "suspended"; README: the
`blitz2-ab3` rows and section become one paragraph (suspended, the
option, `docs/ab3/`), `tedstub-ab3` goes; `tests/README.md`: "Tests of
AB3 mode" and the oracle preset "only with `-DBLITZ2_AB3=ON`";
`docs/development.md`: the prev list without AB3, the a4 check (D4);
`docs/structure.md`, `docs/architecture.md` where they count
`blitz2-ab3` among the built programs; `TODO.md`: "Source compatibility
with AmiBlitz3" gets "(suspended 2026-12-06)" and stays open.

Site: the pages stay (link tests and `hugo.txt` unchanged); the index
pages of `docs/ab3-mode/` and `docs/ab3-compared/` and
`how-to/ab3-from-the-shell.mdx` get a note at the top that AB3 mode is
suspended and not part of the release; the other pages that offer
`blitz2-ab3` as a program the build makes are reworded or drop it.

Specs: this change's deltas (`testing/ab3-tests`, `compiler/warnings`,
`compiler/debug-constant`). Unchanged, as AB3 requirements not tested
while off: `ab3-compat/*`; `compiler/expression-types` (the "blitz2 and
blitz2-ab3 (AB3 mode)" rules), `compiler/intrinsics`,
`compiler/literal-characters` (scenario "AB3 mode"),
`testing/previous-commit` (the `tests/ab3/model` comparison),
`testing/coverage` (the coverage of `blitz2-ab3`),
`testing/basic-test-runner` (the cells `ab3`/`amiblitz3`),
`testing/test-selection` (the tracefile of `blitz2-ab3`).

`ab3-libs-variant`, `ab3-mode-g5`: one line in each proposal "Paused:
AB3 mode is suspended (ab3-switch-off) until it is taken up again"; not
archived.

### D9 Group 2: the hooks in ext.h (user, Q2)

Q2: "Switch only in ext.h (Recommended)". The clarification of that decision:
the AB3-specific hooks are compiled out with `#if`/`#ifdef`; "Hooks that
a remaining program uses (e.g. the include points blitz2-compiler takes
with #1276) are not AB3-specific".

- Kept out-of-line (used by a remaining program): `ext_warnsets`,
  `ext_warning` (blitz2-compiler's `compargs.c`, TED's `ext_bb2ed.c`),
  and the include points 4.7 gives blitz2-compiler (`ext_incopen`,
  `ext_readinc`, `ext_incline`, `ext_incdone`, `ext_errpos`, in the form
  4.7 leaves them). Any other point that 4.7 or a later merge gives a
  remaining program an implementation of is kept too; the implementer
  lists the final split in the report.
- AB3-specific (every other point and the data objects `ext_toklist`,
  `ext_mathq`): with the option off, `ext.h` includes a new header
  `ext_bb2.h` holding their bodies, moved verbatim from `ext_bb2.c`, as
  `static inline` functions (the data objects as what `ext_bb2.c` defines
  them to, kept as objects if a site writes them). With the option on,
  `ext.h` declares them as today and `ext_bb2.c` includes `ext_bb2.h` to
  define them out-of-line. One copy of each body; the storage class comes
  from a macro `ext.h` defines, so `ext_bb2.c` and `ext_bb2.h` hold no
  switch (this is the planning agent's form of "only in ext.h"; Plan,
  below).
- The compile define is `BLITZ2_AB3` itself (`1`/`0`), set by CMake on
  `blitz2_core`, every `blitz2_program` and TED's objects that include
  `ext.h`, from the option. One name for option and define (Plan, below).
- `checkcore.cmake`: `BLITZ2_AB3` allowed in `src/ext.h` only; any other
  file of `src/` with it still fails. Its header, its message and
  `docs/development.md`'s line on it say so. Broken-input tests:
  `blitz2_checkcore_broken` unchanged (a chunk file with the define); a
  new one with a copy of `ext_bb2.c` that has the define (the file next
  to the allowed one).
- No chunk file and no `ab3*.c` changes. The comment of `ext.h` (head)
  names the two forms.

Check (P6): prev identical against the commit before group 2
(`ctest -R 'prev|corpus|compiler_|site_examples|ted_ab'`, `libs`), no
`PREV_INTENDED`; the sizes of `ted`, `blitz2-compiler`, `tedstub-c`
before and after in the report and the commit message; one build with
the option on (does it still build; recorded, as D6).

### Choices of this planning step (planning agent, D-043 (b))

- **C1 The define is `BLITZ2_AB3`, and checkcore exempts `ext.h` only**
  (instead of another macro name that checkcore's regex would not see,
  which would leave checkcore's statement "free of a build switch" false
  without anyone changing it — rule 2). What can go wrong: a later
  reader takes the exemption as permission for more files; the check
  still names every other file.
  `Point: define BLITZ2_AB3, exemption ext.h only — L1 Unlikely / I2 Medium / E3 Proven (checkcore.cmake scans every file of src/ for the string BLITZ2_AB3) → Monitor`
- **C2 `ext_bb2.h` with a storage-class macro from `ext.h`**: one copy
  of the bodies, the switch in `ext.h` only. What can go wrong: a body
  that refers to a `static` of `ext_bb2.c` does not compile inline; then
  that object moves with it, or the point is kept out-of-line and named
  in the report.
  `Point: ext_bb2.h form — L2 Possible / I2 Medium / E2 Reasoned → Plan`
- **C3 The csl edits (D7) are a task of group 1 of this change**, as the
  brief says ("that edit to compiler-static-library is part of group
  1"); the delta sentence is restated from the code (D7), not invented.
  `Point: restated -w/-werr sentence in csl's delta — L2 Possible / I2 Medium / E2 Reasoned → Plan`
- **C4 No order set against `first-release` and `perf-hot-path-coverage`**
  (both edit `tests/README.md`; `first-release` also the top
  `CMakeLists.txt` install and `CMakePresets.json`): whichever merges
  second rebases its text; `first-release` already excludes AB3.
  `Point: text overlaps with first-release, perf-hot-path-coverage — L2 Possible / I1 Low / E2 Reasoned → Monitor`

## Contradictions (rule 2)

- **K1** — resolved by the answers. `checkcore.cmake` ("The define of
  the former second build, BLITZ2_AB3, must not come back in any of
  them"; it scans every file of `src/`, `ext.h` included: `file(GLOB …
  src/*)` in `programs/blitz2/CMakeLists.txt`) and `docs/development.md`
  ("no `BLITZ2_AB3` in the sources of the library and its extensions")
  against the clarification of the decision "AB3 out of build and tests until it is taken up again" (#if/#ifdef). No recorded user
  decision stands behind checkcore (the design of the archived change
  `blitz2-ab3-extension-points`); Q2 "Switch only in ext.h" places the
  switch. So: `ext.h` is under the check today; group 2 changes the check
  to allow the define in `ext.h` only (D9, C1), and the development.md
  line with it.
- **K2** — resolved by Q3 of the decision "AB3 out of build and tests
  until it is taken up again": "Active, AB3 part paused (Recommended)".
  The earlier AB3 answers (formerly D-029, D-030) are shown to the user
  when AB3 is taken up again and do not apply on their own; this change
  applies none of them.
- **K3** — resolved by Q1 ("5.1 drops the ab3 PREV_INTENDED"): D7.
- **K4** — resolved, nothing to do. The scope of that decision names "TED's AB3 mode
  (ted-ab3)"; Q7 (a) of "2026-12-06 compiler-static-library: Q1, Q3,
  Q5, Q7" dropped it and task 4.4 built none. TED keeps only a comment
  (`programs/ted/src/core/fileio.c:579`); `tedcore` is linked into
  `blitz2-ab3`, which is no longer built. No TED source changes.
- **K5** — resolved by Q4 ("Move when taken up"): nothing here.
- **K6** — named, not resolved (wording). The rule line of Q2 in the
  round's decisions file reads "no compiler source file is touched"; the
  option the user chose (plan, Q2 (b)) says "chunk files untouched" and
  moves the bodies out of `ext_bb2.c`, so `ext.h`, `ext_bb2.c` and the new
  `ext_bb2.h` (all in `src/`) change. The quote ("Switch only in ext.h")
  does not forbid that, and where the rule line and the quote differ the
  quote wins (D-042); this change follows the option's text. The
  coordinator may want the rule line to read "no chunk file".

## Overlaps with open changes

Files this change and another open change would both edit:

- `programs/blitz2/CMakeLists.txt`, `tests/corpus/amiga/CMakeLists.txt`,
  `openspec/changes/compiler-static-library/` (tasks, delta):
  `compiler-static-library` 4.7 — ordered by Q1 (D1).
- `programs/blitz2/src/ext_bb2.c`: 4.7 moves the include points — group
  2 after 4.7 (Q1, P2).
- `programs/blitz2/src/ext.h`: `acidlibs-on-demand`,
  `compiler-function-optimizer`, `console-break-option` add or use
  points; by Q4 they are re-planned when taken up; a point they add for a
  remaining program is kept out-of-line.
- `tests/README.md`: `first-release`, `perf-hot-path-coverage`,
  `acidlibs-on-demand`, `single-expression-emitter`; `README.md`, top
  `CMakeLists.txt`, `CMakePresets.json`: `first-release` (C4).
- `docs/development.md`, `cmake/prev.cmake`: `single-expression-emitter`
  (this change leaves `prev.cmake` as it is).
- `site/` pages: `first-release`.
- `ab3-libs-variant/proposal.md`, `ab3-mode-g5/proposal.md`: one line
  each (P10).

## Risks / Trade-offs

- [A remaining test reads a file or target only `tests/ab3` provides
  (e.g. `EXPRMATRIX_DATA_SOURCES`, the CD subset)] → task 1.3's clean
  configure and `ctest -N` find it; the export stays harmless when
  unread.
- [A BB2-mode case behaves differently on blitz2-compiler] → D5: a
  finding for the coordinator, not an adjusted expect.
- [Group 2 drops a data-carrying point instead of inlining its body
  (`ext_toklist`, `ext_mathq`, `ext_procmax`, `ext_procstackbytes`,
  `ext_procclrloc`, `ext_proctype`, `ext_procoptional`)] → the bodies are
  moved verbatim; the prev comparison without `PREV_INTENDED` is the
  check. The underlying risk is I5 (an unintended change of results),
  named in the plan's Q2 rating.
- [AB3 mode rots while off] → accepted by the decision "AB3 out of build and tests until it is taken up again"; D6 records the last
  state.

## Migration Plan

Group 1 is one batch of commits on a worktree branch; group 2 another
after 4.7. Rollback: configure with `-DBLITZ2_AB3=ON` (group 1) — no
guarantee that it builds; group 2 is reverted by its commit.

## Open Questions

**Q6 (the user's: rule texts in CLAUDE.md, agent definitions, memory).**
Answered by the user on 2026-12-06 ("Accept as proposed", "Annotate",
"Remove it"; `rounds/first-release/decisions.md`, "2026-12-06 AB3
switch-off: Q6, CLAUDE.md, agent definitions, memory"); the decision IDs
in the wording below were replaced after the register was distilled. This
change edits none of these files; group 1 does. The wording:

- `CLAUDE.md`, the preset line: (a) changed to
  `ctest --preset oracle    # AmiBlitz3's compiler checks tests/ab3; only with -DBLITZ2_AB3=ON (AB3 mode suspended)`;
  (b) removed. Recommended: (a) — the preset stays (M3) and the line
  says when it does something.
- `.claude/agents/implementer.md`: description "(compiler
  blitz2/blitz2-ab3, TED, …)" → "(compiler blitz2, TED, …)"; the
  paragraph "* AB3 mode: an AB3 extension …(D-029)." becomes:
  "* AB3 mode is suspended: `blitz2-ab3`, `tedstub-ab3` and
  `tests/ab3` are built only with `-DBLITZ2_AB3=ON`, and shared code no
  longer has to serve them. When AB3 mode is taken up again, the earlier
  AB3 decisions are shown to the user again; until then the text below is
  kept as it was: an AB3 extension (behaviour only AB3 mode has, compared
  with the blitz2 port) only in `programs/blitz2/src/ab3*.c` behind an
  extension point of `ext.h`; a change of the blitz2 port's own rules
  goes into the shared code and applies to AB3 mode too."
- `.claude/agents/tester.md`: description "- ab3_cli/ab3_cli_ref cases,
  bug-orig tests, …" → "- bug-orig tests, …"; line 10 "`tests/ab3/`" →
  "`tests/ab3/` (only with `-DBLITZ2_AB3=ON`; AB3 mode suspended)".
- `.claude/agents/site-writer.md` line 33: after "the AmiBlitz3 support
  "AB3 mode"." add "AB3 mode is suspended: it is not built and not part
  of the release; pages name it only as suspended."
- `.codex/agents/*.toml`, `.vibe/agents/*.toml`: the same content in
  their own (shorter) form: `implementer.toml` description "compiler,
  AB3, TED, …" → "compiler, TED, …"; `tester.toml` "(AB3 CLI, bug-orig,
  …)" → "(bug-orig, …)"; `site-writer.toml` the added sentence; the
  `.vibe` copies of the paragraphs as above.
- Memory note "AB3 G3/G4 state 2026-11-04" (`ab3-g3-g4-state.md`, stale
  since 2026-11-05): (a) removed with its `MEMORY.md` line; (b) replaced
  by one line "AB3 mode suspended (change ab3-switch-off)".
  Recommended: (a) — the decision and this change carry the state.

Rating of the recommendation: what can go wrong is a rule text the user
words otherwise; undone by an edit of the files. Step 2 makes it the
user's regardless ("a rule text in CLAUDE.md or an agent definition").
`Point: Q6 wording as proposed — L2 Possible / I1 Low / E2 Reasoned → Decide (step 2)`

## Findings of group 1

- **The place of a warning in an include (task 1.1).** blitz2-ab3 names
  the include and its line for a warning or an error inside an include
  (`warn-datafrac-inc`, `incerr_tok`); `blitz2-compiler` names the
  `INCLUDE` line of the main source (measured with the model's include
  tokenised: `warn_datafrac_inc.bas:10: warning: ...` for the include's
  line 3). Not adjusted: `warn-datafrac-inc` stays a gap with
  `inctext_bb2` and `incother_bb2` for task 4.7 of
  `compiler-static-library` (#1276). The table: `reports/switch-off.md`.
- **D7's sentence on `-w`/`-werr` (task 1.4).** The lists change the
  source's setting item by item (`set = (set & keep) | add`,
  `shared/ab3job/ab3args.c` `warnlist`, `clijob.c` `cli_warnsets`):
  `all` and `none` replace it, `NAME` and `-NAME` add and remove one
  warning and keep the rest of the source's setting. D7's text ("in
  place of the source's setting") does not say that; the sentence of the
  delta of `compiler-static-library` is left unchanged until the
  coordinator decides, and task 1.4 stays open.
- **BB2-mode cases of `tests/ab3` beyond D5 (task 1.1):** `incerr_tok`
  (the finding above), `macrobuf_xtra` (#336, covered by the
  `compiler-macrobuff-*` tests with `fixed-orig = 336`), and
  `ab3xtra_tok`, `ab3xtra_tok_r`, `latin1_stray` (AmiBlitz3's `.xtra`
  format, a message of blitz2-ab3 only).
