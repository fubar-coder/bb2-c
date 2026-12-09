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
- "constant-fold-pass-values: questions (a), (b), (d)" (2026-12-07): (a)
  "A1 sofort, wenn sicher (Recommended)"; (b) "Ich glaube nicht, dass das
  ein Problem ist. Ich würde das so lassen, wie es ist und nur für
  Host-Tests FFP in C nachprogrammiert haben wollen. Der Grund, warum ich
  glaube, dass es ein non-Issue ist, ist, dass der Compiler selbst ja
  korrekt arbeitet und nur die Library das Problem ist und der Compiler im
  Normalfall im Emulator genutzt wird. Für unsere Tests würde ich
  empfehlen FFP in C als eigene .library an volamos zu übergeben, falls
  wir wirklich exakt das ROM-Verhalten benötigen."; (d) "D2f Dezimalbrüche
  (dein Vorschlag)".
- "D2f: why decimal fractions; what is not acceptable" (2026-12-07), the
  reason for D2f: "Ich glaube, dass die D2f-Brüche sinnvoller sind, weil
  jeder weiss, dass Operationen auf Zahlentypen mit Nachkommastellen
  zwangsläufig ungenau sind. Mit Binärzahlen hat man ein Problem mit
  n+=0.2 und mit Dezimalzahlen ein Problem mit n+=1/3. Das gehört einfach
  dazu und deshalb ist diese Abweichung akzeptabel. Was nicht akzeptabel
  ist, ist wenn `-1.3*l` unter einem long zu `-1*l` wird."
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

- **Values.** A folded constant takes the pass's value everywhere: the
  Quick reading of a Float-class constant (`p5constbuild`) and the kept
  build values (`p5constkeep`, `p5consteq`, `p5constsame`,
  `p5constlowered`, `p5constmodfrac`, `p5raised`, the literal reading
  `p5litbuild`) go. Every difference to the originals becomes a declared
  deviation (kind B, the user's decision). Executables in a
  `PREV_INTENDED` list per task, none larger (`PREV_NOTLARGER`).
- **Float-class folds with decimal fractions** (answer (d), D2f; design
  D2): a constant with a point inside a constant expression of Float class
  is its exact written decimal value n/10^k; the expression is computed
  exactly and converted once at its destination (to a Float the nearest
  Float, to a Quick cut towards zero to 1/65536, to a whole number cut
  towards zero). A lone constant keeps its reading (#1239's FFP value as a
  Float, #1250's digits as a Quick). Where the exact value cannot be held
  (10^k denominators beyond 64 bits: `1E-6*1E-6*1E-6*1E-6`), the expression is folded
  in FFP one operation after the other in the order of the classes, by
  mathffp at compile time (the fallback, the variable form). Declared
  consequences: a fold can differ from its variable form in the last bit
  (`f=0.1*3*10` is 3.0), `f=1.3+0` is the nearest Float of 1.3 while
  `f=1.3` keeps its FFP value, and a folded comparison (`If 0.1*3=0.3`)
  can decide differently from its variable form. A constant with a point
  is never cut to a whole number before its operation, also in a fold
  (the user's guard: `-1.3*l` under a Long is not `-1*l`).
- **The values that move** (design D2.4): `tests/blitz2/const-fold` f8
  ($C0000142 -> $C0000042), f9 ($AAAAAB40 -> $AAAA0040) and q1 ($4CCB ->
  $4CCC); the analysis' Float-class forms under a Quick (`q=0.7*10` 7
  instead of 6.99997, `q=100.3*2` $C89999); the CD sources CHECKBOARD.BB2
  and LINE_TORUS1-6; the expression-matrix drivers. Unchanged:
  `q=30000.3+0` ($75304CCC, #1250's value), `q=1-32767.9999` ($80010007:
  `const-fold` q2/q3 and `compiler-quick-literal-wrap` `l_one_minus` keep
  their values, deviations and the #1070 row of
  `docs/blitz2/deviations.md`).
- **The conversion at the destination in integers** (design D2.5, open
  question (e)): an exact rational to the nearest Float in 64-bit integers
  by `SPFlt`'s rule, as #1239's literal reader does, instead of
  `SPFlt`/`SPDiv` through mathffp (up to three roundings). With it the
  compiler calls mathffp only in the fallback.
- **mathffp stays in the compiler; an FFP in C for the tests** (answer
  (b), design D4): the compiler keeps calling mathffp where it computes in
  FFP. For the tests: an FFP in C (`tools/lib/ffp/`), bit-identical to the
  Kickstart ROM's mathffp on the ROM reference data of 2026-12-07 (45,023
  results; decisions repository `tasks/ffp-rom-reference/`, derived into
  `tests/data/`), used by the expression-matrix host model; the same
  source built for the 68000 as the port's own `mathffp.library`
  (`tools/mathffplib/`), which every host compile under volamos loads with
  `--libs-dir`, so a host compile gives the emulator's executable and a
  task's `PREV_INTENDED` list does not depend on whether volamos is
  installed.
- **"Division by Zero" of two constants** from the pass's own tree
  (answer (a), A1; design D5): reported when the operator is built where
  the divisor's value does not depend on the classes of the rest of the
  expression, otherwise at the end of the evaluation; a divisor the fold
  computes as 0 is an error in every type, a Float-class divisor that is
  0 exactly but not in FFP (`1/(0.1*3*10-3)`) too, which the originals
  compile (a declared deviation, the user's answer of 2026-12-07).
- **Trees the pass refuses** (design D6): an inline-assembler operand's
  value by the classes (`p5constresult`'s refused branch); the folds of
  `p5foldbuild` go; a numeric tree the pass refuses for its depth is
  "Expression too Complex" (no source reaches it, shown by an inventory).
- **A lone `Pi`** in a constant evaluation (`#p=Pi`) from the pass's value
  of `Pi` (3, as today); `p5pifold` and `p5hasflt` go.
- **Slice 5, the fold exceptions** (design D11, tasks 7.x; the user's
  answers of 2026-12-08, inventory `reports/fold-exceptions.md`): a shift
  of a constant with a point is folded like a Quick variable
  (`shifts_point`/`p5shpoint` go; `x.f=1/(0.5 LSL 1 - 1)` is "Division by
  Zero"); #978's rule for a folded value (`If a=$80+$10`); a constant with
  a point as a shift count or an operand of `AND`, `OR`, `EOR`, `NOT` is a
  Quick variable of its value, with the new warning `constfrac` where a
  fraction is cut (replaces the refusals of the round tree for
  constants); every Float literal is its nearest FFP value (`f=1.3` equals
  `f=1.3+0`, after a measurement of the executables it changes, task 7.1);
  the requirement's wording "by the rounding of a written value to the
  variable's type".
- **Removal:** `p5buildval`/`p5buildval1`, `p5foldchain`, `p5known`,
  `p5ffpbuild` (its FFP walk becomes the fallback on the pass's tree),
  `p5pifold`, `p5hasflt`, `p5constbuild`, `p5litbuild`,
  `p5today`/`p5todaybin`, `p5constkeep`, `p5constsame`, `p5consteq`,
  `p5constlowered`, `p5constmodfrac`, `p5raised`, `p5foldbuild`, the
  build-value branches of `p5constresult` and `p5divzero`, and
  `exprfold.c`'s register fold (`exprfold_reg`, `exprfold_binop`,
  `exprfold_conv`, `exprfold_value`, `exprfold_divzero` as far as nothing
  else uses them). The mathffp table `p5mathffp` stays (the fallback).
  Size target: about -5.5 to -6.5 KB net for `blitz2-compiler` (design,
  "Size"; low confidence), measured per slice.

Not in scope: #1289 (the run-time quotient below a Float top, side finding
2 of the analysis; its own issue); a Float value in a constant evaluation
(the extension #1286: a constant evaluation stays whole numbers only);
volamos' built-in mathffp (outside this repository); an FFP in C inside
the compiler (answer (b)); the reading of a lone literal as a Quick (#1250; its Float reading is slice 5);
the release build's compile of `defaultdbug` under volamos
(`first-release`); the run-time code of any operation;
`cmpconst`/`ownleft` and D7 of `single-expression-emitter` (round entry
"single-expression-emitter 5.4: option A, then cmpconst/ownleft with a stop
rule"); AB3 mode (suspended: the code paths stay compiled, no AB3 tests
run); acidlibs, deflibs and the files TED writes (never differ).

No original bug is fixed here (rule 4 does not apply): the values move to
the port's own rules; where they leave the originals' values they are
declared deviations of kind B. A bug-orig test that turns FIXED or
REGRESSED stops the task.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: "A constant expression gives the value of
  its variable form" names Float class as its exception; "Only the Float
  reading of a constant takes its FFP value" names the fold; new
  requirements: a Float-class constant expression is computed with the
  written decimal values (D2f, its declared consequences as scenarios), a
  constant with a point is never cut to a whole number before its
  operation (the user's guard), and a constant beyond the exact arithmetic
  is still folded (the fallback).
- `compiler/expression-limits`: the requirement "The first of two errors
  is reported" names the one case in which "Division by Zero" of two
  constants is reported at the end of the expression; a point divisor that
  is 0 in Float keeps its error.
- `compiler/warnings`: new requirement for the warning `constfrac`; the
  list of the type warnings not shown in the editor names it (slice 5).
- `compiler/expression-types` (slice 5 too): "A shift count is a whole
  number", "A shift keeps the type of its left operand", "Bit operators
  take the whole part of a fraction", "A number with a point or an
  exponent is read up to the range of a Float" modified; new: #978's rule
  for a whole constant and a folded value.
- `testing/host-compile`: new requirement: a host compile uses the port's
  mathffp.library.

## Impact

- Code: `programs/blitz2/src/eval.c` (the `p5*` functions above,
  `binopbuild`'s call of `p5divzero`, `p5end`, `p5constapply`,
  `p5encode`), `exprfold.c`/`exprfold.h` (the register fold goes),
  `exprtyping.c` (the decimal value of a literal in the classes, the
  cross-reduction, the fallback), `exprarith.c` (the rational to FFP
  conversion), `libcall.c` (the literal node keeps its digits and decimal
  exponent), `tools/lib/ffp/` (new, the C FFP), `tools/mathffplib/` (new,
  the 68000 library), `tools/lib/volamos/volamos.c` (`--libs-dir`),
  `tools/lib/exprmatrix/model.c` (`em_ffp_*` on the C FFP, the decimal
  reading of a folded cell).
- Tests: `tests/blitz2/const-fold`, `const-eval`, `const-eval-errors`,
  `expr-tsr-const-point`, `expr-div0-notree`, the expression-matrix tests,
  new value and error tests (tasks 1.1, 1.2, with the guard cases of
  `-1.3*l`), the host test of the C FFP against the ROM reference data
  (`tests/data/`), the converter's and the volamos library's host tests,
  `corpus_cd` / `corpus_cd_prev`.
- Results (rule 3): executables with a changed folded constant (analysis:
  7 of 496 compiling CD sources, about 8 to 30 test executables; all the
  same size or smaller), each task's list in
  `openspec/changes/constant-fold-pass-values/prev-intended/`.
- Docs: `docs/blitz2/deviations.md` (kind-B rows: the decimal folds, the
  folded comparison), `docs/blitz2/expression-types.md` ("Constant
  expressions"), `docs/blitz2/expression-tree.md`, `docs/structure.md`
  (the new tools, a file that comes or goes), `tests/README.md` (the
  reference data, the port's mathffp.library in "Compiles on the host");
  the website's expressions page if it shows a changed value (`ctest
  --preset site`).
- Open changes editing the same files: `single-expression-emitter`
  (predecessor, merged first), `compiler-function-optimizer` (`eval.c`,
  `afunction` only) and `first-release` (no common file; its build compile
  under volamos; design D9).
