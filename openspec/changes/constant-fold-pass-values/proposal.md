# Proposal

## Why

A folded constant in blitz2 is computed by the typing pass by its classes
(`exprtyping.c`, `cls_val`; the variable form of spec
`compiler/expression-types`, "A constant expression gives the value of its
variable form"). Code in `eval.c` then recomputes many of these constants
the way the old build path would have (the build's types `p5today`, its
register fold `p5buildval` with `exprfold.c`, its FFP fold `p5ffpbuild`
through mathffp at compile time) and keeps that value instead
(`p5constkeep` and its helpers). The analysis of 2026-12-07 (decisions
repository, `tasks/build-value-analysis.md`) measured this "build-value
block": a dependency closure of 7,748 bytes of `blitz2-compiler` at
84b23c2a5, of which only about 1.2 KB decides the kept value; the rest also
serves "Division by Zero" of two constants, the folds of trees the pass
refuses, the value of an inline-assembler operand and constants whose exact
rational overflows. Its values contradict the spec requirement above in all
13 measured forms of a Float-class constant under a Quick, and its Float
folds call mathffp at compile time, so a program compiled on the host
(volamos' built-in mathffp) can differ from one compiled on an Amiga (side
finding 1 of the analysis).

The user wants the block removed entirely, as a change of its own after
`single-expression-emitter` (rounds/first-release/decisions.md):

- "The build-value analysis: issue, AROS FFP, the full removal"
  (2026-12-07): "Ich will eigentlich den alten 4,5-KB-Block vollständig
  raus haben. Was müsste dafür getan werden?"
- "Constant values: a 1-bit difference is acceptable" (2026-12-07): "Die
  Differenz von 1 Bit ist akzeptabel, vor allemim Nachkommabereich."
  (Rule: "larger differences asked separately".)
- "Constant values without the build-value block: both groups accepted;
  AROS comparison" (2026-12-07): "Ja, beide Gruppen sind ok. Zu 1: Ja, Zu
  2: Was ist der \"Build-Wert-Code\"?"
- "The build-value block's removal: planned as a change of its own"
  (2026-12-07): "Ja, lass es so planen. [...] Wäre es - solange das
  Constant Folding gemacht wird - es vielleicht sinnvoll, die Zahlen mit
  Nachkommastellen im Compiler als double-Werte zu behandeln und erst wenn
  die Konstante als Quick-Wert benötigt wird, dann die Konvertierung
  vorzunehmen?" (assessed in design.md, D2)
- "single-expression-emitter 5.4: constant Mod folding with shared code"
  (2026-12-07, said for the constant Mod case): "Ein Build gegen alte
  Original-acidlibs unterstützen wir, sollten aber keine 100%ige
  Kompatibilität zusichern. 3. Für die Stellen wo wir MOD mit Constant
  Folding nutzen können, sollte das Ergebnis mit dem Original
  übereinstimmen - mit kleinen Ausnahmen, die wir aber sowieso schon durch
  compilerlib haben." (The port's acidlibs are the reference; this change
  keeps that rule for the folds it touches.)

**Start:** after `single-expression-emitter` is merged to main and its
spec deltas are synced (it adds the requirement "A constant evaluation
keeps its values and errors" and the walks, `P5DEPTH` and `p5constresult`
this change works on). Its last state read for this plan: worktree commit
79d270711 (task 5.4 E2).

## What Changes

- **Values.** A folded constant takes the pass's value (the variable
  form) everywhere: the Quick reading of a Float-class constant
  (`p5constbuild`) and the kept build values (`p5constkeep`, `p5consteq`,
  `p5constsame`, `p5constlowered`, `p5constmodfrac`, `p5raised`, the
  literal reading `p5litbuild`) go. The values that move (analysis,
  sections 2 and 3): `tests/blitz2/const-fold` q1-q3 and f9,
  `compiler-quick-literal-wrap` `l_one_minus` (back to the originals'
  $80010000; `docs/blitz2/deviations.md`, the #1070 row), the CD sources
  CHECKBOARD.BB2 and LINE_TORUS1-6, the expression-matrix drivers; every
  difference to the originals becomes a declared deviation (kind B, the
  user's decision). Executables in a `PREV_INTENDED` list per task, none
  larger (`PREV_NOTLARGER`).
- **Float folds in the order of the classes, in FFP** (pending the user's
  choice, design D2 and D3): every operation of Float class is folded as
  its variable form computes it, one FFP operation after the other; this
  also folds the constants whose exact rational overflows (`0.001*0.001`,
  `0.1*0.1*0.1`, a literal from 2^60 on), which the pass cannot encode
  today. The user's `double` question and decimal-fraction proposal are
  assessed in design D2 (options D2d and D2f, not recommended), with a
  binary float in integer arithmetic (D2c).
- **FFP arithmetic built into the compiler in C** (pending the user's
  choice, design D4): add, subtract, multiply, divide, negate and the
  conversions bit-identical to the Kickstart ROM's mathffp, checked in the
  host tests against the ROM reference data of 2026-12-07 (45,023 results;
  decisions repository `tasks/ffp-rom-reference/`), instead of calling
  mathffp at compile time. A fold then gives the same value on the host and
  on an Amiga. AROS's mathffp is not an option (the tester's result of
  2026-12-07: further from the ROM than volamos' built-in one).
- **"Division by Zero" of two constants** from the pass's own tree
  (pending the user's choice, design D5): reported when the operator is
  built where the divisor's value does not depend on the classes of the
  rest of the expression, otherwise at the end of the evaluation.
- **Trees the pass refuses** (design D6): an inline-assembler operand's
  value by the classes (`p5constresult`'s refused branch); the folds of
  `p5foldbuild` go; a numeric tree the pass refuses for its depth is
  "Expression too Complex" (no source reaches it, shown by an inventory).
- **A lone `Pi`** in a constant evaluation (`#p=Pi`) from the pass's value
  of `Pi` (3, as today); `p5pifold` and `p5hasflt` go.
- **Removal:** `p5buildval`/`p5buildval1`, `p5foldchain`, `p5known`,
  `p5ffpbuild`, `p5pifold`, `p5hasflt`, `p5constbuild`, `p5litbuild`,
  `p5today`/`p5todaybin`, `p5constkeep`, `p5constsame`, `p5consteq`,
  `p5constlowered`, `p5constmodfrac`, `p5raised`, `p5foldbuild`, the
  build-value branches of `p5constresult` and `p5divzero`, the mathffp
  table `p5mathffp`, and `exprfold.c`'s register fold (`exprfold_reg`,
  `exprfold_binop`, `exprfold_conv`, `exprfold_value`, `exprfold_divzero`
  as far as nothing else uses them). Size target: about -5 to -6 KB net
  for `blitz2-compiler` (analysis section 4, low confidence), measured per
  slice.

Not in scope: #1289 (the run-time quotient below a Float top, side finding
2 of the analysis; its own issue); a Float value in a constant evaluation
(the extension #1286: a constant evaluation stays whole numbers only);
volamos' built-in mathffp (outside this repository); the run-time code of
any operation; `cmpconst`/`ownleft` and D7 of `single-expression-emitter`
(round entry "single-expression-emitter 5.4: option A, then
cmpconst/ownleft with a stop rule"); AB3 mode (suspended: the code paths
stay compiled, no AB3 tests run); acidlibs, deflibs and the files TED
writes (never differ).

No original bug is fixed here (rule 4 does not apply): the values move to
the port's own variable form; where they leave the originals' values they
are declared deviations of kind B, where they return to them
(`l_one_minus`) a deviation row shrinks. A bug-orig test that turns FIXED
or REGRESSED stops the task.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: the requirement "A constant expression
  gives the value of its variable form" gets the scenarios of the Float
  class and of a Float-class constant under a Quick; new requirements: a
  Float fold does not depend on the mathffp the compiler runs with, and a
  constant whose exact value the pass cannot hold is still folded.
- `compiler/expression-limits`: the requirement "The first of two errors
  is reported" names the one case in which "Division by Zero" of two
  constants is reported at the end of the expression.

## Impact

- Code: `programs/blitz2/src/eval.c` (the `p5*` functions above,
  `binopbuild`'s call of `p5divzero`, `p5end`, `p5constapply`,
  `p5encode`), `exprfold.c`/`exprfold.h` (the register fold goes; the
  FFP table stays with the C routines), `exprtyping.c` (the Float-class
  fold in FFP), a new C FFP module for the 68000 (in `shared/` or
  `programs/blitz2/src/`, design D4), `tools/lib/exprmatrix/model.c`
  (`em_ffp_*` on the same module or checked against it).
- Tests: `tests/blitz2/const-fold`, `const-eval`, `const-eval-errors`,
  `tests/bug-orig/compiler/compiler-quick-literal-wrap`, `expr-div0-notree`,
  the expression-matrix tests, new value and error tests (tasks 1.1, 1.2),
  a host test of the C FFP against the ROM reference data
  (`tests/data/`, task 1.4), `corpus_cd` / `corpus_cd_prev`.
- Results (rule 3): executables with a changed folded constant (analysis:
  7 of 496 compiling CD sources, about 8 to 30 test executables; all the
  same size or smaller), each task's list in
  `openspec/changes/constant-fold-pass-values/prev-intended/`.
- Docs: `docs/blitz2/deviations.md` (the #1070 row; kind B rows),
  `docs/blitz2/expression-types.md` ("Constant expressions"),
  `docs/blitz2/expression-tree.md`, `docs/structure.md` if a file comes or
  goes, `tests/README.md`; the website's expressions page if it shows a
  changed value (`ctest --preset site`).
- Open changes editing the same files: `single-expression-emitter`
  (predecessor, merged first) and `compiler-function-optimizer`
  (`eval.c`, `afunction` only; design D9).
