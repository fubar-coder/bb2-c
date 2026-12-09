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
compared with a Byte variable is the byte it stands for"). Measured on the port and on blitz2 1.95 and 2.10
(`reports/measurement.md`): all three fail every `=`/`<>` form alike.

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
follow-up): the rule covers `=`, `<>` and `Case` of `Select`, for Word and
Byte, including whole values written with a point. Task 1's measurement
(`reports/measurement.md`) and the user's answers after it (2026-12-09,
entry "word-const-compare after the measurement: Case a port regression;
36864.0 as 36864") changed two points:

- **`Case` is a port regression, not an original bug.** Blitz 1.95 and 2.10
  match `Select a : Case $90` (a.b=$90) and `Select w : Case $9000`
  (w.w=$9000): each `Case` is converted to the Select's type
  (`bakeval`, `selcomb`/`selcomw`, blitz2.s:13023-13026, :13130-13165).
  The fix of #1238 (each `Case` compared exactly in the wider type) broke
  it for the constants 128..255 (Byte) and 32768..65535 (Word). The user:
  "#1302 = Port-Rückschritt, Byte und Word (Recommended)"; #1302 is
  labelled bug-port. The earlier statement of this change, that `Case`
  matches neither in the port nor in the originals, was wrong; the #1238
  row of `docs/blitz2/deviations.md` is right.
- **#1298 is an original bug for `=` and `<>` only**: the port, 1.95 and
  2.10 fail every form the same way (the measurement), the Long controls
  pass.
- **A whole value written with a point.** The user, asked whether
  `If w=36864.0` is a Float comparison with -28672.0 or a comparison by
  value: "Welchen Typen hat denn "w"? Falls Word, würde ich das genauso
  betrachten wie `If w=36864`, bzw. `If w=-28672`." So `If w=36864.0`
  behaves as `If w=36864` and as `If w=-28672`.
- **The rule, not an exception (2026-12-09, entry "word-const-compare: a
  whole value with a point is a whole value; #1302 no site row").** The
  last revision named a conflict with the main requirement "A constant with
  a point is read by its operands" ("SHALL never be whole"). The user:
  "Ich verstehe nicht, weshalb das eine Ausnahme ist: Es wird als Bruch mit
  Nenner 1 gespeichert. Dies ist effektiv eine Ganzzahl. Wenn also ein
  Vergleich (hier: `=`) auf der einen Seite ein `Word` hat, warum dann die
  effektive Ganzzahl nicht als Word-Wert verarbeiten, falls es in ein Word
  passt?" So that requirement is MODIFIED: beside a whole operand in a
  comparison, a constant with a point whose value is whole is the whole
  constant of that value.
- **The reach (entry "A whole value with a point in comparisons; the Bit*
  fixes").** "Option 1, ABER: `>`, bzw, `<` ist ja nicht sinnvoll bei z.B.
  einem Vergleich Word vs `36864.0`?" Comparisons only (beside a Byte, Word
  or Long value); the general case is out of scope (below). Read (the
  coordinator's reading, shown to the user): only `=`, `<>` and `Case` take
  the bit pattern of a Byte or Word value; `<`, `>`, `<=` and `>=` stay
  mathematical with the whole value (`w<36864.0` is true for every word, as
  `w<36864`), compared without a Float.

## What Changes

- **Measurement first (task 1, done: its stop was answered 2026-12-09).** The port, blitz2 1.95
  and blitz2 2.10 on the emulator: `=` and `<>`, both operand orders, a
  literal, a named constant, a fold (`$8000+$1000`), a whole value written
  with a point (`36864.0`), each Word element form (variable, array
  element, NewType field, function value, `Peek.w`), in every surrounding
  #978's measurement used (an `If`, `While`/`Until`, an assignment to a
  Word, Long, Quick or Float, a parameter), `Select`/`Case`, the ordering
  comparisons; the interactions with #978 (a Byte value compared with
  32768..65535, a Word value compared with 128..255); a Long compared with
  2147483648..4294967295 (`l.l=$90000000 : If l=$90000000`). The originals matched `Case`
  and the point form was a Float comparison: the change stopped and the
  user's answers (above) are folded in.
- **The fix of #1298 (`=` and `<>`).** In an equality comparison of one
  Word value (a variable, array element, field, function value or
  `Peek.w`; not `w+0` or `-w`) and one whole constant from 32768 to 65535
  (a literal, a named constant, the value of a constant expression, a
  whole value written with a point, also beyond the Quick range), the
  constant is the word it stands for, sign-extended like the Word ($9000
  -> $FFFF9000). A whole value with a point is compared as the whole
  constant, by its value: `w=36864.0` is `w=36864` is `w=-28672`, not a
  Float comparison (user, above); this changes the comparison's typing for
  a whole-valued point constant beside a Word value (design D3; for a Byte
  `a=144.0` already works, since task 7.6 of `constant-fold-pass-values`,
  via `ETY_EXACT`). The ordering comparisons stay mathematical
  (`w<40000` is true for every Word) and a whole value with a point beside
  a Byte, Word or Long value in them is compared as the whole constant too,
  without a Float (`w<40000.0` is a Long comparison like `w<40000`; today a
  Float comparison, measurement `less_point`: this changes executables,
  also beside a Byte or Long, wherever the constant is beyond the Quick
  range or the typing takes the Float class); every other Word context
  (assignment, arithmetic) keeps the constant. A fixed original bug, kind
  F, `Fixes #1298`.
- **The fix of #1302 (`Case`, Byte and Word)**, a task and a commit of its
  own: a `Case` of a Byte `Select` with a whole constant 128..255 and of a
  Word `Select` with a whole constant 32768..65535 (literal, named
  constant, fold, whole value with a point) is the byte or word it stands
  for: it matches as in the originals. Every other case of #1238 stays
  exact (`Case $FF90` under a Byte, `Case 144.5`, `Case 36864.5`,
  `Case 65536` do not match; the originals match them, #1238's original
  bug stays fixed). It changes `Select b : Case 255` with `b=-1` (test
  `select-case-exact`, case `byte_255`) and the corpus program `t14_select`
  (`byte 200` again), which #1238's fix had changed. The fix of a port bug:
  test key `fixed = 1302`, no declared deviations (the originals match
  too), `Fixes #1302`, `Refs #1238`; the #978 and #1238 rows of
  `docs/blitz2/deviations.md` and the spec requirement for Byte are amended
  where they name `Case` (they now describe a return to the original's
  result for these constants, not a deviation).
- **Unchanged:** #978's rule for a Byte compared with $FF90, which still
  never matches (the constant 65424 is no byte value); the ordering
  comparisons (`Case` has no range or list form: measurement); a Long compared with a constant from 2147483648 to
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
- **The general case**: a whole value with a point beside a whole operand
  in every operation (`l+36864.0` as a Long addition, `l*2.0`, a shift, a
  parameter). The user chose comparisons only ("Option 1"); the general
  case is an issue of its own, not part of this change.
- A Quick or a Float value: no change. A Long: only the comparisons (a
  whole value with a point is its whole constant, as above).
- AB3 mode (suspended).

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: MODIFIED "A constant with a point is read by
  its operands": a constant with a point whose value is whole is, beside a
  whole operand in a comparison, the whole constant of that value; a
  requirement beside #978's: a whole
  constant from 32768 to 65535 compared with a Word value (`=`, `<>`) is
  the word it stands for, a whole value with a point by its value; a
  requirement of its own for `Case` (Byte and Word: the original's result
  for these constants); #978's requirement for Byte is modified only where
  it names `Case`.

## Impact

- Code: `programs/blitz2/src/eval.c` (the typing pass: `p5binpre`,
  `p5encode`, `p5constapply`, the type of the comparison for a whole value
  with a point; the flag beside `P5F_SIGNEXT`; for `Case`: `selcasefits`,
  `selwidecase`), `programs/blitz2/src/tokens1.c` (`docase`), the
  expression-type tables tool `tools/lib/exprtype_tables/` (rules and page
  text).
- Tests: a new bug-orig test of the BASIC test model,
  `tests/bug-orig/compiler/compiler-word-const-compare.test.bas`/`.toml`
  (the `=`/`<>` cases and the controls only; REPRODUCED before the fix,
  `fixed-orig = 1298` after it); a new test of the port regression
  (`tests/blitz2/select-case-const`, `fixed = 1302`, no deviations) with the
  Byte and Word `Case` cases; `compiler-byte-const-compare` is not
  changed; `tests/blitz2/select-case-exact` (case `byte_255`) and the
  corpus program `t14_select` change.
- Results that change (rule 3): the executables of sources that contain
  such a comparison (a constant from 32768 to 65535 compared with a single
  Word value with `=` or `<>`; a `Case` of 128..255 under a Byte or
  32768..65535 under a Word `Select`); listed in
  `openspec/changes/word-const-compare/prev-intended/` and named in the
  commit message. Such an executable does not grow (the same
  instructions with another immediate; checked with `PREV_NOTLARGER`). No library, `acidlibs`, `deflibs` or TED file changes.
- Runtime cost: none (D-056): the same instructions with another
  immediate.
- Overlaps: `eval.c` with the parallel work on #1300, #1299, #1289 and
  #1301 and with the open change `compiler-function-optimizer`
  (`afunction`); `docs/blitz2/deviations.md` with the paused change
  `ab3-mode-g5` (the #940 row). Design D6.
