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
  "A constant with a point is read by its operands"): measured, a Float
  comparison (SPFlt of the Word, SPCmp with the FFP constant $90000050);
  `p5encode`'s early FFP branch for a literal with a point of Float class
  runs before the #978 sign extension (measurement, "The port's paths").
  A fold whose value is whole (`36863.5+0.5`, `18432*2.0`) is already a Long
  comparison. For a Byte, `a=144.0` works since task 7.6 of
  `constant-fold-pass-values` (a Quick, `ETY_EXACT`).
- A `Case` of a `Select` (`docase`, `tokens1.c`, blitz2.s:13130; Fixed
  (#1238)): the Case is evaluated as itself (no wanted type, `bakevalu`)
  and compared with the Select's value, which `doselect` pushed, exactly in
  the wider of the two types (`selwidecase`, `selcmptype`, `eval.c`). A
  constant the Select's type holds exactly (`selcasefits`: Byte -128..127,
  Word -32768..32767, Long, Quick, Float) is evaluated again in the
  Select's type. So `Select a : Case $90` with `a.b=$90` compares `$90` as
  a Word with `cmp.w` against the Select's value loaded by `selload`
  (`ext.w`, $FF90): no match; `Select w : Case $9000` compares as a Long
  against `ext.l`: no match (measured). The originals convert each Case to
  the Select's type (`bakeval` in that type, `selcomb`/`selcomw`,
  blitz2.s:13023-13026, :13130-13165) and match these constants: the
  fix of #1238 broke it for them (#1302, a port regression). `Case` has no
  range or list form (measured: "Garbage at End of Line" in all three), so
  there is no ordering question.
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

- The rule of the spec delta for `=`/`<>` (Word), decided in the typing pass
  alone, for every constant form and surrounding of #978's rule; and the
  `Case` of a `Select` (#1302), Byte as well as Word, back to the
  originals' result for 128..255 / 32768..65535.
- A bug-orig test that shows the #1298 bug (REPRODUCED) before the fix and
  the fix (FIXED) after it, with the originals' cells declared; a fixed test
  for #1302.
- #978's behaviour and every other result unchanged (prev comparison).

**Non-Goals:**

- The build side's constant code (#1301): neither extended nor removed.
- A general "constant as the bits of the other operand" rule for Long,
  Quick or Float values.
- The website texts themselves (the coordinator's; the change drafts them).

## Decisions

### D1. Measure first; a stop on a surprise (done)

Task 1 writes the test program of the scenario (all forms, orders,
elements, surroundings, the interactions, the Long controls) and runs it on
the port and on the originals 1.95 and 2.10 (the model test's original
cells). It stops for a decision (Decide, to the coordinator) when an
original matches a case the issue expects to fail, refuses a form, differs
between 1.95 and 2.10, or a Long control fails in the port; when only the
port's paths differ from the Context above (e.g. the point form is not a
Float comparison), the implementer adapts D3 and names it (Plan).

Done (task 1, `reports/measurement.md`): the stop hit twice (the originals
match `Case`; the point form is a Float comparison) and the user answered
2026-12-09 (round `first-release`, entry "word-const-compare after the
measurement: Case a port regression; 36864.0 as 36864"): "#1302 =
Port-Rückschritt, Byte und Word (Recommended)" (a bug-port, test key
`fixed = 1302`, #1298 an original bug for `=`/`<>` only) and, for
`If w=36864.0`: "Welchen Typen hat denn \"w\"? Falls Word, würde ich das
genauso betrachten wie `If w=36864`, bzw. `If w=-28672`." (D3).

`Point: an original matches $9000 in some surrounding — L2 Possible / I2 Medium / E3 Proven (measured: only in `Case`) → Plan` (answered).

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

### D3. The width from the other operand; a point value by its value

A second mark beside `P5F_SIGNEXT` (or one mark with the width taken from
the other operand's type: the implementer's choice, named in the commit)
for a constant compared with one Word element (`ETN_VAR`, `T_WORD`) in
`ETY_COMPARE` and `ETY_EXACT`. `p5encode` subtracts 65536 from a marked
whole value 32768..65535 before the value is written, by the value, not by
the type of the comparison (as task 7.6 of constant-fold-pass-values did
for `a=144.0`, `ETY_EXACT`). A value that is not whole (`36864.5`) and a
value outside 32768..65535 are not touched.

Decided by the user (2026-12-09, after the measurement): "Welchen Typen hat
denn "w"? Falls Word, würde ich das genauso betrachten wie `If w=36864`,
bzw. `If w=-28672`." So `If w=36864.0` (also `3.6864E4`, every element
form, every surrounding) behaves as `If w=36864` and `If w=-28672`: the
comparison is the Word/Long comparison with the sign-extended constant
(-28672), not a Float comparison. The comparison's type is decided in the
typing pass: `p5binpre` reads the operand types and the typing rule gives
a lone literal with a point beyond the Quick range (not exact in 16.16) the
class Float, which makes the comparison a Float comparison (and
`p5encode`'s early FFP branch writes the constant). The change is to this
decision: where one operand is a Word element and the other a constant
whose exact value (`p5qval`, a fraction with denominator 1) is a whole
number from 32768 to 65535, in `=` and `<>`, the pass treats the constant
as the marked whole constant (class whole, the Long comparison) before the
Float class is taken. That is a change of the typing of the comparison for
a whole-valued point constant beside a Word value in `=`/`<>` (and, in
D7, for a `Case`); the implementer names the exact place after reading
`p5binpre` and the point-literal path of `p5encode`. A Byte already behaves
so (`a=144.0`: the value is exact in 16.16, so `ETY_EXACT` compares it
exactly after the sign extension); only the beyond-Quick-range Word form
needs the typing change. Beside a Long, a Quick or a Float value nothing
changes, and neither does a point constant whose value is not whole or is
outside 32768..65535 stay as they are for `=`/`<>`/`Case` (a whole point value outside 32768..65535 is, in every comparison, its whole constant: `w<40000.0` is the Long comparison `w<40000`, see below).

The main requirement "A constant with a point is read by its operands"
said a constant with a point "SHALL never be whole" and is a Float where it
is not exact in 16.16 and no Quick is the other operand. The user does not
see an exception (2026-12-09): "Ich verstehe nicht, weshalb das eine
Ausnahme ist: Es wird als Bruch mit Nenner 1 gespeichert. Dies ist effektiv
eine Ganzzahl. Wenn also ein Vergleich (hier: `=`) auf der einen Seite ein
`Word` hat, warum dann die effektive Ganzzahl nicht als Word-Wert
verarbeiten, falls es in ein Word passt?" So the requirement is MODIFIED
(D5) and states the rule: beside a whole operand (Byte, Word, Long) in a
comparison, a constant with a point whose value is whole is the whole
constant of that value. "Comparisons compare the full value" is not
touched.

The reach (user, 2026-12-09, "Option 1, ABER: `>`, bzw, `<` ist ja nicht
sinnvoll bei z.B. einem Vergleich Word vs `36864.0`?"): comparisons only.
The coordinator's reading, shown to the user: `=`, `<>` and `Case` take the
bit pattern of a Byte or Word value (#1298, #978, #1302); `<`, `>`, `<=`,
`>=` stay mathematical with the whole value (`w<36864.0` is true for every
word, as `w<36864`: the sign-extended -28672 is less than 36864), compared
without a Float, so no word-width marking for them (the mark is for
`=`/`<>`/`Case` only). Out of scope: the other operations with a whole
operand (`l+36864.0` as a Long addition), an issue of its own (proposal).

A change of today's code that the ordering part makes: `w<40000.0` is a
Float comparison today (measurement `less_point`, code F; a constant beyond
the Quick range has the class Float), and so is `a<40000.0` and `l<100000.0`
beside a Byte or Long; they become Long comparisons of the whole value, so
executables change (and shrink: no FFP call). A whole value with a point
inside the Quick range (`w<100.0`) is the exact comparison (`ETY_EXACT`) of
the same value today; whether its code changes is for the implementer to
read in the pass; the prev list shows it. A whole value that does not fit a
Long (`l<3000000000.0`) stays as it is.

`Point: the typing of a whole-valued point constant beside a Word value is changed in the pass (p5binpre/p5encode's FFP branch); a missed form keeps the Float comparison — L2 Possible / I2 Medium / E2 Reasoned → Monitor (the test covers every element form and surrounding with the point form)`

### D4. Two tests: bug-orig for `=`/`<>`, a fixed test for `Case`

`tests/bug-orig/compiler/compiler-word-const-compare.test.bas`/`.toml`, a
test of the BASIC test model, form of `compiler-byte-const-compare`: the
`=`/`<>` cases of the measurement (the literal and named constant, folds,
points, the surroundings and element forms, the boundaries, the
interactions and the Long controls; the controls the original gets right
sit in the same cases, as #978's `eq_negative`). The draft is the
measurement worktree's file
`/tmp/claude-1000/s/413316941245/scratchpad/wcc1-wt/tests/bug-orig/compiler/compiler-word-const-compare.test.bas`
and `.toml` (task 1.1, not committed): task 1.3 cuts the `word_const_case`
case out of it (the `Case` cases belong to #1302; in the originals they
pass, so they cannot be declared as an original bug's deviations) and
commits it without `fixed-orig` (REPRODUCED in `ctest --preset bug-orig`),
with the originals' results declared as deviations of their cells, as
measured. The fix commit of #1298 adds `fixed-orig = 1298`.

The `Case` cases are a test of the port regression, not of the BASIC
bug-orig form: `tests/blitz2/select-case-const.test.bas`/`.toml` (the name
may be adapted), key `fixed = 1302` in its `ID.test.toml` (CLAUDE.md rule 4:
a fix of a bug that is not in the original; tests/README.md, "Fixed
tests"), no declared deviations: the originals match too, so the test
runs unchanged in the originals' cells (the matrix of
`select-case-exact`). Its cases are the Byte and Word `Case` rows of the
measurement (`Case $90`, `Case 200`, `Case #kb`, `Case $80+$10`, `Case
144.0`, `Case 255` before `Case -1` with `b=-1`, `Case $9000`, `Case 36864`,
`Case #kw`, `Case $8000+$1000`, `Case 36864.0`; the controls that stay
exact: `Case $FF90`, `Case 144.5`, `Case 36864.5`, `Case 65536`, and the
matches that held, `Case -112`, `Case -28672`, `Case 5`). The sources are
the draft's `word_const_case` and the probes
`/tmp/claude-1000/s/413316941245/scratchpad/wcc1-wt/wcc1-probe/byte-case.test.bas`/`.toml`
(also `case-range` and `case-list`, which show that `Case` has no range or
list form: not part of the test). Controls whose exact result the original
does not give (the originals match `Case $FF90`, `Case 144.5`) are in the
test as exact expectations: the originals' cells would then fail them, so
the implementer keeps those controls out of the cells that run the original
(`exclude` or a separate case run only on the port; tests/README.md) and
says how. `compiler-byte-const-compare` is not changed: it keeps the check
that #978 stays.

`Point: the controls whose result differs from the original sit in a test that also runs the original's cells — L2 Possible / I1 Low / E2 Reasoned → Plan (the implementer's choice, named)`

### D5. Spec: ADDED for Word `=`/`<>` and for `Case`, MODIFIED for Byte only where it names `Case`

Two ADDED requirements in `compiler/expression-types`: the Word rule for
`=` and `<>` (a point value by its value), and a requirement of its own for
`Case` (Byte and Word, the original's result for these constants, the
controls that stay exact). Two MODIFIED requirements: "A constant with a point is read by its
operands" (copied whole from the main spec, with the rule for a whole value
beside a whole operand in a comparison, and its scenarios), and "A whole constant from
128 to 255 compared with a Byte variable is the byte it stands for",
copied whole from the main spec, changed only where it names `Case`: the
requirement says the `Case` of a `Select` is a context that keeps the
constant (main spec: "Every other Byte context (`a.b=200`, arithmetic,
`Case`)"); it now refers to the `Case` requirement. The requirements
"Comparisons compare the full value" and "A constant expression is
computed like its variable form" are not modified: #978's exception stands
beside them the same way, without a MODIFIED delta.

`Point: no MODIFIED of the general requirements — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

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

### D7. `Case` of a `Select`, Word and Byte (#1302, a port regression)

The rule applies in `docase` (`tokens1.c`) / `eval.c` by the value: when the
Select's type is Byte (whole constant 128..255) or Word (32768..65535) and
the Case is one such whole constant (a literal, a named constant, a fold, a
whole value with a point; `p5caseok`, `p5caseq`: `p5qval` gives the exact
fraction), the Case is the byte or word it stands for, sign-extended like
the Select's value: the originals' result (each Case converted to the
Select's type). The place is the Case's own evaluation before
`selcasefits` decides: a Case marked by the rule is rewritten as its
sign-extended value, which `selcasefits` then holds exactly, so the
existing code compares it. The build side stays untouched (D2). The
implementer names the exact place. Every other constant stays exact
(#1238): `Case $FF90`, `Case 144.5`, `Case 36864.5`, `Case 65536`, a
Long/Quick/Float Case. `Case` has no range or list form (measured), so no
ordering question arises.

The `Case` of a point value beyond the Quick range is, as in D3, taken as
the whole constant by its value (the originals match `Case 36864.0`).

Effect on #1238's recorded results: `Select b : Case 255` with `b=-1` (test
`tests/blitz2/select-case-exact` case `byte_255`, expecting r=3 where
`Case 255` is followed by `Case -1`) now matches (r=1), as the originals do,
and the corpus program `tests/corpus/tests/t14_select` (`c.b=200 : Case
200`) prints `byte 200` instead of `byte -56` again. These are returns to
the original's result for these constants, so the #1238 row (line 154) and
the #978 row (line 86, "`Case`") of `docs/blitz2/deviations.md` are amended
(the deviation of #1238 stays for the other cases); the tests move in the
#1302 task.

`Point: the Case rule changes the #1238 test case byte_255 and the corpus program t14_select — L3 Likely / I2 Medium / E3 Proven (tests/blitz2/select-case-exact.test.bas:50-56, tests/corpus/tests/t14_select.bas:13-17) → Monitor (named in the report)`

## Risks / Trade-offs

- [An original behaves unlike the issue's expectation] -> measured (D1): only `Case`, answered.
- [The Word rule also catches a Byte value or a Long] -> the interaction
  cases of the test and the unchanged `compiler-byte-const-compare`.
- [An executable that holds such a comparison changes] -> intended; the
  list in `prev-intended/`, `PREV_NOTLARGER`, named in the commit message.
- [A program relied on `If w=$9000` never matching] -> the deviations row
  and the site entry name it (kind F; #978 was severity 5).
- [A program relied on `Select b : Case 255` with b=-1 not matching] ->
  that is #1238's result in the port; the originals match; the
  #1238 row is amended (D7).

## Questions for the user (Decide)

**Q1. The extent of the rule: answered, option C (2026-12-09), refined by
the answers after the measurement (2026-12-09).** Recorded in the round
`first-release`, decisions file, entries "#1289 fix A; #1298 extent leaning
to C" (with its follow-up) and "word-const-compare after the measurement:
Case a port regression; 36864.0 as 36864". The first: "Ich tendiere zu C.
Wieso gibt es bei `If w=36864.0` einen Float-Pfad? Ich dachte wir benutzen
Brüche? Wenn wir C für Word umsetzen, dann sollten wir das auch für Byte
machen." ("Ja, mach das"). The second: "#1302 = Port-Rückschritt, Byte und Word
(Recommended)" and "Welchen Typen hat denn \"w\"? Falls Word, würde ich das
genauso betrachten wie `If w=36864`, bzw. `If w=-28672`."

The rule: `=` and `<>` of a Word value with a whole constant 32768..65535
(#1298, an original bug), a whole value with a point by its value, also
beyond the Quick range (D3); the `Case` of a Byte or Word `Select` with
such constants as the originals have it (#1302, a port regression; D7).

Open questions: none for the plan; one to report (below, the spec conflict
of D3).

## Contradictions (rule 2, named, not resolved)

- Settled (2026-12-09): the user's decision for `36864.0` beside a Word (D3)
  against the main requirement "A constant with a point is read by its
  operands" ("SHALL never be whole"): that requirement is MODIFIED, the
  rule is general for comparisons (D3, D5), no exception.
- #1238's recorded fix (a `Case` compares the exact values; test case
  `byte_255`, corpus program `t14_select`) against the originals' result
  for 128..255 / 32768..65535, which the user wants back (#1302). The user's
  later, specific decision stands; the test case, the corpus expectation
  and the #1238 and #978 rows are amended in the #1302 task (D7).
- Otherwise none with a recorded decision.

## Findings of the implementation

- Task 2.2, the place of D3 (Plan): `p5cmpwhole` (`eval.c`), called in
  `p5end` before the tree is classed (`p5typewarn`), walks every
  comparison (`=`, `<>`, `<`, `>`, `<=`, `>=`) of the evaluation; where one
  operand is one Byte, Word or Long element (`ETN_VAR`) and the other a
  literal with a point (also under minus signs; not Pi) whose written
  decimal value (`dnum/dden`) is whole and fits a Long, `p5pointwhole`
  makes the literal the whole literal of that value (`point` cleared,
  `num/den` the written value). The classes and the typing then see
  `w=36864`, `w<40000`, `l=100000`: no Float class, no change in
  `exprtyping.c`. Only a literal: a fold with a point whose value is whole
  is already a whole comparison (measurement). "Beside a whole operand" is
  read as beside one element; `w+1<40000.0` keeps its Float comparison
  (the classes of an operation are not known before the classing; the
  general case is out of scope).
- The word mark is a flag of its own, `P5F_SIGNEXTW` (the free bit 1 of
  `p5node.flags`), set by `p5binpre` only for a constant whose value is
  32768..65535 (`p5wordconst`), so `p5constapply` drops the build's code
  only for those constants and every other Word comparison keeps its code.
- The originals refuse two forms the test first had: `l2=100000001.0`
  ("Numeric Over Flow") and `l<>1.0E5` ("Syntax Error"); the test uses
  neither.
- Tasks 3.1/3.2, the place of D7 (Plan): `selcasefits` (`eval.c`) takes a
  whole Case 128..255 under a Byte `Select` and 32768..65535 under a Word
  `Select`; `docase` then evaluates it again in the Select's type (the
  original's code, `selcomb`/`selcomw`), whose low byte or word is the
  value. A Case that is an operation of constants (`$80+$10`) was no
  `p5caseok` constant; `p5end` records its value after the classing
  (`p5casefold`) and `selcasefits` takes it only for these ranges, so
  every other folded Case keeps #1238's code. The controls that stay
  exact and that the originals match (`Case $FF90`, `Case 144.5`,
  `Case 36864.5`, `Case 65536`) are the port-only test
  `tests/blitz2/select-case-const-exact` (no `compiler=orig*` cell; D4);
  `select-case-const` (`fixed = 1302`) runs the port, 1.95 and 2.10.
