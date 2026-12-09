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
- A `Case` of a `Select` (`docase`, `tokens1.c`, blitz2.s:13130; Fixed
  (#1238)): the Case is evaluated as itself (no wanted type, `bakevalu`)
  and compared with the Select's value, which `doselect` pushed, exactly in
  the wider of the two types (`selwidecase`, `selcmptype`, `eval.c`). A
  constant the Select's type holds exactly (`selcasefits`: Byte -128..127,
  Word -32768..32767, Long, Quick, Float) is evaluated again in the
  Select's type, the code as before. So `Select a : Case $90` with
  `a.b=$90` evaluates `$90` as a Word and compares with `cmp.w` against
  the Select's value loaded by `selload` (`ext.w`, $FF90): no match;
  `Select w : Case $9000` evaluates `$9000` as a Long and compares with
  `cmp.l` against `ext.l` of the Word: no match. That is the same
  mismatch as in `=`, on another code path: no `p5binpre`, no
  `P5F_SIGNEXT`; the constant's value is written by `p5encode` at the
  top of the Case's own evaluation. Task 1 confirms this on the port.
  `docase` evaluates one expression per `Case` (no range form seen in
  `docase`): task 1 checks `Case $80 To $90` and a comma list; where the
  forms exist their comparisons are not equality comparisons and stay
  mathematical (D7).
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
  constant form and surrounding of #978's rule, also `Case` of a `Select`
  (Q1, option C) and for Byte as well as Word.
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
marked whole value 32768..65535 before the value is written, by the
value, not by the type of the comparison (as task 7.6 of
constant-fold-pass-values did for `a=144.0`, `ETY_EXACT`): the pass knows
the constant exactly as a fraction (`p5qval`), so a whole value written
with a point beyond the Quick range (`36864.0`, whose comparison with a
Word is a Float comparison by the typing rule) is written as the Word/Long
comparison with the sign-extended constant (-28672) instead of the Float
comparison. A value that is not whole (`36864.5`) and a value outside
32768..65535 are not touched.

Decided by the user (Q1, below): the point form stays in the rule, also
beyond the Quick range. If task 1 shows that the pass cannot write the
Word/Long comparison for it (the typing rule makes the comparison a Float
comparison, and the result type of the pass cannot be changed from the
constant's mark alone), the change stops for a decision (Decide) with the
measured paths; an alternative that keeps the Float comparison with the
FFP value of -28672 (exact) is the fallback to propose then.

`Point: the Word/Long comparison for a point constant beyond the Quick range needs more than the mark (p5encode's FFP branch, the comparison's type) — L2 Possible / I2 Medium / E2 Reasoned → Decide (task 1.2) if it cannot be written`

### D4. One new test for Word; #978's test gets a Case for Byte

`tests/bug-orig/compiler/compiler-word-const-compare.test.bas`/`.toml`, a
test of the BASIC test model with the cases of the spec delta, in the form
of `compiler-byte-const-compare` (cases for the literal and named
constant, the fold, the point, the surroundings and element forms, the
interactions and the Long controls; the controls that the original gets
right sit in the same cases, as #978's `eq_negative`). It is committed
before the fix without `fixed-orig` (REPRODUCED in `ctest --preset
bug-orig`), the originals' results declared as deviations of their cells;
the fix commit adds `fixed-orig = 1298`. The `Select`/`Case` cases for Word
(`Select w : Case $9000`, a fold, a point value, `<>` has no Case form) are
cases of the same test.

The Byte `Case` extension is a task of its own (tasks 3.x) with its own
cases: new cases `byte_const_case*` in
`tests/bug-orig/compiler/compiler-byte-const-compare.test.bas` (`Select a :
Case $90` with `a.b=$90`; `Case 200`, a named constant, a fold, a point
value `144.0`; the controls `Case 144.5`, `Case $FF90`, `Case -112`). The
test keeps `fixed-orig = 978`: it is the same bug class and the test's
header describes it; its `[deviations."compiler=orig195"]` table gets the
original's results of the new cases (tests/README.md, "Fixed tests": a
fixed test judges the expectation; the cell with the original passes with
the declared deviations). Its existing cases are not edited: they stay the
check that #978 stays. The #978 row of `docs/blitz2/deviations.md` is
amended in that task (its closing "every other byte context (`a.b=200`,
arithmetic, `Case`) keeps the constant" loses `Case`), and so do the spec
requirement (D5) and `docs/blitz2/expression-types.md`'s #978 section.
The commit message of that task names the Byte `Case` extension of #978's
fix with `Fixes #1302` (its own issue, decided 2026-12-09) and `Refs #978`, `Refs #1238`.

`Point: the interactions and Long controls in the fixed-orig test instead of a regression test — L1 Unlikely / I1 Low / E3 Proven (tests/README.md, "Fixed tests": a fixed test judges the expectation; its controls may pass in the original as #978's eq_negative does) → Monitor`

### D5. Spec: ADDED for Word, MODIFIED for Byte

One ADDED requirement in `compiler/expression-types` for the Word rule
(`=`, `<>` and `Case`) and one MODIFIED requirement, "A whole constant from
128 to 255 compared with a Byte variable is the byte it stands for",
copied whole from the main spec with `Case` added to the rule (the
closing sentence no longer lists `Case` among the contexts that keep the
constant) and a scenario for `Case`. The requirements "Comparisons compare the full value" and "A
constant expression is computed like its variable form" are not modified:
#978's exception stands beside them the same way, without a MODIFIED delta.
"Comparisons compare the full value" also names `Select`/`Case` (#1238): the
Case rule is an exception beside it as well.

`Point: no MODIFIED of the two general requirements — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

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

### D7. `Case` of a `Select`, Word and Byte (Q1, option C)

The rule applies in `docase` (`tokens1.c`) / `eval.c` by the value, as in
`=`: when the Select's type is Byte (whole constant 128..255) or Word (32768
..65535) and the Case is one such whole constant (a literal, a named
constant, a fold, a whole value with a point; `p5caseok`, `p5caseq`:
`p5qval` gives the exact fraction), the Case is the byte or word it stands
for, sign-extended like the Select's value. The place is the Case's own
evaluation before `selcasefits` decides (a constant that does not fit the
Select's type is today evaluated as a Word or Long and compared wider:
`selwidecase`): a Case marked by the rule is rewritten as its sign-extended
value, which `selcasefits` then holds exactly, so the existing code
(evaluated again in the Select's type, the code as before) compares it. The
build side stays untouched (D2). The implementer names the exact place after
task 1's measurement.

`Case` ranges and lists: `Case` compares for equality only in the sources
read; where task 1 finds a range form (`Case $80 To $90`) its comparisons
are ordering comparisons and stay mathematical, as `a<200` does (the
user's rule for #978, `areas/compiler.md` 2026-11-09, applies to ordering).
This is listed as a question only if task 1 shows a real problem (for
example a range that mixes the rule's value with a mathematical bound).

Interaction with #1238 (rule 2, a contradiction to be reported, below):
`Select b : Case 255` with `b=-1` does not match today (the fix of #1238,
test `tests/blitz2/select-case-exact` case `byte_255`, expecting r=3 where
`Case 255` is followed by `Case -1`); with this rule it matches (r=1), the
same as `If b=255`. The corpus program `tests/corpus/tests/t14_select`
(`c.b=200 : Case 200`) prints `byte 200` instead of `byte -56` again (as
the original did). Both are changes the user's decision includes; the
tests move with the Byte task (tasks 3.x). The `deviations.md` row of
#1238 (line 154) is amended there.

`Point: the Case rule contradicts the #1238 test case byte_255 and the corpus program t14_select — L3 Likely / I2 Medium / E3 Proven (read at tests/blitz2/select-case-exact.test.bas:50-56, tests/corpus/tests/t14_select.bas:13-17) → Monitor (the user's decision C includes it; named in the report)`

## Risks / Trade-offs

- [An original behaves unlike the issue's expectation] -> task 1 stops (D1).
- [The Word rule also catches a Byte value or a Long] -> the interaction
  cases of the test and the unchanged `compiler-byte-const-compare`.
- [An executable that holds such a comparison changes] -> intended; the
  list in `prev-intended/`, `PREV_NOTLARGER`, named in the commit message.
- [A program relied on `If w=$9000` never matching] -> the deviations row
  and the site entry name it (kind F; #978 was severity 5).

## Questions for the user (Decide)

**Q1. The extent of the rule: answered, option C (2026-12-09).** Recorded in
the round `first-release`, decisions file, entry "2026-12-09 #1289 fix A;
#1298 extent leaning to C" with its follow-up (the options were A: #978's
extent, `=`/`<>` only; B: A without the point form; C: A and `Case`).

The user: "Ich tendiere zu C. Wieso gibt es bei `If w=36864.0` einen
Float-Pfad? Ich dachte wir benutzen Brüche? Wenn wir C für Word umsetzen,
dann sollten wir das auch für Byte machen." After the explanation (the
Float path is the type of a point constant beyond the Quick range, the
value is an exact fraction, the rule can use the value as task 7.6 did for
`a=144.0`) and the proposal "word-const-compare covers C for Word and Byte,
the Byte `Case` extension a task with its own test (#978), spec delta and
#978's row amended": "Ja, mach das".

The rule of the entry: the change's extent is C (`=`, `<>` and `Case` of
`Select`) for Word (#1298) and Byte (#978's extension), including whole
values written with a point (also beyond the Quick range, `36864.0`). This
change follows: D3 (the point form by the value), D4 (the Byte test), D5
(MODIFIED for Byte), D7 (`Case`).

Open questions: none. A question arises from task 1 only if the
measurement shows that the point form cannot be written as a Word/Long
comparison (D3) or a `Case` range has a real problem (D7).

## Contradictions (rule 2, named, not resolved)

- #1238's recorded fix (a `Case` compares the exact values; the test case
  `byte_255` and the corpus program `t14_select` expect `Select b : Case 255`
  with `b=-1` and `Case 200` with `b=-56` not to match) and the user's
  decision C for `Case` (2026-12-09) pull in opposite directions for a Byte
  or Word Select. The user's later, specific decision (C, also for Byte)
  stands; the #1238 test case, the corpus expectation and the #1238 row of
  `deviations.md` are amended in the Byte task (D7). To be named in the
  report to the coordinator.
- Otherwise none with a recorded decision. Noted: the new requirement is, as #978's,
  an exception to "Comparisons compare the full value" and "A constant
  expression is computed like its variable form"; the user's decision to
  fix #1298 accepts it as #978's did (D5).
