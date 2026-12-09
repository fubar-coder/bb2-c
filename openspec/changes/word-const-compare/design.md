# Design

## Context

See proposal.md, "Why". The model is #978's fix (a Byte value and a constant
from 128 to 255), as the port has it at b3c76c378:

- The typing pass decides it. `p5binpre` (`eval.c`, "#978: an equality
  comparison of a byte value") marks the constant operand (`P5F_SIGNEXT`)
  of `=`/`<>` when the other operand is one Byte element (`ETN_VAR`,
  `T_BYTE`) and the path is `ETY_COMPARE` (a Word comparison of a literal,
  named constant or fold) or `ETY_EXACT` (a whole value written with a
  point, a Quick, compared exactly). `p5encode` ("Fixed (#978)") subtracts
  256 from a marked whole value 128..255 before the value is written in
  the type of the comparison (Byte to Quick).
- A lone literal taken in its own leaf type keeps the build's code
  (`p5constapply`: `p5leaft(p) == take && !flt` -> `P5F_BUILD`, the code of
  `constemit`). For #978's literal (a Word, taken as a Word) that is
  `constemit`'s Word branch with `ELF_SIGNEXT`, set on the build node by
  `binopbuild` (`eval.c`, "Fixed (#978): an equality comparison (= or <>)
  of a byte value"). `constemit`'s Long and Quick branches of
  `ELF_SIGNEXT` and `byteconst`'s `x.0` case are #1301 (probably dead).
- A Word value compared with 32768..65535: the constant's smallest type is
  a Long (spec, "A whole constant takes its smallest type"), so the
  comparison is a Long comparison (`ETY_COMPARE`, `las == ras == T_LONG`),
  the Word sign-extended. A lone `$9000` is taken as a Long, its leaf type:
  `p5constapply` keeps the build's code, `move.l #$00009000` or the
  `cmp.l` immediate. A whole value with a point from 32768 up
  (`36864.0`) is not exact in 16.16, so beside a Word it is a Float (spec,
  "A constant with a point is read by its operands"): presumably a Float
  comparison, which `p5encode`'s sign extension (Byte to Quick only) and
  its early FFP branch for a literal with a point do not reach. Task 1
  confirms the paths.
- The expression-type tables tool (`tools/lib/exprtype_tables`: `rules.c`
  `byte978`, `page.c`, `tsr.c`) models #978's rule and writes
  `docs/blitz2/expression-type-tables.md`.

Recorded material read for this design (decisions repository): `decisions.md`
D-042 to D-056 (D-043, D-044, D-047, D-050, D-056 bear on it); `process.md`,
`catalog.md`; round `first-release`, `decisions.md`: "Fold exceptions
(reports/fold-exceptions.md): #978 and the wording" (2026-12-08), "#978's
width: measured in 7.6" (2026-12-08, with its follow-up), "#978: a whole
constant written with a point; dead constemit branches" (2026-12-09),
"After constant-fold-pass-values: analyses and fixes of its issues"
(2026-12-09, with its follow-up); `areas/compiler.md`, the #978 entries of
2026-11-09; `tasks/constant-left-coverage.md` (the #978 cells). Greps:
`grep -n '^## '` of `decisions.md` and of the round's `decisions.md`;
`grep -rln '#978\|#1298\|1298'` over the repository (without
`archive/2026-12-06-register/`); `grep -n '#978\|1298' decision-candidates.md
areas/*.md tasks/*.md`. No candidate of `decision-candidates.md` names
#978 or #1298.

## Goals / Non-Goals

**Goals:**

- The rule of the spec delta, decided in the typing pass alone, for every
  constant form and surrounding of #978's rule.
- A bug-orig test that shows the bug (REPRODUCED) before the fix and the
  fix (FIXED) after it, with the originals' cells declared.
- #978's behaviour and every other result unchanged (prev comparison).

**Non-Goals:**

- The build side's constant code (#1301): neither extended nor removed.
- A general "constant as the bits of the other operand" rule for Long,
  Quick or Float values.
- The website texts themselves (the coordinator's; the change drafts them).

## Decisions

### D1. Measure first; a stop on a surprise

Task 1 writes the test program of the scenario (all forms, orders,
elements, surroundings, the interactions, the Long controls) and runs it on
the port and on the originals 1.95 and 2.10 (the model test's original
cells). It stops for a decision (Decide, to the coordinator) when an
original matches a case the issue expects to fail, refuses a form, differs
between 1.95 and 2.10, or a Long control fails in the port; when only the
port's paths differ from the Context above (e.g. the point form is not a
Float comparison), the implementer adapts D3 and names it (Plan).

`Point: an original matches $9000 in some surrounding (the issue is expected from the code only) — L2 Possible / I2 Medium / E2 Reasoned → Plan` (covered by the stop of task 1).

### D2. The fix in the typing pass only; the build side untouched

The pass marks the constant (`p5binpre`) and writes its value (`p5encode`);
`p5constapply` does not keep the build's code for a constant marked by the
Word rule, so the pass writes `$FFFF9000` itself. No flag on the build node,
no change in `binopbuild`, `exprtype_binop`, `constemit` or `byteconst`.

Alternative: mirror #978 on the build side (`ELF_SIGNEXT` with a word
width, `constemit`'s Long branch). Rejected: it would make the Long branch
that #1301 finds probably dead live again, and the change would depend on
code #1301 may remove (the brief: not depend on those branches).

`Point: a numeric Word comparison that still reaches the build's constant code misses the rule — L1 Unlikely / I3 Observable / E2 Reasoned → Plan` (the test covers every form and surrounding of the spec delta; `p5end` falls back to the build only in constant mode, for a string result or a tree with a string leaf, #1301).

### D3. The width from the other operand; every type of the comparison

A second mark beside `P5F_SIGNEXT` (or one mark with the width taken from
the other operand's type: the implementer's choice, named in the commit)
for a constant compared with one Word element (`ETN_VAR`, `T_WORD`) in
`ETY_COMPARE` and `ETY_EXACT`, and in the path a Word compared with a
whole value with a point takes (task 1). `p5encode` subtracts 65536 from a
marked whole value 32768..65535 before the value is written, in every type
of the comparison including Float (the FFP value of -28672 is exact),
before the early FFP branch of a literal with a point. A value that is not
whole (`36864.5`) and a value outside 32768..65535 are not touched.

Alternative: refuse the point form or leave it mathematical. Rejected under
the assumption of Q1 (option A); if the user takes Q1 option B, D3 drops the
point form and the scenario "A whole constant written with a point" changes.

`Point: the Float path of a point constant beside a Word needs more than the mark (p5encode's FFP branch) — L2 Possible / I1 Low / E2 Reasoned → Monitor`

### D4. One new test; #978's test unchanged

`tests/bug-orig/compiler/compiler-word-const-compare.test.bas`/`.toml`, a
test of the BASIC test model with the cases of the spec delta, in the form
of `compiler-byte-const-compare` (cases for the literal and named
constant, the fold, the point, the surroundings and element forms, the
interactions and the Long controls; the controls that the original gets
right sit in the same cases, as #978's `eq_negative`). It is committed
before the fix without `fixed-orig` (REPRODUCED in `ctest --preset
bug-orig`), the originals' results declared as deviations of their cells;
the fix commit adds `fixed-orig = 1298`. `compiler-byte-const-compare` is
not edited: it is the check that #978 stays.

`Point: the interactions and Long controls in the fixed-orig test instead of a regression test — L1 Unlikely / I1 Low / E3 Proven (tests/README.md, "Fixed tests": a fixed test judges the expectation; its controls may pass in the original as #978's eq_negative does) → Monitor`

### D5. Spec: ADDED beside #978's requirement

One ADDED requirement in `compiler/expression-types` next to "A whole
constant from 128 to 255 compared with a Byte variable is the byte it
stands for". The requirements "Comparisons compare the full value" and "A
constant expression is computed like its variable form" are not modified:
#978's exception stands beside them the same way, without a MODIFIED delta.

`Point: ADDED only, no MODIFIED of the two general requirements — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

### D6. Tests per task, one batch at the end; order with parallel work

Each task runs its targeted tests (named in tasks.md) and `ctest --preset
host`; the prev comparison of the fix task runs on the subset that holds
compiled programs (`prev|corpus|compiler_|site_examples|ted_ab` and the two
tests), as task 7.6 of constant-fold-pass-values did. One batch at the end:
a clean rebuild, `all`, `bug-orig`, `originals` (CLAUDE.md rule 5, D-047;
the brief: one batch, not per task). Fix-scope by the implementer and again
by the coordinator before the merge (rule 4).

Files shared with other open work: `programs/blitz2/src/eval.c`
(`compiler-function-optimizer`: `afunction`; the parallel issue work on
#1300, #1299, #1289, #1301, which may touch `p5constresult`, the bit
operators, the Quick division and `constemit`/`byteconst`) and
`docs/blitz2/deviations.md` (`ab3-mode-g5`, paused: the #940 row). Different
functions and rows: no order is needed; whoever merges second rebases.

`Point: a merge conflict or a changed context in eval.c with the parallel #1300/#1299/#1301 work — L2 Possible / I1 Low / E2 Reasoned → Monitor`

## Risks / Trade-offs

- [An original behaves unlike the issue's expectation] -> task 1 stops (D1).
- [The Word rule also catches a Byte value or a Long] -> the interaction
  cases of the test and the unchanged `compiler-byte-const-compare`.
- [An executable that holds such a comparison changes] -> intended; the
  list in `prev-intended/`, `PREV_NOTLARGER`, named in the commit message.
- [A program relied on `If w=$9000` never matching] -> the deviations row
  and the site entry name it (kind F; #978 was severity 5).

## Questions for the user (Decide)

**Q1. The extent of the Word rule.** Step 2 of the decision process: the
recorded answers that set #978's extent ("only = and <> sign-extend the
constant; ordering comparisons stay mathematical", `areas/compiler.md`
2026-11-09; "Auch für Faltungen (Recommended)", 2026-12-08; "Ja, auch mit
Punkt (Recommended)", 2026-12-09) were given for the Byte case; the user's
question for the Word case ("sollten wir dann nicht auch `If w=$9000`
ermöglichen?") names the literal only. The plan works with option A.

- A (recommended): #978's extent: `=`/`<>` only; literal, named constant,
  fold, whole value with a point; one Word element; ordering comparisons,
  arithmetic and `Case` keep the constant.
- B: as A without the point form (`w=36864.0` stays mathematical, no
  match): D3 and one scenario drop; the Float path need not be touched.
- C: as A, and `Case $9000` of a `Select w` matches too: a second
  requirement and a further code path (`Select`), beyond #978.

`Point: option A turns out not to be the user's choice — L1 Unlikely / I3 Observable / E2 Reasoned → Plan by the matrix; Decide by step 2 (a recorded answer for another case bears on it)`

## Contradictions (rule 2, named, not resolved)

- None with a recorded decision. Noted: the new requirement is, as #978's,
  an exception to "Comparisons compare the full value" and "A constant
  expression is computed like its variable form"; the user's decision to
  fix #1298 accepts it as #978's did (D5).
