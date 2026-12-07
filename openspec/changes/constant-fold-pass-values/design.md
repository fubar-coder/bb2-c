# Design

## Context

State this design reads (the `single-expression-emitter` worktree at
79d270711, task 5.4 E2; line numbers are that commit's
`programs/blitz2/src/eval.c` unless another file is named; they move when
the predecessor is merged):

- The typing pass (`exprtyping.c`, the `p5*` functions of `eval.c`)
  writes every numeric expression. It computes a constant subtree's value
  by its classes as an exact rational (`struct rq`, `rq_make`
  exprtyping.c:48, `rq_op` :74; `p5qval`), and writes it at its consumer
  (`p5constapply` 8530, `p5encode` 6141; a Float by rounding the exact
  rational once). A Float literal's exact value is its FFP number
  (`p5ffpq` 5312: num/den with a power-of-two denominator); from 2^60 on
  or below 2^-60, or after an operation whose cross products leave 64 bits
  (`0.1*0.1*0.1`: denominator 2^81), the value is "not known".
- The build-value block (analysis `tasks/build-value-analysis.md`, section
  1): `p5today`/`p5todaybin` (5591, 5629: the old build's type per node),
  `p5buildval`/`p5buildval1` (5692, 5707) with `exprfold.c`'s register
  fold, `p5ffpbuild` (5842: FFP in the build's order through mathffp,
  `p5mathffp` 5830), `p5pifold`/`p5hasflt` (5902, 5798), `p5constbuild`
  (8307), `p5litbuild` (8221), and the decision `p5constkeep` (8519) with
  `p5constsame`, `p5consteq`, `p5constmodfrac`, `p5raised`,
  `p5constlowered` (5912-6030). Further users: `p5divzero` (8421, from
  `binopbuild` at 1712), `p5foldbuild`/`p5foldchain` (8387, 8362, from
  `p5end` 9243 for a refused tree), `p5constresult` (8466, its refused
  branch 8480).
- After 5.2 a chain of any length is the pass's (`P5DEPTH` 64 bounds only
  the nesting of right operands; 65 brackets are "Precedence Stack
  Overflow"); after 5.4 E2 the build writes the operators of strings only
  (a numeric operator in `operate` is an internal error, not reached over
  the prev set). The pass refuses: an operand of the inline assembler
  (`constmode`), a string expression, a tree deeper than `P5DEPTH`.
- mathffp: the tester's comparison of 2026-12-07
  (`tasks/ffp-rom-reference/README.md`): volamos' built-in mathffp differs
  from the Kickstart ROM's (SPMul 202, SPDiv 287, SPAdd 2,105, SPSub 2,843
  of 39,166 pairs), AROS's 41.1 more (SPMul 19,827 of 39,400: it
  truncates where the ROM rounds). The ROM's results of 45,023 calls on
  400 operands are reference data.
- The host model `tools/lib/exprmatrix/model.c` has an FFP in C (`ffp_add`
  301, `ffp_mul` 350, `ffp_div` 362, `ffp_flt`, `ffp_fix`; `em_ffp_*`
  377-381), but uses `__int128`: compiled for the 68000 it fails
  ("'__int128' is not supported on this target", measured in the
  scratchpad). `blitz2-compiler` links libgcc's `__muldi3`, `__divdi3`,
  `__udivdi3`, `__umoddi3` and no soft-float routine (its map file).

## Goals / Non-Goals

**Goals:**

- Every folded constant takes the pass's value, the variable form; no
  code computes a second value the old build's way.
- A fold gives the same value whichever mathffp the compiler runs with.
- Every constant the block folds today is still folded (no constant
  becomes run-time code, no executable grows).
- The errors of constant expressions keep their message and line; "the
  first of two errors" changes only in the case D5 names.
- `blitz2-compiler` smaller by about 5 KB (measured per slice; low
  confidence).

**Non-Goals:** #1289 (the run-time quotient below a Float top); a Float
value in a constant evaluation (#1286); volamos' mathffp; run-time code;
`cmpconst`/`ownleft` and D7 of `single-expression-emitter`; AB3 mode;
library and TED results.

## Decisions

### D1. Values: the pass's (by precedent)

Decided by precedent (step 1): the round entries of 2026-12-07 "Constant
values: a 1-bit difference is acceptable" ("Die Differenz von 1 Bit ist
akzeptabel, vor allemim Nachkommabereich.") and "Constant values without
the build-value block: both groups accepted; AROS comparison" ("Ja, beide
Gruppen sind ok.") cover the values of folded constants without the block,
the case of this change. The values that move are the analysis' groups
(a) (a Float-class constant under a Quick, CHECKBOARD.BB2) and (b) (a
Float-typed fold with a Quick-class subtree, LINE_TORUS1-6), and the
last-bit cases. Each difference to the originals becomes a declared
deviation of the test (`[deviations."compiler=orig..."]`) and, where a
user meets it, a row of kind B in `docs/blitz2/deviations.md`.

Stop rule (from the first entry's rule "larger differences asked
separately"): a value that moves by more than one bit and is not of
group (a) or (b), or any value of a constant evaluation (`#`, `CNIF`, a
size, an assembler operand), stops the task and goes to the coordinator.

### D2. Float class: folded in FFP in the order of the classes (Decide (d))

Today the pass rounds a Float-class constant's exact rational once; where
that overflows, the block's FFP value is kept. Without the block the pass
needs a value for those constants. Options:

| Option | Value of a Float-class fold | Overflow | Size (blitz2-compiler) | Spec |
|---|---|---|---|---|
| **D2a FFP per operation, every Float-class operation** (recommended) | the variable form bit for bit (the same FFP operations in the same order, the conversions as the run-time ones) | none: FFP does not overflow before the run time would | the FFP arithmetic (D4) plus a walk of the Float-class nodes, about +200 to +400 (E1) | holds as written |
| D2b FFP only where the rational overflows (the brief's wording) | exact rational rounded once; the last bit can differ from the variable form (`f=0.1*3*10`: $C0000042 against $C0000142, analysis 2(c)) | FFP fold | as D2a | the requirement needs a Float exception (a spec change resting on a recorded answer: the user's) |
| D2c binary float in integer arithmetic (64-bit mantissa, power-of-two exponent), rounded once to FFP by the ROM's rule | more precise than FFP; exact for a product of two FFP literals (48 bits), rounded at 64 bits beyond (three 24-bit mantissas are 72 bits) and in every quotient (a quotient brings non-power-of-two denominators back) and in a sum of far apart exponents; so the last bit can differ from the variable form as in D2b | handled | 64x64 product and 128/64 quotient by hand, normalising, the rounding: about +600 to +1,000 (E1) | as D2b |
| D2d `double` (the user's question) | rounded once from `double` (53 bits): differs from the variable form as D2b; `double`'s rounding is not the ROM's | handled up to 1e308 | libgcc soft-float (`__adddf3`, `__subdf3`, `__muldf3`, `__divdf3`, conversions), none linked today: about +2 to +4 KB (E1) | as D2b |
| D2f a point literal as its exact decimal fraction n/10^k (the user's proposal of 2026-12-07, below), rounded once at the consumer, a fallback beyond int64 | the exact decimal value rounded once: differs from the variable form more often than D2b (`b=0.1*3` against `a=0.1 : b=a*3` in the last bit), and a folded comparison can flip (`If 0.1*3=0.3` true, the run-time FFP comparison of the variable form may be false) | still needs D2a or D2c as the fallback (10^k denominators leave int64 from 10^19 on: `0.1^19`, `1E-6*1E-6*1E-6*1E-6`) | the fallback's plus about +50 to +150 (E1: the digits are read anyway, #1239's reader; the literal node keeps n and k) | the requirement becomes "the exact value, rounded once" for Float class (a spec change resting on recorded answers: the user's) |
| D2e refuse (an error where the rational overflows) | - | "Numeric Over Flow" for sources that compile today | smallest | **I5**: sources the originals compile are refused (D-044) |

The user's double question, assessed: what the question aims at (keep
fractions in the compiler, convert only where the constant is needed as a
Quick) is what the pass does already, with exact rationals instead of
`double`: a constant is converted once, at its consumer (D2 of
`single-expression-emitter`). `double` would add soft-float to the 68000
program (libgcc, not linked today), give values that are neither the
variable form nor the originals' (its rounding is not mathffp's), and be
needed only for the rare overflows. D2a gives the variable form by
construction and removes the overflow with it.

The user's second proposal (2026-12-07, through the coordinator): "Would
it make sense to interpret 'simple' numbers with a decimal point as a
fraction by default, and only take the number as a Quick or Float when
the denominator exceeds a certain limit?" Assessed as D2f:

- Precedent and size: a Quick literal is already read by its digits
  (#1250, "Ja, exakter Wert (Recommended)"); the Float reading keeps its
  FFP value bit for bit (#1239, "Nur wo alter Weg scheitert
  (Recommended)"), and D2f would not change a lone literal (`f=0.1` stays
  its FFP number), only the folds. The code is small (the reader has n and
  k), but D2f does not remove the fallback: decimal denominators overflow
  too, so D2a or D2c is needed beside it.
- Values: Float-class folds move away from the variable form (the spec
  rule) and from the originals (whose folds are FFP per operation, the
  block's values): `f=0.1*3` is the FFP number nearest 0.3, the variable
  form is FFP(0.1) times 3 rounded by SPMul; they can differ in the last
  bit (accepted for this case: "Die Differenz von 1 Bit ist akzeptabel").
  A folded comparison is not a 1-bit difference: `If 0.1*3=0.3` (both
  sides constant) becomes true where the variable form compares two FFP
  values that can differ, so a branch of the program changes. That is not
  covered by the recorded acceptances (the rule "larger differences asked
  separately").
- Tests and deviations: the Float cells of `const-fold`, the
  expression-matrix cells with a Float constant operation (their model
  learns the decimal reading), the folded comparisons of the
  comparison tests; each difference to the originals a declared
  deviation; a kind-B row in `docs/blitz2/deviations.md` for the folded
  comparisons.
- Spec: "A constant expression gives the value of its variable form"
  becomes, for Float class, "the exact value of the written digits,
  rounded once at the consumer"; its scenario `f=0.1*3*10` equal to the
  variable form goes.
- Recommendation: not D2f; D2a keeps one rule (the variable form) for
  every class, and a fold never decides a comparison differently from the
  same expression with variables.

`Point: D2f instead of D2a — a folded comparison of Float constants decides differently from its variable form — L3 Likely / I3 Observable / E2 Reasoned → Decide` (named for the user's choice; not recommended)

D2a keeps the classes as they are (the rationals still decide types and
the whole/fraction questions); only the value written for a node of Float
class comes from the FFP walk: its operands' values (a Float literal's FFP
number, a whole or Quick subtree's value converted as the run-time
conversion converts it, `Pi`'s FFP number), then each operation in FFP.

`Point: D2a — the FFP walk's order or a conversion differs from the variable form's code for some form — L2 Possible / I3 Observable / E2 Reasoned → Decide`

Independent of the option, by the coordinator's design point (1):
`rq_op` (exprtyping.c:74) tests the overflow of the cross products before
`rq_make` reduces by the gcd; reducing crosswise first (gcd(a.n, b.d),
gcd(b.n, a.d)) avoids needless overflows of whole and Quick subtrees at a
few bytes. It cannot help a Float literal's power-of-two denominator.
A subtree that becomes "known" by it can change an executable (named in
the task's list).
`Point: cross-reduction in rq_op — L2 Possible / I2 Medium / E2 Reasoned → Plan` (task 3.3)

### D3. The order of the conversions in D2a

A Quick-class subtree under a Float-class operation is computed by the
classes (exact, cut to its class as the variable form's code cuts it),
then converted as the run-time conversion converts it (the routine the
pass's code would call: its rounding modelled in C, checked by the
expression matrix's host test); a whole subtree by `SPFlt`'s rule. The
matrix model's existing checks of these conversions are the reference;
where the model and the emulator disagree, the emulator wins and the model
is corrected in the same task.

### D4. FFP arithmetic in C in the compiler (Decide (b))

| Option | Values | Size | Tests |
|---|---|---|---|
| **B1 a C FFP in the compiler** (recommended) | the ROM's, on every host (checked against the 45,023 reference results) | new code for the 68000 (the host model's `__int128` cannot be taken over): add/sub, mul, div, neg, flt, fix, the rounding: about +500 to +900 (E1); minus `p5mathffp` and the `MathBase` calls | host test against the ROM data, also sanitized; the matrix model uses the same module (one FFP for compiler and model) |
| B2 mathffp at compile time (today) | the ROM's on an Amiga; volamos' built-in on the host (202 SPMul, 287 SPDiv, 2,105 SPAdd differences in 39,166 pairs); a user's patched mathffp leaks into executables | 0 | the prev comparisons (volamos against volamos) cannot see a difference; the test executables differ from those an Amiga would compile |
| B3 AROS's mathffp under volamos for the tests | further from the ROM than volamos' own | 0 | ruled out by the tester's result of 2026-12-07 |

With D2a every Float-class constant goes through this arithmetic, so B2's
host dependence would reach every Float fold of the test sets, not only
the overflows. The design of `single-expression-emitter` (D4) had
rejected a C FFP ("values equal to mathffp only as far as tests sample
them; more code"); the ROM reference data answers the first half, the
second is this question's size cost.

E1 for the size: the short measurement that raises it is task 2.1's
first step (the module compiled for the 68000 with `-Os`, `nm -S`)
before it is used; the result goes into the slice report.

`Point: B1 — the C FFP differs from the ROM for operands outside the reference data — L2 Possible / I3 Observable / E2 Reasoned → Decide`

The reference data goes into the repository as derived data
(`tests/data/ffp-rom-reference.*`, generated by a C tool in `tools/` from
the tester's output; about 0.6 MB as a compact binary, 3.4 MB as text):
results of arithmetic, no ROM code. The tester's 68000 program `t.c`
becomes an emulator test (`amiga_run`) that regenerates the results and
compares them with the file, so the file's origin is checkable.
`Point: 0.6 MB of reference data in tests/data — L2 Possible / I1 Low / E2 Reasoned → Monitor`

### D5. "Division by Zero" of two constants (Decide (a))

Today `p5divzero` decides it when the operator is built (`binopbuild`,
before what is read after it), from the old build's value of the divisor
(`p5buildval`, `p5ffpbuild`) in the old build's type. The pass's classes
decide a node's type only at the end of the evaluation (they depend on the
whole tree and the destination), so the divisor's value "as the division
takes it" is known only there in general (`1/(1/2)`: a whole division
inside, 0, or 0.5).

| Option | When | First of two errors | Size |
|---|---|---|---|
| **A1 early where the divisor is type-independent, else at the end** (recommended) | at `binopbuild` when the divisor subtree has only whole constants, operators that cannot cut (+ - * the bit operators, `Not`, comparisons) and every intermediate value within -128..127 (no type the classes can give wraps or cuts it); else at `p5end` from the classes' value in the division's class | unchanged for every divisor of that kind (`1/0`, `1/(2-2)`, the existing first-* tests, checked in task 1.2); later only for a divisor that is 0 only in its type | +150 to +300 (analysis estimate) |
| A2 always at the end of the evaluation | `p5end` | changes for every expression with a later error read before the end (first-div0-func, -name, -string, ... of `const-eval-errors`); the originals report "Division by Zero" first there | smallest |
| A3 keep the old build's divisor value | as today | unchanged | keeps part of the block: against the user's "vollständig raus" |

`Point: A1 — a first-of-two case moves that the criterion should have kept — L2 Possible / I3 Observable / E2 Reasoned → Decide`

The spec delta of `compiler/expression-limits` is written for A1.

### D6. Trees the pass refuses (question (c): Plan by the rating)

- **An operand of the inline assembler** (`constmode`): its value by the
  classes with the wanted Long (`p5constresult`), widened as the
  evaluation's end widens it (floor of a Quick, cut of a Float), instead
  of the old build's value. The pass keeps its refusal there (the errors
  keep their place, `single-expression-emitter` slice 3); only the value
  is computed from the recorded tree. Stop rule D1: any operand value of
  the test sets, the corpus or the CD that differs stops the task.
- **A numeric tree deeper than `P5DEPTH`** (right nesting over 64): not
  reachable by the evidence (65 brackets are "Precedence Stack Overflow";
  precedence alone nests a few levels; after E2 the build cannot write a
  numeric operator: an internal error not reached). Plan: such a tree is
  "Expression too Complex" (the message of the expression limits) instead
  of folds of the old build's value; the inventory of task 1.3 counts it
  over every set. If a source reaches it, the task stops (Decide: fold by
  the classes, +200 to +400, or the error).
- **A string expression**: its numeric constant subtrees are elements of
  their own evaluations; the inventory checks that `p5foldbuild` folds
  nothing there.

`Point: a refused numeric tree becomes "Expression too Complex" — L1 Unlikely / I3 Observable / E2 Reasoned → Plan`
`Point: an assembler operand's value by the classes — L1 Unlikely / I3 Observable / E2 Reasoned → Plan` (with the stop rule; without the inventory L2, Decide)

### D7. A lone `Pi`

`#p=Pi` (a constant evaluation) and `Pi` in a folded expression take
`Pi`'s FFP number: in a constant evaluation cut to 3 by `SPFix`'s rule (as
today); in a Float-class fold the FFP number (D2a). `p5pifold` and
`p5hasflt` go.
`Point: the value of Pi alone or in a fold changes — L1 Unlikely / I3 Observable / E2 Reasoned → Plan`

### D8. What goes and what stays

Goes: `p5today`, `p5todaybin`, `p5buildval`, `p5buildval1`, `p5foldchain`,
`p5known`, `p5ffpbuild`, `p5pifold`, `p5hasflt`, `p5constbuild`,
`p5litbuild`, `p5constkeep`, `p5constsame`, `p5consteq`, `p5constlowered`,
`p5constmodfrac`, `p5raised`, `p5foldbuild`, the refused branch of
`p5constresult` (replaced, D6), the old body of `p5divzero` (replaced,
D5), `p5mathffp`/`p5spflt`/`p5spop` (B1), the node fields only they use
(`tt`, the build's value cache), `exprfold.c`'s register fold
(`exprfold_reg`, `exprfold_binop`, `exprfold_conv`, `exprfold_value`,
`exprfold_divzero`, `exprfold_ffpfrom` as far as nothing else uses them;
`exprfold.c` goes if empty, with `docs/structure.md`). Stays:
`exprarith.c` (the whole, 16.16 and Mod arithmetic the classes use,
#1219/#1223/#1227 by the user's earlier decisions), the classes, the
FFP table interface (`struct exprfold_ffp`) if the C FFP is reached
through it (host tests), `p5constresult`'s other branches.

`P5F_BUILD` (a lone constant's leaf code, `constemit`) is not part of the
block and stays.

### D9. Order and overlaps

- `single-expression-emitter` first (the user's entry "The build-value
  block's removal: planned as a change of its own", whose source names
  the change "after single-expression-emitter"; decided by precedent).
  Files both edit: `programs/blitz2/src/eval.c`, `exprfold.c`,
  `exprfold.h`, `exprtyping.c`, `tests/blitz2/const-fold.*`,
  `tests/blitz2/const-eval-errors.*`, `docs/blitz2/expression-types.md`,
  `docs/blitz2/expression-tree.md`, `docs/blitz2/deviations.md`, the specs
  `compiler/expression-types` and `compiler/expression-limits`. This
  change's base is main after the predecessor's task 6.2 and its spec sync;
  its line numbers are re-read then.
- `compiler-function-optimizer` (not started): `eval.c` (`afunction` and
  the label references), a region this change does not touch; no order
  needed, the second to land rebases.
  `Point: textual conflict with compiler-function-optimizer in eval.c — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`
- No other open change edits these files (`openspec/changes/*`, grep of
  the file names above).

### D10. Slices, prev, gates

As `single-expression-emitter`: every task in a worktree; a clean rebuild
without warnings; `ctest --preset host` (with `-DHOST_SANITIZE=ON` for the
host-tested modules); prev of the commit before the task with
`-DPREV_NOTLARGER=ON` and no `PREV_GROW` (a growth stops the task: the
goal says no executable grows); the list the run prints in
`prev-intended/TASK.txt` and the commit message, never `PREV_INTENDED=ON`;
`prev_results` without entries; `perf` per slice (the bench values must
not move: constant folds are not in the hot loops; a move is explained);
`bug-orig` per slice (an open test turning FIXED stops it); the size of
`blitz2-compiler` per slice in `reports/sliceN.md`. Tests first: the value
and error tests of slice 0 pin today's values and pass on its commit; the
slice that moves a value changes its expectation in the same commit and
names it.

## Size (blitz2-compiler, estimates unless marked)

| Part | Bytes |
|---|---|
| block's closure at 84b23c2a5 (measured, analysis) | -7,748 |
| already taken by 5.4 E3 (estimate, analysis) | +420 to +570 |
| C FFP (B1) | +500 to +900 (E1) |
| FFP walk of D2a | +200 to +400 (E1) |
| D5 A1 | +150 to +300 |
| D6 asm operand by the classes, the error | +100 to +200 |
| net | about -4.5 to -6.0 KB (low confidence) |

## Risks / Trade-offs

- [Values beyond the analysis' sample] → stop rule D1; the inventory and
  the value tests of slice 0 cover the analysis' 56 constant forms and the
  CD's 12.
- [The C FFP is wrong outside the 400 reference operands] → the reference
  covers edges, powers of two, Pi, 0.1, 1/3 and random patterns; the
  expression matrix and the CD comparisons run on top; an emulator test
  compares the C FFP with the ROM on further random operands (task 2.1).
- [D2a changes types by accident] → the classes keep their rationals; only
  written values come from the FFP walk; prev lists show every changed
  executable, and none may grow.
- [The size gain is smaller than estimated] → measured per slice; no gate
  on the compiler's size (it is no result of rule 3), reported.
- [The predecessor moves the code] → re-read the line numbers at the start
  (task 1.0).

## Questions for the user (Decide)

(a) D5: when "Division by Zero" of two constants is reported: A1
(recommended), A2, A3.
(b) D4: B1 C FFP in the compiler (recommended, +0.5 to +0.9 KB) or B2
mathffp at compile time.
(d) D2: D2a every Float-class operation in FFP (recommended), D2b only
the overflows, D2c binary float, D2d `double` (assessed, not
recommended), D2f the user's decimal fractions (assessed, not
recommended: a folded comparison can flip), D2e refuse (I5).
(c) D6 was rated Plan (unreachable by the evidence); it becomes a
question only if the inventory finds a source.

## Contradictions (rule 2, named, not resolved)

1. #1250 (rounds/literals, "#1250: values, rounding, AB3 mode, whole
   constants beyond Long", 2026-12-03: "Ja, exakter Wert (Recommended)",
   30000.3 -> $75304CCC) against `q=30000.3+0`, which without the block is
   $75304D00 (the FFP value of a Float-class sum; analysis 2(a)). The
   analysis reads #1250 as covering a lone Quick literal only; the later
   acceptance "beide Gruppen sind ok" covers group (a) if the list shown
   to the user contained this form. To be confirmed by the coordinator.
2. Spec "A constant expression gives the value of its variable form"
   against #1289: `f=1.0/3*3` is $FFFF0040 as a constant (the classes'
   exact quotient) and $FFFC0040 as variables (the run-time quotient one
   LSB low, #1289). The requirement holds for it only after #1289; the
   delta has no scenario of that form.
3. `single-expression-emitter` design D4 rejected a C FFP in the compiler
   (a planning choice, rated Plan there); option B1 here reverses it.
4. `single-expression-emitter` D4 and its spec delta keep "the first of
   two errors stays the first"; A1 and A2 change that (the
   `compiler/expression-limits` delta).
5. The brief's item 2 (an FFP fold for overflowing rationals only) against
   the recommendation D2a (every Float-class operation): a departure from
   the brief, shown as option D2b.
