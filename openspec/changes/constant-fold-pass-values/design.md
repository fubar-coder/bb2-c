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
  (`p5constapply` 8530, `p5encode` 6141). A Float literal's exact value is
  its FFP number (`p5ffpq` 5312: num/den with a power-of-two denominator);
  from 2^60 on or below 2^-60, or after an operation whose cross products
  leave 64 bits (`0.1*0.1*0.1`: denominator 2^81), the value is "not
  known". The conversion of a rational to a Float at the consumer is not
  one rounding today: `p5encode`'s Float case (main, bcd9cb190) halves
  numerator and denominator into 32 bits and calls mathffp's `SPFlt` for
  each and `SPDiv` for the quotient, so up to three roundings, each by the
  mathffp the compiler runs with. To a Quick a Float-class value is cut
  towards zero to 1/65536, to a whole number cut towards zero (the same
  function).
- A point literal is read by `libcall.c` (#1239): the digit string and a
  decimal exponent (up to 19 digits in 64 bits, a "rest not 0" bit); the
  literals the original reads keep the old path's FFP value bit for bit
  (it calls `SPFlt` and `SPDiv`), the others take
  `exprarith_dec_ffp` (exprarith.c:495: the nearest FFP value of
  sig * 10^dexp in integers, by `SPFlt`'s rounding rule, no library). A
  Quick reading takes the digits exactly, cut to 1/65536 (#1250).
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
  of 39,166 pairs, SPFlt 22 of 901), AROS's 41.1 more (SPMul 19,827 of
  39,400: it truncates where the ROM rounds). The ROM's results of 45,023
  calls on 400 operands are reference data. volamos loads a 68k library
  file given with `--libs-dir` instead of its built-in one (the AROS run
  of that comparison).
- The host model `tools/lib/exprmatrix/model.c` has an FFP in C (`ffp_add`
  301, `ffp_mul` 350, `ffp_div` 362, `ffp_flt`, `ffp_fix`; `em_ffp_*`
  377-381), but uses `__int128`: compiled for the 68000 it fails
  ("'__int128' is not supported on this target", measured in the
  scratchpad).
- Host compiles (spec `testing/host-compile`, `tools/lib/volamos/volamos.c`
  `volamos_argv`): the comparisons of one source with the prev build
  (`PREFIX_ID_prev`, `NAME_prev`, their selftests) and the compile-only
  cells of case tests compile under volamos when it is usable, both sides
  of a comparison in one runtime; the batches (`compiler_prev`,
  `corpus_cd_prev*`, ...) and every test that runs a program compile in
  the emulator, whose Kickstart has the ROM's mathffp.

## The user's answers (2026-12-07)

Round `first-release`, entry "constant-fold-pass-values: questions (a),
(b), (d)":

- (a): "A1 sofort, wenn sicher (Recommended)" (D5).
- (b): "Ich glaube nicht, dass das ein Problem ist. Ich würde das so
  lassen, wie es ist und nur für Host-Tests FFP in C nachprogrammiert haben
  wollen. Der Grund, warum ich glaube, dass es ein non-Issue ist, ist, dass
  der Compiler selbst ja korrekt arbeitet und nur die Library das Problem
  ist und der Compiler im Normalfall im Emulator genutzt wird. Für unsere
  Tests würde ich empfehlen FFP in C als eigene .library an volamos zu
  übergeben, falls wir wirklich exakt das ROM-Verhalten benötigen." (D4)
- (d): "D2f Dezimalbrüche (dein Vorschlag)" (D2).

Round entry "D2f: why decimal fractions; what is not acceptable"
(2026-12-07): "Ich glaube, dass die D2f-Brüche sinnvoller sind, weil jeder
weiss, dass Operationen auf Zahlentypen mit Nachkommastellen zwangsläufig
ungenau sind. Mit Binärzahlen hat man ein Problem mit n+=0.2 und mit
Dezimalzahlen ein Problem mit n+=1/3. Das gehört einfach dazu und deshalb
ist diese Abweichung akzeptabel. Was nicht akzeptabel ist, ist wenn
`-1.3*l` unter einem long zu `-1*l` wird." (D2, guard of D2.3)

## Goals / Non-Goals

**Goals:**

- Every folded constant takes the pass's value; no code computes a second
  value the old build's way. A point literal in a Float-class fold is its
  exact decimal value, the fold exact, the result converted once at its
  consumer (D2).
- A constant with a point is never cut to a whole number before its
  operation (the user's "`-1.3*l` ... nicht ... `-1*l`"), with or without
  a fold.
- The compiler keeps calling mathffp where it computes in FFP (the
  fallback of D2); a host compile of the tests gives the executable an
  emulator compile gives (D4: the port's mathffp.library under volamos).
- Every constant the block folds today is still folded (no constant
  becomes run-time code, no executable grows).
- The errors of constant expressions keep their message and line; "the
  first of two errors" changes only in the case D5 names; one exception to
  the message and line: a Float-class divisor that is 0 exactly but not in
  FFP (`1/(0.1*3*10-3)`) is "Division by Zero", where the originals
  compile it (D5, the user's answer, a declared deviation).
- `blitz2-compiler` smaller by about 5.5 to 6.5 KB (measured per slice;
  low confidence).

**Non-Goals:** #1289 (the run-time quotient below a Float top); a Float
value in a constant evaluation (#1286); volamos' built-in mathffp; an FFP
in C inside the compiler (answer (b)); the old path's literal reading
(`libcall.c`, #1239: a lone literal keeps its FFP value); run-time code;
`cmpconst`/`ownleft` and D7 of `single-expression-emitter`; AB3 mode;
library and TED results; the release build's compile of `defaultdbug`
under volamos (`first-release` task 2.5: it does not get the port's
mathffp.library here, D9).

## Decisions

### D1. Values: the pass's (by precedent)

Decided by precedent (step 1): the round entries of 2026-12-07 "Constant
values: a 1-bit difference is acceptable" ("Die Differenz von 1 Bit ist
akzeptabel, vor allemim Nachkommabereich.") and "Constant values without
the build-value block: both groups accepted; AROS comparison" ("Ja, beide
Gruppen sind ok.") cover the values of folded constants without the block,
the case of this change; answer (d) and the entry "D2f: why decimal
fractions" ("deshalb ist diese Abweichung akzeptabel") cover the
differences D2f makes from the variable form. The values that move are
listed in D2.4. Each difference to the originals becomes a declared
deviation of the test (`[deviations."compiler=orig..."]`) and, where a
user meets it, a row of kind B in `docs/blitz2/deviations.md`.

Stop rule (from the first entry's rule "larger differences asked
separately"): a value that moves by more than one bit and is not of
D2.4's lists, or any value of a constant evaluation (`#`, `CNIF`, a size,
an assembler operand), stops the task and goes to the coordinator. A
folded comparison that decides differently from its variable form
(D2.3) is the accepted consequence of answer (d), not a stop.

### D2. Float class: decimal fractions, rounded once (answer (d): D2f)

Answered (d): "D2f Dezimalbrüche (dein Vorschlag)". The options D2a-D2e
of the proposal stay in the history of this file (commit bcd9cb190); D2a
remains as the fallback.

**D2.1 The rule.** A point literal in a constant fold of Float class is
its exact decimal value n/10^k (the digits and the decimal exponent #1239's
reader already has; the literal node keeps n and k beside its FFP value).
The operations of the Float-class subtree are exact in the classes'
rationals (`rq_op`, with the cross-reduction below). The value is
converted once, at the consumer, by the consumer's conversion: to a Float
the nearest FFP value, to a Quick cut towards zero to 1/65536, to a whole
number cut towards zero (the conversions of today's `p5encode`, the spec's
conversion requirements). Whole and Quick-class subtrees keep their class
values (a Quick-class subtree cut to 16.16 by its class): D2f changes only
the value of a Float-class literal inside a fold. A lone literal (`f=1.3`,
`q=30000.3`) is not a fold and keeps its reading: the Float reading its
FFP value (#1239, "Nur wo alter Weg scheitert (Recommended)"), the Quick
reading its digits cut to 1/65536 (#1250). `Pi` keeps its FFP number as
its exact value (a power-of-two denominator; D7).

**D2.2 The fallback.** Where the exact value of a Float-class subtree is
"not known" (a numerator or denominator leaves int64: `1E-6*1E-6*1E-6*1E-6`,
denominator 10^24; a literal of more than 19 significant digits, whose
reading has the "rest" bit), that subtree is folded by D2a, as the plan
gave it and answer (d)'s rule names ("the fallback where the rational
overflows as the plan gives it"): from its leaves, each operation in FFP
in the order of the classes, through the mathffp the compiler runs with
(answer (b)); a literal's operand value is then its FFP number, a whole or
Quick subtree converted as the run-time conversion converts it (D3). The
fallback gives the variable form bit for bit. A division whose exact
divisor is 0 is no case of the fallback: it is "Division by Zero" (D5).

`Point: D2a as the fallback — the FFP walk's order or a conversion differs from the variable form's code for some form — L2 Possible / I2 Medium / E2 Reasoned → Plan` (the user chose the fallback as planned; a mismatch is found by the value tests of 1.1 against their variable forms and corrected in task 2.3; the values are within the overflow forms only)

**D2.3 Consequences, declared.** By answer (d) and its reason ("Mit
Binärzahlen hat man ein Problem mit n+=0.2 und mit Dezimalzahlen ein
Problem mit n+=1/3. Das gehört einfach dazu und deshalb ist diese
Abweichung akzeptabel."):

- A Float-class fold can differ from its variable form in the last bit:
  `f=0.1*3*10` is 3.0 ($C0000042), the variable form `a=0.1 : f=a*3*10`
  and the originals $C0000142.
- A fold of a lone literal is the literal's nearest Float, the literal
  alone its old-path value: `f=1.3+0` is $A6666641 (the nearest Float of
  1.3), `f=1.3` stays $A6666741 (1.30000007, the #1239 entry "the reading
  of a long number"). **Replaced by slice 5 (D11, task 7.5, after the
  user's "go" on 7.1's measurement):** every Float literal is its nearest
  Float, `f=1.3` too ($A6666641).
- A folded comparison of Float-class constants compares exact values:
  `If 0.1*3=0.3` is true; its variable form compares two FFP values, which
  can differ, and can be false. A comparison of a variable with a folded
  constant (`f=1.3 : If f=1.3+0`) can differ from the same comparison
  with the lone literal.
- Each of these is a declared deviation of its test against the originals
  and a kind-B row in `docs/blitz2/deviations.md` ("A constant expression
  with a point is computed with its written decimal values"), and a
  scenario of the spec delta.

The guard (the entry's "Was nicht akzeptabel ist, ist wenn `-1.3*l` unter
einem long zu `-1*l` wird"): a constant with a point is never whole
(spec `compiler/expression-types`, "A constant with a point is read by its
operands"); D2f keeps that, with and without a fold. The value tests of
task 1.1 pin `-1.3*l` and `1.3*l` with l = 3, -3 and 10 under a Long, a
Word and a Quick destination, and the constant forms `-1.3*3`,
`-1.3*10`; l = 10 is there because with l = ±3 the cut of -3.9 towards
zero (-3) cannot tell the two readings apart under a whole destination.
The three Quick constant forms (`-1.3*3`, `-1.3*10`, `1.3*10` under a
Quick destination) take D2f's values, $FFFC199A, $FFF30000 and $000D0000
(today $FFFC199C, $FFF30008, $000CFFF8), by the user's answer of
2026-12-07: "Das mit D2f sieht für mich besser aus und dürfte auch das
sein, was gemeint war". The Long and Word guard cases stay unchanged.

**D2.4 Values that move (analysis tables 2(a)-(c), recomputed for D2f
exactly; to be confirmed by task 1.1 on the emulator):**

| Form | Today (block) | D2f | Variable form | Originals |
|---|---|---|---|---|
| `q=0.1*3` | $4CCB | $4CCC | $4CCC | $4CCB |
| `q=0.3*3`, `q=0.3+0.3+0.3` | $E664 | $E666 | $E666 | $E664 |
| `q=1.1*1.1` | $135C1 | $135C2 | $135C2 | $135C1 |
| `q=100.3*2` | $C89998 | $C89999 | $C8999A | $C8999A |
| `q=0.7*10` | $6FFFE | $70000 | $70000 | $6FFFE |
| `q=-0.1*3` | $FFFFB335 | $FFFFB334 | $FFFFB334 | $FFFFB335 |
| `z1.q=352/(260*0.05)` (CHECKBOARD.BB2:16) | $1B1562 | $1B13B1 | $1B13B1 | $1B1562 |
| `z2.q=352/(80*0.05)` (CHECKBOARD.BB2:17) | $580581 | $580000 | - | $580581 |
| `f=0.1*3*10` | $C0000142 | $C0000042 | $C0000142 | $C0000142 |
| `f=1.0/3+1.0/3` (Quick class) | $AAAAAB40 | $AAAA0040 | $AAA80040 (#1289) | $AAAAAB40 |
| `f=1.0/3*3` (Quick class) | $80000041 | $FFFF0040 | $FFFC0040 (#1289) | $80000041 |
| `f=1.0/3.0/7.0` (Quick class) | $C30C313C | $C30B6E3C | $C309253C | $C30C313C |
| `ang1.q=(2*Pi)*(4/200)` (LINE_TORUS1-6) | $202B | $2026 | $2026 | $202B |
| `NPrint "small ",0.001*0.001` (`t02_float.bas:8`, in `corpus` and `prev-include`) | $8637BE2D (the build's FFP product of two FFP 0.001; the pass has no value) | $8637BD2D (the nearest FFP of 10^-6; the same under R1 and R2) | not measured | not measured (the build's value is the FFP product) |

`0.001*0.001` (task 1.3, `reports/inventory.md`, finding 2) moves 1 LSB and
is exact under D2f (10^-6, denominator 10^6 in int64), so it takes no
fallback; task 1.1 called it an "overflow form".

Unchanged by D2f (the block's value is already the exact decimal value
cut, and #1250's digits for the lone literal): `q=30000.3+0` $75304CCC,
`q=1-32767.9999` $80010007 (`const-fold` q3, `compiler-quick-literal-wrap`
`l_one_minus`: its deviation and the #1070 row of
`docs/blitz2/deviations.md` stay), `q=128.1+0` $801999, `q=13333.2*2`
$682A6666, `q=20000.7+10000.7` $75316666. `q=100.3*2` is new: 1 LSB from
today, the variable form and the originals (within "Die Differenz von 1
Bit ist akzeptabel"). The rows of Quick class (`1.0/3...`) and `Pi` move
as in the plan before (the classes' value; D2f does not touch them).

#1250 and D2f for a lone literal (contradiction 1 of the earlier design):
D2f's decimal reading agrees with #1250. A Quick literal is #1250's digits
cut towards zero to 1/65536; the same literal in a Float-class fold
(`q=30000.3+0`) is 300003/10, converted to the Quick by the cut towards
zero: $75304CCC, #1250's value (the minus is an operator in both: the cut
of the magnitude). So `q=30000.3+0` keeps today's value and the
contradiction does not arise under D2f.

**D2.5 The conversion at the consumer: one rounding (answered (e): R1).** "Rounded
once" needs a conversion of an exact rational to the nearest FFP value in
one step; today's `p5encode` does `SPFlt`/`SPFlt`/`SPDiv` through mathffp
(Context). Options:

| Option | Value | Library at compile time | Size |
|---|---|---|---|
| **R1 an integer conversion** (recommended): n/d to the nearest FFP value by `SPFlt`'s rule in 64-bit integers (`exprarith_dec_ffp`'s method, generalised to a denominator; no FFP arithmetic) | rounded once, the same on every host | only in the fallback (D2.2) | +100 to +250 (E1), minus the `SPFlt`/`SPDiv` calls of `p5encode` |
| R2 keep `SPFlt`/`SPDiv` through mathffp | up to three roundings (n of more than 24 bits, the quotient): can differ in the last bit from "rounded once"; by the host's mathffp (22 SPFlt and 287 SPDiv differences of volamos' built-in) | every Float-class fold | 0 |

Answer (b) says "Ich würde das so lassen, wie es ist" for the FFP
arithmetic (rule (b): "the compiler keeps calling mathffp when it folds");
answer (d) says "rounded once at the consumer". R1 is a conversion like
#1239's reader, not an FFP arithmetic, but whether (b) covers the
conversion at the consumer is the user's reading (process step 2: unclear
whether a recorded answer covers the case). Task 2.3 is written for R1
and names R2's difference. R1 covers a whole value beyond 32 bits too
(to the nearest FFP): today `p5encode`'s Float case halves numerator and
denominator until both fit 32 bits and then has no value when the
denominator becomes 0 (task 1.3, finding 3; `warn_longwrap.bas:16`
`r=1e5*1e5`, 10^10/1, and `x.f = 5000000000000000000.0 + 1/1` of
`expr-div0-notree.test.bas:20`; 8 of the evaluations of the sets).

`Point: R1 integer conversion at the consumer — the user reads answer (b) as covering it (mathffp for every Float fold) — L2 Possible / I2 Medium / E2 Reasoned → Decide` (step 2; by the matrix alone Plan)

**D2.6 The double question (assessed before, unchanged).** What the
user's question of 2026-12-07 aims at (keep fractions in the compiler,
convert only at the consumer) is what D2f does, with exact rationals
instead of `double`; `double` would add libgcc soft-float to the 68000
program (none linked today).

**D2.7 Cross-reduction.** By the coordinator's design point (1):
`rq_op` (exprtyping.c:74) tests the overflow of the cross products before
`rq_make` reduces by the gcd; reducing crosswise first (gcd(a.n, b.d),
gcd(b.n, a.d)) avoids needless overflows at a few bytes. With D2f's 10^k
denominators it may decide how often the fallback is taken; over the sets
of task 1.3 it does not: the fallback is reached by no source with or
without it (0 and 0), so 2.4 moves no value of the sets and its prev list
is empty unless 1.1's sources reach the fallback.
A subtree that becomes
"known" by it can change an executable (named in the task's list).
`Point: cross-reduction in rq_op — L2 Possible / I2 Medium / E2 Reasoned → Plan` (task 2.4)

`Point: the literal node keeps n and k of its digits — a literal whose digits the reader does not keep (an exponent form, a reading through the old path) has no exact decimal value — L2 Possible / I2 Medium / E2 Reasoned → Plan` (task 2.3: such a literal takes the fallback; the value tests of 1.1 include `1E-6`, `1.5E3`, `.25`; the inventory found 32 folds with an exponent literal (`warn_longwrap`, `blitz2_bundle_11`) whose reader keeps `decsig` and `litexp`: if 2.3 gives them no exact value these 32 take the fallback, otherwise none of the sets does)

Findings of task 2.3 (2026-12-07):

- **The decimal value.** `fetchnum3` (libcall.c) hands the digits and the
  decimal exponent of a literal with a point (`decsig`, `litexp -
  litdigits + decdropped`; none when a dropped digit was not 0) to the
  pass, `p5elemdone` keeps them as `dnum`/`dden` of the node (`p5decval`:
  where both fit int64_t). Literals with an exponent and without a whole
  part have them (the coordinator's choice: `1E-6`, `1.5E3`, `.25` fold by
  their decimal values), so the 32 folds with an exponent literal take no
  fallback; none of their executables changed.
- **Types stay.** The classes keep the FFP values for every decision
  (`exprtyping_constvalue`, `p5qval`: types, fast paths, the Quick or Long
  choice of a 48.16 operand); only the value written takes the decimal
  values (`exprtyping_constvalue_dec`, a mode of `cv_node`; `p5qdec` in
  `p5encode`). A lone literal keeps its reading (`p5encode` takes
  `p5qval` for it).
- **R1.** `exprarith_q_ffp`: the quotient's bits divided out one by one
  until 64 are known, then `exprarith_dec_ffp`'s rounding (shared,
  `ffpround`). Checked once in the scratchpad against an exact 128-bit
  quotient (2,000,000 random pairs) and against `exprarith_dec_ffp` on
  n/10^k: no difference; host test `exprarith: an exact rational to the
  nearest Float (R1)`.
- **The fallback** (`p5ffpfall`): the pass's tree in the classes' order,
  the left operands a loop, + - * / and minus signs through `p5mathffp`
  and `SPNeg`, a literal or `Pi` its FFP value, a whole or Quick-class
  operand its class value by `SPFlt` (a Quick by `exprfold_ffpfrom`).
  Reached only by the value tests: `1E-6*1E-6*1E-6*1E-6` (0),
  `0.12345678901234567890123+0.5` ($9F9ADD40) and the exact-0 divisor
  below, each its variable form's value. Where it computes nothing (a Mod
  of Float class, a Quick beyond 2^24) the classes' value of the FFP values
  is taken as before.
- **An exact-0 Float divisor until task 4.1.** The decimal walk marks a
  Float-class / or Mod by 0 as having no exact value, so `x.f=1/(0.1*3*10-3)`
  takes the fallback: the FFP quotient $80000057 (about 4194304), the value
  of the commit before and of the originals, not a silent 0; task 4.1 makes
  it "Division by Zero".
- **Where the build's value went.** `p5constsame` gives no Float-class
  subtree to the build any more; `p5constbuild` (a wanted Quick the build
  reads as a Quick) takes `p5encode`'s exact cut for a subtree of Float
  class and the build's value for another class (it goes with task 3.1);
  `p5constconv` converts a Float-class subtree to a Quick or a whole
  number by its exact value cut once (D2.1), the overflow still judged on
  its FFP value. A lone `Pi` is written as `p5pifold` wrote it (its FFP
  number converted as the run-time conversion converts it), and
  `p5constkeep` never keeps it for the build (the condition `p5pifold`
  carried; without it `#p=Pi` was 0). Side effect: a Float-class constant
  whose build type is Float under a whole destination is written as the
  destination's constant, not as its Float and the run-time conversion
  (the guard's constant forms under a Long and a Word in
  `const-fold-values`: the same values, a smaller executable).
- **What moved** (prev list `prev-intended/2.3.txt`): D2.4's rows of the
  sets (CHECKBOARD.BB2 z1 and z2, LINE_TORUS1-6, `0.001*0.001` of
  `t02_float`, whose output stays `.000001`), the tests of the change;
  nothing else of the sets, the corpus, the CD, the matrix or the site
  examples. The guard's Long and Word values are unchanged, its three
  Quick constant forms take $FFFC199A, $FFF30000, $000D0000.
- **Size**: `blitz2-compiler` 218,296 to 219,684 bytes (+1,388), above the
  estimate of the three parts (+350 to +800): the 64-bit arithmetic of
  `p5decval`, `exprarith_q_ffp` and the decimal walk on the 68000
  (`reports/slice1.md`).

### D3. The order of the conversions in the fallback

A Quick-class subtree under a Float-class operation of the fallback is
computed by the classes (exact, cut to its class as the variable form's
code cuts it), then converted as the run-time conversion converts it (the
routine the pass's code would call); a whole subtree by `SPFlt`'s rule.
The matrix model's checks of these conversions are the reference; where
the model and the emulator disagree, the emulator wins and the model is
corrected in the same task.

### D4. FFP: mathffp in the compiler, a C FFP for the tests (answer (b): B2)

Answered (b): the compiler keeps calling mathffp at compile time (B2; no
C FFP in `blitz2-compiler`). With D2f and R1 (D2.5) it calls mathffp only
in the fallback (D2.2); with R2 in every Float-class fold.

The tests get an FFP in C:

- **The host FFP** (`tools/lib/ffp/`, C, 64-bit integers, no `__int128`,
  so the same source compiles for the host and the 68000): add, subtract,
  multiply, divide, negate, abs, compare, test, `SPFlt`, `SPFix`, floor,
  ceil, bit-identical to the Kickstart ROM's mathffp on the reference data.
  Its host test (`tools/tests/`, snitch) checks every one of the 45,023
  reference results (also sanitized). The expression-matrix model's
  `em_ffp_*` use it (one FFP for the model and the test library; the
  model's `__int128` FFP goes).
- **The port's mathffp.library for volamos** (the user's "FFP in C als
  eigene .library an volamos zu übergeben, falls wir wirklich exakt das
  ROM-Verhalten benötigen"): the same source built for the 68000 as an
  Amiga shared library (`tools/mathffplib/`: a resident tag, the library
  base, mathffp's twelve functions at their LVOs -30 to -96 with mathffp's
  registers and condition codes, `-Os`, libgcc's 64-bit routines linked;
  a target of the `amiga` preset, output
  `build/amiga/tools/mathffplib/libs/mathffp.library`). Every volamos call
  of a host compile gets `--libs-dir` with that directory
  (`tools/lib/volamos/volamos.c`, `volamos_argv`; spec delta
  `testing/host-compile`).

Why the tests need the ROM's behaviour (the condition of the user's
answer): a comparison with the prev build compiles both sides in one
runtime. While this change moves Float folds from the block (`p5ffpbuild`
through mathffp) to D2f (exact, R1), a fold whose mathffp result differs
between volamos' built-in and the ROM (`f=0.1*3*10`: $C0000042 under
volamos, $C0000142 in the emulator, side finding 1 of the analysis) is in
a task's `PREV_INTENDED` list in the emulator and not under volamos, so a
task's list would depend on whether volamos is installed. With the port's
library both runtimes give the ROM's values, and every list is the same.
The same holds for the fallback folds after this change and for the old
path's literal reading (`SPFlt`, `SPDiv`). Which tests use it: every host
compile (the `_prev` comparisons of one source, their selftests, the
compile-only cells of case tests), because which source folds through
mathffp is not known before its compile; the emulator compiles (the
batches, every test that runs a program, the expression-matrix drivers,
the value tests) use the ROM's library already. The expression-matrix
host model uses the host FFP.

`Point: the port's mathffp.library for every host compile — it differs from the ROM outside the reference data, or volamos treats a disk library unlike its built-in one, so a host compile differs from the emulator's — L2 Possible / I2 Medium / E2 Reasoned → Plan` (task 2.2: its source is the host-tested FFP; a one-off comparison of host and emulator compiles of the value tests' sources in the report)

A test that compares a volamos compile with an emulator compile would
depart from the round `volamos-tests` entry "A plus the narrow B" (its
rule: "no comparison across runtimes", scope that round): the plan
registers none; the comparison of task 2.2 is a one-off measurement.
`Point: no registered cross-runtime test — a later change of volamos or the library goes unnoticed until a prev list differs between runtimes — L2 Possible / I1 Low / E2 Reasoned → Monitor`

The reference data goes into the repository as derived data
(`tests/data/ffp-rom-reference.*`, generated by a C tool in `tools/` from
the tester's output; about 0.6 MB as a compact binary, 3.4 MB as text):
results of arithmetic, no ROM code. The data is made only on demand
(round first-release, "FFP reference data: regenerated only on demand"):
the tester's 68000 program `t.c` becomes a generator run by hand in the
emulator, and the tests read the stored file; no registered emulator
test.
`Point: 0.6 MB of reference data in tests/data — L2 Possible / I1 Low / E2 Reasoned → Monitor`

Findings of task 1.4 (2026-12-07). The generator
(`tools/ffpref/amiga/ffpgen.c`, from `t.c`) runs by hand through the
target `ffp-rom-reference`, and the tests read the stored file. The
generator's run in the emulator reproduced the tester's results exactly,
except `t.c`'s `tst` column: `t.c` passed `SPTst`'s operand in d0, the
LVO reads d1, so that column had no meaning; `ffpgen` passes d1. It adds
the condition codes N, Z, V, C of every call (one hex digit; X is not
read), `SPFloor` and `SPCeil` (in the same run, the U lines). A division
by 0 is not in the data: the ROM's `SPDiv` traps on it (divide by zero,
vector 5; the first run crashed there). The file is a compact binary of
964,717 bytes (366 operands, 39,400 different pairs of the 43,720 lines,
901 `SPFlt` values; 24 bytes a pair: four results, the compare, the
condition codes), not 0.6 MB: that figure was the gzip'd text.

Findings of task 2.1 (2026-12-07). `tools/lib/ffp` gives every result and
condition code of the file (45,023 lines' worth, N Z V C) with rules read
from the data alone, not from the ROM's code (`ffp.h` lists them). Where
the ROM departs from a correctly rounded FFP: add/sub round before the
normalising shift (a sum with a carry is truncated after its shift, a
difference rounded at the unnormalised bit 7) and give the larger operand
unchanged at an exponent difference of 24 or more; mul counts the
exponent's overflow before the normalising shift; div builds the
quotient in two 16-bit steps by the divisor's top word (the second step
from the remainder without its low word; a step that would overflow
`divu` gives 0), so its result can be a unit below or above the correctly
rounded one; an exponent of 0 stays in a negative result (an invalid
number); a quotient whose exponent the halving of the dividend raises to
128 has the overflow's sign changed by the dividend's; SPCmp's codes are
those of `cmp.b` of the sign/exponent bytes, then of `cmp.l`, the operands
swapped when both are negative. The matrix model's earlier FFP (truncate
to 32 bits, round half up) differed from the ROM in 3,927 of the 174,982
results of add, sub, mul, div and SPFlt (add 1,371, sub 2,163, mul 157 of
43,720 lines each, div 236 of 42,921, none of SPFlt's 901; repetitions
counted);
its committed tests did not change with the move (`exprmatrix_committed`).
`f=0.1*3*10`'s product chain gives $C0000142 in the C FFP, the emulator's
value.

Findings of task 2.2 (2026-12-07). `tools/mathffplib` builds
`build/amiga/tools/mathffplib/libs/mathffp.library` (4,040 bytes, one code
hunk of 2,940; version 40.1, the ROM's numbers, so that the reference
data's `ver` line stays). volamos 0.25.0 (the minimum, unchanged) takes it
with `--libs-dir`. Checked once by hand: `ffpgen` under volamos with the
library wrote the ROM's 45,023 lines exactly (results and condition codes;
with the built-in mathffp 44,948 lines differ, nearly all in the condition
codes). The one-off measurement of the plan: the drivers of `const-fold`,
`const-pi`, `const-consumer`, `expr-tsr-const-point`, `const-eval` and
`const-eval-errors` (1.1 and 1.2 are not written yet) compiled under
volamos with the library and in the emulator: every executable
byte-identical; `const-fold` under volamos without the library differs in
one byte (offset 423, `f8 = 0.1*3*10`: $C0000042 against the emulator's
$C0000142). `ctest -R '_prev'` against bb7eaa7f0 (PREV_NOTLARGER): 569
passed, no executable differed, the list `prev-intended/2.2.txt` is empty:
both sides of a comparison compile in one runtime, so the library moves
both alike. That a task's list no longer depends on volamos (the reason of
this paragraph's plan) shows in later tasks, where only the current side's
compiler changes.

`Point: the host FFP differs from the ROM for operands outside the reference data — L2 Possible / I2 Medium / E2 Reasoned → Plan` (it is a test model now, not the compiler: a difference shows as a model or host-compile mismatch and is corrected in the test infrastructure)

### D5. "Division by Zero" of two constants (answer (a): A1)

Answered (a): "A1 sofort, wenn sicher (Recommended)". Today `p5divzero`
decides it when the operator is built (`binopbuild`, before what is read
after it), from the old build's value of the divisor (`p5buildval`,
`p5ffpbuild`) in the old build's type. The pass's classes decide a node's
type only at the end of the evaluation, so the divisor's value "as the
division takes it" is known only there in general (`1/(1/2)`: a whole
division inside, 0, or 0.5).

A1 decides only *when* the error is reported, never *whether*: at
`binopbuild` when the divisor subtree has only whole constants, operators
that cannot cut (+ - * the bit operators, `Not`, comparisons) and every
intermediate value within -128..127 (no type the classes can give wraps or
cuts it); else at `p5end` from the classes' value in the division's class.
The first of two errors is unchanged for every divisor of the first kind
(`1/0`, `1/(2-2)`, the existing first-* tests, checked in task 1.2); a
divisor of the second kind is reported after an error read before the end
of the expression. Task 1.2 (commit 7abd9560d) found which cases that
moves: `first-div0-type`, `first-div0-wholetype`, `first-div0-beyond`
(`1/(100+28-128)`: 0 in every type, but deferred by the -128..127 rule:
its intermediate 128 is beyond it) and `first-div0-point`; each then
reports the error of the unknown Function. The spec delta's exception
says it by the divisor's kind, not by "0 only in its type": `1/(1/2)` is 0
only under a whole division (a Float or Quick class gives 0.5).
Task 1.3 measured it: `p5divzero` decided 6,374 times (2,761 Float handler, 3,613 whole
handler), 69 divisors were 0, and all 69 meet this immediate criterion
(whole constants, operators that cannot cut, intermediates in -128..127,
at most 40 levels deep), none in the CD.
Size +150 to +300 (analysis estimate). The spec delta of
`compiler/expression-limits` is written for A1.

**Whether (the user's answer of 2026-12-07, round `first-release`,
entry "constant-fold-pass-values: a constant divisor 0 is an error"):**
"Wenn biem Constant Folding als Divisor 0 errechnet wird, dann sollte
generell ein Fehler ausgegeben werden - es sei denn, der Datentyp
unterstützt +/-INF." FFP supports no ±INF, so a divisor the fold computes
as 0 is "Division by Zero" in every type. The follow-up (does it cover a
Float-class divisor that is 0 exactly but not in FFP): "Ja, Fehler bei
exakt 0": `x.f=1/(0.1*3*10-3)`, exact 0 under D2f, while in FFP 0.1*3*10 is
3.0000002 (measured in the scratchpad with the ROM's rounding rule), so
the originals and today's compiler fold it to about 4194304 and compile
the source. The port gives "Division by Zero" as soon as D2f computes the
exact 0, reported at `p5end` (a Float-class divisor is known only there).
This is a declared deviation from the originals (kind **B**, decided by
the user, `docs/blitz2/deviations.md`: a row of task 4.1, the original's
compile named in the test's toml; **I5**, D-044: a source the originals
compile is refused, by the user's choice). A divisor the fallback computes
as 0 in FFP is "Division by Zero" too, and `1/(0.1*3-0.3)` (0 exactly and
in FFP) as before. Tests: `div0-point-exact` and `first-point-exact-zero`
(1.2; the first stays "Procedure not found", the error being reported at
`p5end`), `divisor_exact_zero` of `const-fold-values` (1.1, moves in 4.1:
a source that no longer compiles, removed there).
`Point: the exact-0 error refuses a source the originals compile — a program that used such a divisor stops compiling — L1 Unlikely / I3 Observable / E2 Reasoned → Monitor` (the user's answer; the CD runs of 6.2 show whether a source of the CD carries such a divisor)

`Point: A1 — a first-of-two case moves that the criterion should have kept — L2 Possible / I3 Observable / E2 Reasoned → Decide` (answered: A1)

Findings of task 4.1 (2026-12-07; `reports/slice3.md`):

- **Where it is decided.** `p5divzero` at `binopbuild`: the divisor's
  subtree of the pass by `p5divearly` (whole constants without a point,
  `+ - *`, `AND OR EOR` and `& |`, `Not`, minus signs, comparisons, every
  value within -128..127, at most `P5DEPTH` nodes); its 0 is "Division by
  Zero" at once. Every other divisor is decided by `p5divcheck` in `p5end`
  right after `exprtyping_type`, before any code: a / or Mod of two
  constants (`p5const`) by `exprtyping_divzero` (the divisor's value with
  the literals' decimal values, taken as `cv_node`'s division of the
  node's class takes it), where it has no exact value by the fallback
  (`p5ffpfall`, a mantissa 0) or, for a comparison at the divisor's root,
  by `p5cmpfall`.
- **Trees the classes do not type keep the build's value.** In `p5end`'s
  first branch (an operand of the inline assembler, a string in the tree,
  a tree deeper than `P5DEPTH`) and for a divisor the pass does not fold
  (a shifted constant with a point) the old body's value of the build
  (`p5divbuild`, kept from `p5divzero`) is stored on the divisor's node
  (`div0`) at `binopbuild` and reported at the end of the expression
  (`If a$="x" AND 1/(1/2)`, test `div0-string-tree`). Tasks 5.1 (the
  assembler operand and the deep tree by the classes) and 5.2 (which
  removes `p5buildval`/`p5ffpbuild`) need a rule for the string tree and
  the shifted point constant: `x.f=1/(0.5 LSL 1 - 1)` compiles both
  before and after this task (the build has no value of the shift, the
  pass does not fold it; the division runs).
- **first-div0-type is a whole division.** Task 1.2's comment (the "+1.5"
  makes the expression Float class, so 1/2 is 0.5) does not hold: the
  division's class is decided by its operands, `a.l=1/(1/2)+1.5` is
  "Division by Zero" before and after this task. The expectation of
  `first-div0-type` moves as planned (the error is reported at the end,
  after the unknown Function's); the toml's comment is corrected.
- **A comparison divisor without an exact difference.**
  `If 1/(0.12345678=0.12345678*0.22345678)` was "Illegal Operator for
  Type" at the commit before (the fold has no value: `p5constapply`'s
  `illoperr`), now "Division by Zero" (`p5cmpfall`: false). The same form
  with `<>` (divisor -1) stays "Illegal Operator for Type": a constant
  without a value whose comparison is not at the top (task 3.1's rule).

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
- **Measured (task 1.3):** 0 refused deep numeric trees and 0 differing
  assembler operand values over 164,137 evaluations (16,576 in the CD
  sources); the 8 operands the classes have no value for (`MOVE.l
  #5000000000000000000.0,d0`, `const-eval` line 89) are lone literals
  beyond the pass's range that go through the lone-constant branch
  (`CR_LONE`), which this decision does not replace.
- **A string expression**: its numeric constant subtrees are elements of
  their own evaluations; the inventory checks that `p5foldbuild` folds
  nothing there.

`Point: a refused numeric tree becomes "Expression too Complex" — L1 Unlikely / I3 Observable / E2 Reasoned → Plan`
`Point: an assembler operand's value by the classes — L1 Unlikely / I3 Observable / E2 Reasoned → Plan` (with the stop rule; without the inventory L2, Decide)

Findings of task 5.1 (2026-12-07; `reports/slice4.md`):

- **A deep tree can be written.** A NOT takes one entry of the
  precedence stack, a minus sign none, and each is a level of the tree:
  32 times `NOT -` around a variable is 65 levels within every other limit
  (`expr-limits.test/nesting65.bas`). Before this task such a tree
  compiled with the build's code where it held only leaves, minus signs
  and Nots; with an operator in it the compile ended with a misplaced
  error ("SetInt without End SetInt": the build writes no numeric
  operator since `single-expression-emitter` E2). It is now "Expression
  too Complex" at its line, before anything else of `p5end` (D6's plan);
  no source of the sets reaches it (task 1.3). 64 levels, the operand
  counted, still compile (case `nesting_64`); the data source is one
  level beyond, as the other data sources of `expr-limits` (tasks.md's
  "66 levels" counted otherwise).
- **The assembler operand** is classed under a wanted Long
  (`exprtyping_classify`); its "Division by Zero" is decided by the
  classes (`p5divcheck`), its value is the pass's value in its class
  (`p5encode`) widened as the evaluation's end widens it (`p5constresult`:
  a Quick rounded down, a Float cut). A Float operation or a minus sign
  on a literal with a point in an operand is "Illegal Constant
  Expression" before (mathffp's library in a constant evaluation), so
  only whole and Quick trees reach the value. A tree the classes refuse
  has no value ("Illegal Constant Expression"); none of the sets.
- **A string in the tree**: each `/` or `Mod` of two constants is classed
  as an evaluation of its own (no destination) and decided as above. No
  source reaches it before another error: `a$=1/(1/2)`,
  `a$=1/(0.1*3*10-3)` are "Type Mismatch" before and after; a numeric
  operand in a string comparison (`If a$="x" AND 1/(1/2)`) is a tree of
  the pass (the comparison is its leaf).
- **A divisor with a shifted constant with a point**: folded since task
  7.2 (D11) like every other constant divisor: `x.f=1/(0.5 LSL 1 - 1)` is
  "Division by Zero" (`0.5 LSL 1` is the Quick 1.0); the original refuses
  `0.5 LSL 1` ("Illegal Operator for Type", measured with `orig195`).
- **Moved from 5.2:** with `p5foldbuild`, `p5foldchain`, `p5known`,
  `p5buildvalue` and the build's divisor value (`p5divbuild`, the `div0`
  field) gone, `p5buildval`, `p5buildval1`, `p5ffpbuild`, `p5ffpbuild1`,
  `p5todaybin` and the fields `bvr`, `bvf`, `bvk` have no caller and go in
  this task (an unused static function warns; `p5buildval` without
  `p5foldchain` would recurse along a chain).

### D7. A lone `Pi`

`#p=Pi` (a constant evaluation) and `Pi` in a folded expression take
`Pi`'s FFP number: in a constant evaluation cut to 3 by `SPFix`'s rule (as
today); in a Float-class fold its FFP number as its exact value (D2.1).
`p5pifold` and `p5hasflt` go.
Changed by #1297 (the user's decision of 2026-12-08, "Ablehnen wie das
Original"): a constant evaluation takes whole values only, so `#p=Pi` is
"Illegal Constant Expression", as in the originals (`const-eval-errors`,
`frac-pi.bas`); the test `const-fold-values-pi` went with it.
`Point: the value of Pi alone or in a fold changes — L1 Unlikely / I3 Observable / E2 Reasoned → Plan`

### D8. What goes and what stays

Goes: `p5today`, `p5todaybin`, `p5buildval`, `p5buildval1`, `p5foldchain`,
`p5known`, `p5ffpbuild` and `p5ffpbuild1` (their FFP walk becomes the
fallback of D2.2, on the pass's tree in the classes' order), `p5pifold`,
`p5hasflt`, `p5buildvalue`,
`p5constbuild`, `p5litbuild`, `p5constkeep`, `p5constsame`, `p5consteq`,
`p5constlowered`, `p5constmodfrac`, `p5raised`, `p5foldbuild`, the refused
branch of `p5constresult` (replaced, D6), the old body of `p5divzero`
(replaced, D5), the `SPFlt`/`SPDiv` calls of `p5encode`'s Float case (R1),
the node fields only they use (the build's value cache `bvr`, `bvf`,
`bvk`; `tt` if its readers outside the block, `reports/slice0.md`, no
longer need it),
`exprfold.c`'s register fold (`exprfold_reg`, `exprfold_binop`,
`exprfold_conv`, `exprfold_value`, `exprfold_divzero`, `exprfold_ffpfrom`
as far as nothing else uses them; `exprfold.c` goes if empty, with
`docs/structure.md`). Stays: `exprarith.c` (the whole, 16.16 and Mod
arithmetic the classes use, #1219/#1223/#1227 by the user's earlier
decisions; `exprarith_dec_ffp` and the new rational conversion), the
classes, the mathffp table `p5mathffp` and `ffpcall` (the fallback, answer
(b)), `p5constresult`'s other branches.

`P5F_BUILD` (a lone constant's leaf code, `constemit`) is not part of the
block and stays: 194 lone constants whose leaf value differs from the
pass's (a whole part under `bit`, a Byte compared with sign extension)
keep the leaf's code (task 1.3). A tree with a pass value whose build
code stays (810 in the sets, mostly a minus sign on a whole literal in a
comparison: `DEFENDER.BB2:409` `k<>-1`, `ZOMBIES.BB2:513`,
`SCROLL.BB2:161`) is the pass's from task 3.1 on: the values written are
the same, the CD executables change.

Findings of task 3.1 (2026-12-07; `reports/slice2.md`):

- **The 810 trees give the same bytes.** The pass writes an absorbed
  minus sign on a whole literal with the same instruction and value as the
  leaf's code; no CD executable, corpus program or site example changed
  (the sentence "the CD executables change" above does not hold).
- **Where the pass has no value** (the coordinator's choice of
  2026-12-07): a lone literal with a point whose FFP value has no exact
  value in the pass (`p5ffpq`: the denominator beyond 2^60, `-2.5E-12`, or
  the value from 2^60 on) is its FFP value with its minus signs, as `Pi`;
  where its conversion to the taken type overflows (`r.l=-9E+18`) it is
  written as its Float and converted at run time; a lone constant taken in
  its leaf's own type, or without a value, keeps its leaf's code; any other
  constant without a value is "Illegal Operand", which no source of the
  sets reaches. The fallback computes a Float `Mod` (the steps of the
  run-time `p5fmod` in C, `p5ffpmod`) and a comparison (`SPCmp` and the
  operator's Scc, `p5cmpfall`).
- **A comparison with an unknown exact difference.** `cv_node` read the
  difference of two Float values that left int64_t as 0, "equal"; with
  D2f's 10^k denominators reachable by 8-digit literals
  (`If 0.12345678=0.12345678*0.22345678` true, the variable form false).
  `exprtyping_constvalue` now reports it as not known (`cv_cmpbad`) and the
  pass compares by the fallback.
- **The lone constant's rule.** A lone constant keeps its leaf's code
  where it is taken in its leaf's type (`p->tt`, the leaf's own type) or
  has no value; task 5.2 decides whether `tt` stays for it.

Findings of task 5.2 (2026-12-07; `reports/slice4.md`):

- **`tt` goes.** Its last reader was the lone constant's rule of
  `p5constapply`; a lone constant's leaf type is read from the leaf itself
  (`p5leaft`: its FFP flag, else its type after the leaf, as
  `p5constresult`'s lone branch reads it), the same value `p5today` gave
  a constant. `p5today`, the field `tt` and the flag `P5F_RAW` (its only
  reader was `p5ffpbuild1`) are removed. `#p=Pi` stays 3 (D7).
- **`exprfold.c` goes whole**, with `exprfold.h` and its host test
  `blitz2_exprfold`: after task 5.1 only `exprfold_ffpfrom` was called
  (a Quick operand of the fallback). Its Quick branch is now in
  `p5ffpfall` (SPFlt of the 16.16 value below 2^24, SPDiv by 65536);
  `p5mathffp`'s table type was `exprfold.h`'s, so the fallback calls its
  two routines `p5spflt` and `p5spop` directly; mathffp through `ffpcall`
  stays (D8). `docs/structure.md` names neither file, so it needs no
  change; the code places in `docs/blitz2/deviations.md` (two rows) are
  updated, the expression documents are task 6.1's.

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
- `first-release` (task 2.5: `defaultdbug` compiled by the port's `blitz2`
  under volamos as a build step): it does not edit
  `tools/lib/volamos/volamos.c` by its tasks, but its build compile would
  use volamos' built-in mathffp. Whether that build gets the port's
  library is that change's choice (Non-Goals here).
  `Point: the defaultdbug build under volamos folds a Float constant through volamos' mathffp — L1 Unlikely / I2 Medium / E1 Assumption → Monitor` (a grep of `archive/sources/dhandler-2.10/` for point literals raises the evidence; for the coordinator)
- No other open change edits these files (`openspec/changes/*`, grep of
  the file names above and of `tools/lib/volamos`, `mathffp`).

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
names it. The port's mathffp.library (task 2.2) lands before the first
task that moves a Float fold (2.3), so every list of a value-moving task
is the same under volamos and in the emulator.

### D11. Slice 5: the fold exceptions (2026-12-08)

The analyst's inventory `reports/fold-exceptions.md` (8d543e34e) listed the
places where a constant subtree is treated differently from its variable
form; the user's answers of 2026-12-08 (round `first-release`) decide five
of them. Each with its quote and the task:

1. **A shifted constant with a point is folded** (task 7.2). Quote: "Ah,
   das mit \"wie eine Quick-Variable\" war in Bezug auf die Problematik,
   dass im Original teilweise (völlig) anders gerechnet wurde, je nachdem
   ob Konstanten oder Variablen involviert waren. Diese Ausnahme kann also
   raus." The answer of 2026-11-25 was about the value (1.5 LSL 2 = 6),
   not about leaving the constant unfolded. `shifts_point`/`p5shpoint` and
   the `p5constresult` branch go; the divisor `0.5 LSL 1 - 1` is "Division
   by Zero" by D5's rule (inventory 1.1; D6's "a divisor the pass does not
   fold" no longer applies).
2. **#978 for a folded value** (task 7.3). Quote: "Auch für Faltungen
   (Recommended)". `If a=$80+$10` as `If a=$90` (inventory 2.10).
3. **A constant with a point as a count or a bit operand is a Quick
   variable** (task 7.4). Quote: "Wie Quick-Variable. ABER: Wenn der
   Nachkommateil nicht 0 ist, dann soll eine Warnung ausgegeben werden".
   It replaces the refusals of the round tree for constants (inventory
   3.1, 3.2); the warning `constfrac`, `Fraction of a constant discarded`,
   in the spec delta `compiler/warnings`. What stays refused: a constant
   that is a Float by 2.6 (`0.1`, inventory 3.3) and a Float variable. A
   shifted left operand keeps its fraction bits, nothing is cut, so no
   warning there (open question 1 below).
4. **Every Float literal is its nearest FFP value** (task 7.5, after 7.1's
   measurement). Quote: "Ja, Option 2 (Recommended)" (to the coordinator's
   statement that option 2 makes `f.f=1.3` and `f.f=1.3+0` equal;
   inventory 2.2). Replaces #1239's "Nur wo alter Weg scheitert" for Float
   readings (D2.3, contradiction 5). A declared deviation, kind B. It
   changes the last bit of the literals that are not exactly a Float and
   so many executables (the CD and the corpus): rule 3 needs a long
   `PREV_INTENDED` list, and the user gave the answer before its size was
   known, so 7.1 measures it first and the coordinator asks again.
5. **The wording of the requirement "A constant expression is computed
   like its variable form"** (spec delta, task 7.6 for the documents).
   Quote: "\"Rundung des Werts\" - mein Satz war nicht absolut gemeint,
   sondern eine Richtung/Ziel. Bei Float/Quick ist es natürlich nicht
   zwingend immer das **letzte** Bit, aber dort will ich natürlich auch
   kleine in der praktischen Nutzung nicht erkennbare Abweichungen
   erlauben." The sentence takes "by the rounding of a written value to
   the variable's type" and says that it is a direction.

Order: 7.1 (measurement, decision point) first; 7.2 to 7.4 are independent
of the answer and of each other except that they edit `exprtyping.c` (7.4
after 7.2: both remove tests of the same helpers); 7.5 after the answer;
7.6 after them; 7.7 the one batch the user wants, against the prev build
of 8d543e34e with the union of the lists. Questions still open for the
user (the coordinator asks):

1. Does the warning also apply to a constant that is the shifted operand
   (`1.5 LSL 2`)? The answer's text names "an operand of a bit operator,
   shift or NOT"; the delta warns only where a fraction is cut (a count,
   an operand of `AND`, `OR`, `EOR`, `NOT`), since a shifted Quick keeps
   its fraction and `1.5 LSL 2` is the exact 6.
2. Is a constant expression with a point as a count (`l ASR (3/2.0)`) and
   a constant subtree under such an operator (`vw AND (vq+0.5)`, where the
   0.5 is not itself the operand) covered by "a constant with a point"?
   The delta says yes for the count and for the subtree (the value is the
   Quick variable's), with the warning only where a constant operand's
   own fraction is cut.

**Findings of task 7.2** (2026-12-08): with `shifts_point`/`p5shpoint`
gone, `folded()` is `exprtyping_isconst` and `p5folded()` is `p5const`;
the `p5constresult` branch for a shifted constant and `p5divcheck`'s "not
folded" case went with them. `blitz2-compiler` 213,872 -> 213,336 bytes
(-536). Measured on the emulator:
- `rb.b=1.5 LSL 2` 6, `(1.5 LSL 2)+3` 9, each the code of the constant it
  folds to (`expr-tsr-shift-point`, case
  `folded_like_its_quick_variable_form`); `x.f=1/(0.5 LSL 1 - 1)` "Division
  by Zero" at its line, before a Function at the end of the expression
  ("Procedure not found" first, as `first-div0-point`); the original
  (`orig195`) refuses `0.5 LSL 1` ("Illegal Operator for Type"), so no
  kind-B row: D5's row covers the family.
- A constant evaluation takes the pass's folded value as every other
  folded tree: the Quick converted to a Long rounded down (`#c=1.5 LSR 1`
  is 0, the Quick .75; `#p5=1.5 LSL 2` 6 as before). Task 7.2's text
  expected "a non-whole value in a constant evaluation stays refused as for
  any non-whole value"; no such general rule exists (`#p1=1.9` is 1,
  `#p8=32767.9` 32767), and the removed branch was the only place that
  refused a non-whole Quick result. Named for the coordinator (open
  point), not resolved by an added refusal.
- Unchanged and named: a negative constant with a point in a constant
  evaluation (`#c=-1.5`, `#c=-1.5 LSL 1`, `#c=-2.0 LSL 1`, `#c=-1.5 AND 3`)
  is "Illegal Constant Expression", in this and the previous commit's
  compiler; `#c=-(1.5 LSR 1)` and `#c=3.5 ASR 1` compile.

Findings of task 7.5 (2026-12-08):

* Two commits, #1294 first: the reader change of item 4 also gives 9E+18
  its value, so a fix commit of #1294 after it would have no code of its
  own. The fix of #1294 therefore comes first as a narrow change (where
  the original's path gives $FFFFFF7F, the literal is read as its digit
  string, `expsat`), and item 4 then replaces the original's path as a
  whole (the `SPFlt`/`SPDiv`/`SPAdd` steps, `dothee`'s `SPMul`/`SPDiv`,
  the table `facts`, `litexactpath`, `expsat`; `litinexact` judges every
  literal by its digit string). The values are those of 7.1's two-line
  measurement; `p5encode`'s lone-literal branch is unchanged.
* SPMul's saturation also reads a literal above the largest Float
  (`9.5E+18`, up to `9.99E+18`) as $FFFFFF7F without an error; the exact
  reading gives "Numeric Over Flow" there (the delta's "A number with a
  point or an exponent is read up to the range of a Float"). It is part
  of the fix of #1294 (test `compiler-exponent-largest-beyond`), named
  for the coordinator: the issue's text names only 9.0E+18 to 9.22E+18.
* `9.0E+18` is no case of the test: the original does not read the
  exponent after a fraction of value 0 (#11, fixed) and refuses the line
  ("Garbage at End of Line").
* The expression matrix' model (`tools/lib/exprmatrix/model.c`,
  `constant`, `pc_float`) read a constant with a point by the original's
  steps; it now takes the nearest Float of the written value (`ffp_near`),
  the same values for every literal of the matrix (no expectation moved).
* `const-fold-values` (`lone_literal`) cannot declare the original's
  $A6666741 as a deviation of `compiler=orig195`: in the test model a
  deviation without `fixed-orig`, `fixed` or `extension` is an open bug
  (label `bug-orig`, `bug_orig_order` fails), and a deviation of kind B
  has no key. The case now checks that the lone literal equals the fold
  of the same literal (true in the port and in the original); the bits
  are checked in `compiler-point-literal-overflow` (`p1_3`, the original
  refuses that test's source) and `const-fold-values-point-literals`
  (`lf2`). Named for the coordinator: the task's "the key of that test
  names the deviation" has no form in the test model.

Findings of task 7.4 (2026-12-08):

* The open questions 1 and 2 above are answered (round `first-release`,
  "Slice 5 item 3: the warning, constant expressions, Float constants",
  "Slice 5: a count with a Quick constant ...", "Slice 5 item 3 covers
  BitTst/BitSet/BitClr/BitChg ..."): the warning only where a fraction is
  cut; constant subexpressions too; a Float constant stays refused; a
  non-constant count with a constant with a point in it is a Quick
  expression rounded down at run time; the bit-number operators included.
* The refusals went: the classes' refusal of a literal with a point as a
  count (`cls_node`), `counts_whole`, the count refusal of `const_type`,
  `float_point`/`has_point_operand` and their three uses; the matrix
  model (`tools/lib/exprmatrix/model.c`) likewise (`tsr_float_point`,
  `tsr_has_point_operand`, the count refusals of `tsr_class` and
  `tsr_shift`). The warning is `exprtyping_constfrac`, called by
  `p5typewarn`; an operand of the inline assembler with such a constant
  stays refused by the build ("Illegal Constant Expression", unchanged), so
  no warning is given there.
* The matrix model held a bit operator's result with a constant Quick
  operand as a Quick (`qfmt`, the CD's `quicktofloat` -0 of #146); the
  port takes the constant's whole part at compile time, so the result is
  whole (measured with the CD's libraries: `rf.f=vw AND 1.5` 0.0 for
  `vw=1000`): only a Quick that is not constant sets `qfmt` now.
* The committed matrix tests were generated again (`exprmatrix expect`):
  the tests of the cells refused after a fix (`compiler-expr-1235-refused`,
  `compiler-expr-1188-refused` with `fixed-orig = 1188`,
  `compiler-expr-1179-refused`) have no cell left and are gone, as are the
  data sources of the regression tests `compiler-expr-refused-*` with a
  constant with a point that is a Quick; those cells are run cells of the
  `compiler-expr-1235-*` tests now, the original's values their declared
  deviations. The host test of the generator takes a count of 0.1 (a
  Float constant) as its example of a cell refused after the change.
* #1182's tests: `compiler-compare-right-operand-refused-const-shift`
  (`fixed-orig = 1182`) gives 1.5 (the original 1.0); the two tests of
  `1.5 AND (l1=l1)` under a Float destination and parameter give 1.0, the
  original's value, so they have no deviation and cannot keep
  `fixed-orig` (the test model needs one): they are the regression test
  `compiler-compare-right-point-and` now.
* `-w none` changes the executable of a compile without `-r` (also of a
  source without any warning, `warn_none.bas`): the setting is part of
  the debugger's executable. The test of "the executable is the same with
  the warning disabled" therefore compiles with `-r` (`warn_constfrac`,
  `warn_constfrac_off`), as `typewarn_r`/`typewarn_off` do.
* Found, not of this task: `BitTst` with a variable under a Long
  destination gives 65535 (`rl.l=a BitTst 2`, `a BitTst k`, `a BitTst qk`,
  `al BitTst 2` with `a.w=5`, `k.w=2`, `qk=2.5`, `al.l=5`), the original -1
  (measured); with a Quick bit number under a Word destination 0
  (`rw.w=a BitTst qk`; the original not measured). The folded
  constant forms give -1. The test of the bit numbers therefore checks
  `BitTst` folded only (the issue for the tests of the four operators
  with variables, round entry "Slice 5 item 3 covers
  BitTst/BitSet/BitClr/BitChg ...").

Findings of #1297 and the issues of slice 5 (2026-12-09; the user's entry
"Task 7.4/#1297 findings: whole values with a point; two port bugs"):

* #1297 (`2e3ca7bb3`): a constant evaluation takes whole values only
  (`p5constwhole`); `#c=1.9`, `#c=Pi`, `#c=32767.9`, `#c=1.5 LSR 1`,
  `#c=3.5 ASR 1`, `#c=-(1.5 LSR 1)`, `MOVEQ #1.5,d0`, `Dcb.b 1.5,0` and
  `z.l=~1.5~` are "Illegal Constant Expression", as in the originals. This
  replaces the finding of task 7.2 above ("`#c=1.5 LSR 1` is 0 ...
  named, not resolved"): the refusal exists now, for every non-whole
  value. #1296 (a negated constant with a point is "Illegal Constant
  Expression" in a constant evaluation, `#c=-1.5`, the "Unchanged and
  named" finding of task 7.2) is closed as moot by #1297.
* A whole value reached through a point stays taken (`#c=2.0` 2,
  `#c=1.5 LSL 1` 3, `#c=4 LSL 1.5` 8, `#c=2.5 AND 1` 0), which the
  originals refuse (all four, measured with blitz2 1.95): the user's answer "Bleibt, als Abweichung erklärt
  (Recommended)"; a kind-B row in `docs/blitz2/deviations.md`, a sentence
  and a scenario in the delta's "A constant evaluation keeps its values
  and errors". No test runs `MOVEQ #2.0,d0`; the row names the sources
  the tests `const-eval` run.
* New issues, none of them fixed in slice 5 (the user: "Ja, zwei Issues
  (Recommended)" for the first two): #1299 (`rl.l=a BitTst 2` is 65535
  under a Long destination, the original -1; bug-port), #1300 (a constant
  evaluation beyond the Long range, `#b1=5000000000000000000.0`, gives 0
  instead of "Numeric Over Flow"; bug-port), #1295 (tests of `BitTst`, `BitSet`, `BitClr` and `BitChg` with
  variables and of their precedence, the finding of task 7.4 above), #1298 (the
  Word counterpart of #978: a Word variable compared with a constant from
  32768 to 65535 never matches, `If w=$9000`; a change of its own).
* Open: the width of #978's comparison for a folded value is measured by
  an analyst (the #978 row of `docs/blitz2/deviations.md` is left as it
  is until that report); the website's expressions page (`site/`) is
  another agent's.

## Size (blitz2-compiler, estimates unless marked)

| Part | Bytes |
|---|---|
| block's closure at 84b23c2a5 (measured, analysis) | -7,748 |
| already taken by 5.4 E3 (estimate, analysis) | +420 to +570 |
| the fallback walk of D2a on the pass's tree, `p5mathffp` kept (B2) | +200 to +400 (E1) |
| D2f: n and k on the literal node, the decimal value in the classes | +50 to +150 (E1) |
| R1 rational to FFP in integers, minus `p5encode`'s mathffp calls | +100 to +250 (E1) |
| D5 A1 | +150 to +300 |
| D6 asm operand by the classes, the error | +100 to +200 |
| net | about -5.5 to -6.5 KB (low confidence) |

The host FFP and the port's mathffp.library are test infrastructure, not
part of `blitz2-compiler`.

## Risks / Trade-offs

- [Values beyond the analysis' sample] → stop rule D1; the inventory and
  the value tests of slice 0 cover the analysis' 56 constant forms, the
  CD's 12, D2.3's forms and the guard of `-1.3*l`.
- [A folded comparison decides differently from its variable form] →
  accepted by answer (d); declared deviations, a kind-B row, value tests
  of both forms (1.1).
- [A point constant is cut to a whole number in a fold] → the guard cases
  of 1.1 (`-1.3*l`, l = 10) and the spec scenario; a change of them stops
  the task.
- [The host FFP or the port's library is wrong outside the 400 reference
  operands] → the reference covers edges, powers of two, Pi, 0.1, 1/3 and
  random patterns; the one-off host/emulator comparison of task 2.2; the
  prev comparisons in the emulator batches run on the ROM.
- [D2f changes types by accident] → the classes keep their rationals and
  decide types as before; only a Float-class literal's value in a fold
  changes; prev lists show every changed executable, and none may grow.
- [The size gain is smaller than estimated] → measured per slice; no gate
  on the compiler's size (it is no result of rule 3), reported.
- [The predecessor moves the code] → re-read the line numbers at the start
  (task 1.0).

## Questions for the user (Decide)

(a), (b), (d): answered 2026-12-07 (round `first-release`, entry
"constant-fold-pass-values: questions (a), (b), (d)"): A1, B2 with a C FFP
for the tests, D2f.

(c) D6 was rated Plan (unreachable by the evidence); it becomes a
question only if the inventory finds a source.

(e) D2.5: the conversion at the consumer. Answered by the user on
2026-12-07 (round entry "constant-fold-pass-values (e): the conversion at
the consumer"): "R1 Ganzzahl-Umwandlung (Recommended)": an integer
conversion of the exact rational to the nearest FFP by `SPFlt`'s rule,
rounded once; mathffp only in the fallback.

## Contradictions (rule 2, named, not resolved)

1. Settled: #1250 against `q=30000.3+0` does not arise under D2f
   (D2.4: the fold's value is #1250's $75304CCC).
2. Spec "A constant expression is computed like its variable form"
   against #1289: `f=1.0/3*3` is $FFFF0040 as a constant (the classes'
   exact Quick quotient) and $FFFC0040 as variables (the run-time quotient
   one LSB low, #1289). The requirement (for its Quick-class part, which
   D2f does not change) holds for it only after #1289; the delta has no
   scenario of that form.
3. Answer (b) ("so lassen, wie es ist": mathffp at compile time) and
   answer (d) ("rounded once at the consumer"): today's conversion through
   `SPFlt`/`SPDiv` is not one rounding; question (e).
4. `single-expression-emitter` D4 and its spec delta keep "the first of
   two errors stays the first"; answer (a) (A1) changes that for one case
   (the `compiler/expression-limits` delta), by the user's answer.
6. Process step 1 and the delta's requirement "the one the previous
   commit's compiler reports" (the errors of constant expressions keep
   their message and line) against the user's answer "Ja, Fehler bei
   exakt 0" (D5): `x.f=1/(0.1*3*10-3)` compiled before and is "Division by
   Zero" now. By the user's answer; a declared deviation (kind B, task
   4.1's row), the delta's scenario written for it. D-044's aim
   (functional BB2 compatibility with the bugs fixed) is not served by
   it: the source the originals compile is refused by a choice of the
   user, not as a bug fix.
5. The spec requirement "Only the Float reading of a constant takes its
   FFP value" ("Read as a Float it SHALL be its FFP value, as before")
   against answer (d): the delta modifies it for a literal inside a
   Float-class fold, resting on answer (d); a lone literal keeps the
   #1239 rule "literals the old path reads ... keep their FFP value bit
   for bit". Named because `f=1.3` and `f=1.3+0` now differ (D2.3).
   Settled by slice 5 (D11) if task 7.5 runs: the lone literal is the
   nearest Float too, and #1239's "bit for bit" is limited to literals
   that are exactly a Float.
7. Slice 5 (D11) against recorded decisions, each by an explicit answer of
   2026-12-08 that replaces it: the refusals of a constant with a point as
   a shift count or a bit operand (round tree, 2026-11-25 "Immer ablehnen
   (Recommended)", 2026-11-28 "Ok, wie empfohlen", 2026-11-29 Q-A, Q-B,
   O1-O3; kept for non-constants and for a constant that is a Float); the
   #1239 rule "literals the original reads keep their value" (D2.3 above)
   for a literal that is not exactly a Float; D-044's aim (functional
   compatibility with the bugs fixed) against both: the original compiles
   `b LSL 2.0` (task 7.4 measures it) and reads `1.3` as $A6666741, so
   the port now differs from the original by a choice of the user, not by
   a bug fix (kind B rows). The main spec has no requirement for #978
   (the rule lives in `docs/blitz2/deviations.md` and the test
   `compiler-byte-const-compare`); the delta adds one that names it.
