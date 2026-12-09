# Proposal

## Why

Issue #1298: a Word value compared with `=` or `<>` with a whole constant
from 32768 to 65535 never matches, although the Word holds exactly the bits
the constant is written with:

```
w.w=$9000
If w=$9000 Then NPrint "ok" Else NPrint "fail"   ; expected from the code: "fail"
If w=-28672 Then NPrint "ok"                      ; matches
```

The constant does not fit a signed Word and is a Long ($00009000); the Word
is sign-extended to a Long ($FFFF9000); the two never meet. It is the Word
counterpart of #978 (a Byte value and a constant from 128 to 255), which the
port fixed (`docs/blitz2/deviations.md`, the #978 row; spec
`compiler/expression-types`, requirement "A whole constant from 128 to 255
compared with a Byte variable is the byte it stands for"). The behaviour is
expected from the code; it is not yet measured on the originals.

Decided by the user (round `first-release`, decisions file of the round):

- 2026-12-08, entry "#978's width: measured in 7.6": "ok. Und wenn
  `If b=$90` funktioniert, sollten wir dann nicht auch `If w=$9000`
  ermöglichen? Das wäre dann aber ein eigenes Issue und eine eigene
  Change." Follow-up: "ja" to the issue (#1298).
- 2026-12-09, entry "After constant-fold-pass-values: analyses and fixes of
  its issues", follow-up: "Ja, ich meinte #1298 statt #1293"; to the
  question whether #1298 gets an OpenSpec change or a plain fix:
  "Eigener OpenSpec-Change". #1298 is implemented now.

The extent of the rule was open (design.md, question Q1) and is answered
(2026-12-09, entry "#1289 fix A; #1298 extent leaning to C" with its
follow-up): option C, the rule covers `=`, `<>` and `Case` of `Select`,
for Word (#1298) and for Byte (an extension of #978's fix), including
whole values written with a point also beyond the Quick range. Today
`Select a : Case $90` with `a.b=$90` matches neither in the port nor in the
originals (the #978 width analysis of 2026-12-09).

## What Changes

- **Measurement first (task 1, a decision point).** The port, blitz2 1.95
  and blitz2 2.10 on the emulator: `=` and `<>`, both operand orders, a
  literal, a named constant, a fold (`$8000+$1000`), a whole value written
  with a point (`36864.0`), each Word element form (variable, array
  element, NewType field, function value, `Peek.w`), in every surrounding
  #978's measurement used (an `If`, `While`/`Until`, an assignment to a
  Word, Long, Quick or Float, a parameter), `Select`/`Case`, the ordering
  comparisons; the interactions with #978 (a Byte value compared with
  32768..65535, a Word value compared with 128..255); a Long compared with
  2147483648..4294967295 (`l.l=$90000000 : If l=$90000000`). If an original
  does something other than the issue expects (a match, a refusal, a
  difference between 1.95 and 2.10, a Long that fails), the change stops
  for a decision.
- **The fix.** In an equality comparison (`=`, `<>`) of one Word value (a
  variable, array element, field, function value or `Peek.w`; not `w+0` or
  `-w`) and one whole constant from 32768 to 65535 (a literal, a named
  constant, the value of a constant expression, a whole value written with
  a point, also beyond the Quick range: the rule applies by the value, so
  `w=36864.0` is the Word/Long comparison with the sign-extended constant,
  not a Float comparison), the constant is the word it stands for, sign-extended like the
  Word ($9000 -> $FFFF9000). The ordering comparisons stay mathematical
  (`w<40000` is true for every Word); every other Word context
  (assignment, arithmetic) keeps the constant. The same rule holds for the
  `Case` of a Word `Select` (`Case $9000` with `w=$9000`; `docase`,
  `selcasefits`, design D7). A fixed original
  bug, kind F, `Fixes #1298`.
- **The Byte `Case` extension of #978** (a task of its own, with its own
  cases in `compiler-byte-const-compare`): `Select a : Case $90` with
  `a.b=$90` matches (a literal, named constant, fold or whole value with a
  point from 128 to 255). It changes `Select b : Case 255` with `b=-1`,
  which #1238 made not match (test `select-case-exact`, case `byte_255`),
  and the corpus program `t14_select` (`byte 200` again); the user's
  decision C includes it. The #978 row of `docs/blitz2/deviations.md`, the
  #1238 row and the spec requirement for Byte are amended.
- **Unchanged:** #978's rule for a Byte compared with $FF90, which still
  never matches (the constant 65424 is no byte value); the ordering
  comparisons, also in a `Case` range if the syntax has one (design D7); a Long compared with a constant from 2147483648 to
  4294967295 (already its bit pattern: requirement "A whole literal that
  does not fit a Long is refused").
- **Docs:** `docs/blitz2/deviations.md` (a kind-F row #1298),
  `docs/blitz2/expression-types.md` (a section beside #978's),
  `docs/blitz2/expression-tree.md`, the expression-type tables
  (`tools/lib/exprtype_tables`, the generated
  `docs/blitz2/expression-type-tables.md`), the function heads of the
  changed functions. The website entry and the overview row are the
  coordinator's (the change drafts them).

### Not in scope

- The build side's constant code (`constemit` in `libcall.c`,
  `byteconst`/`binopbuild` in `eval.c`, `exprtype_binop`'s `byteext`):
  #1301 (probably dead branches, analysed in parallel). This change does
  not touch it and does not depend on it (design D2).
- A Byte value compared with 32768..65535, a Word value compared with a
  constant beyond 65535 or below -32768: unchanged, mathematical.
- Arithmetic and assignments with such a constant: unchanged (as #978's
  Byte contexts).
- A Long, a Quick or a Float value: no change (a Long only measured).
- AB3 mode (suspended).

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: a requirement beside #978's: a whole
  constant from 32768 to 65535 compared with a Word value (`=`, `<>`,
  `Case`) is the word it stands for; #978's requirement for Byte is
  modified: `Case` joins the rule.

## Impact

- Code: `programs/blitz2/src/tokens1.c` (`docase`) and
  `programs/blitz2/src/eval.c` (`selcasefits`, `selwidecase`; the typing pass: `p5binpre`,
  `p5encode`, `p5constapply`; the flag beside `P5F_SIGNEXT`), the
  expression-type tables tool `tools/lib/exprtype_tables/` (rules and page
  text).
- Tests: a new bug-orig test of the BASIC test model,
  `tests/bug-orig/compiler/compiler-word-const-compare.test.bas`/`.toml`
  (REPRODUCED before the fix, `fixed-orig = 1298` after it);
  `compiler-byte-const-compare` keeps its cases (the check that #978
  stays) and gets new `Select`/`Case` cases (`fixed-orig = 978` stays);
  `tests/blitz2/select-case-exact` (case `byte_255`) and the corpus program
  `t14_select` change.
- Results that change (rule 3): the executables of sources that contain
  such a comparison (a constant from 32768 to 65535 compared with a single
  Word value with `=` or `<>`); listed in
  `openspec/changes/word-const-compare/prev-intended/` and named in the
  commit message. Such an executable does not grow (the same
  instructions with another immediate; checked with `PREV_NOTLARGER`). No library, `acidlibs`, `deflibs` or TED file changes.
- Runtime cost: none (D-056): the same instructions with another
  immediate.
- Overlaps: `eval.c` with the parallel work on #1300, #1299, #1289 and
  #1301 and with the open change `compiler-function-optimizer`
  (`afunction`); `docs/blitz2/deviations.md` with the paused change
  `ab3-mode-g5` (the #940 row). Design D6.
