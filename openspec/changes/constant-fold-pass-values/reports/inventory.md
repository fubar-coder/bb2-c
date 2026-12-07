# Inventory of the build-value block (task 1.3)

How often each part of the build-value block decides, on main e3f0cc731,
over `ctest --preset all`, `ctest --preset bug-orig` and the CD sources
(`corpus_cd`, part of `all`); and the assembler operands' values by the
classes (design D6).

## For the coordinator before slice 2

- **A refused deep numeric tree: none.** No evaluation of the sets is
  deeper than `P5DEPTH` (numeric or string, `expr-stack`'s chain of 3000
  terms included): design D6's expectation 0 holds.
- **A differing assembler value: none.** Of 164,137 evaluations of an
  assembler operand (16,576 of them in the CD sources), 164,129 have the
  classes' value equal to the value written today, among them every
  operand whose value comes from the build's folds (`CR_CSET`, 1,259) or
  from the refused branch of `p5constresult` (`CR_REFUSED`, 875). The
  other 8 are lone literals beyond the pass's range (`MOVE.l
  #5000000000000000000.0,d0`, const-eval line 89): the classes have no
  value for them, and they take the lone-constant branch (`CR_LONE`),
  which D6 does not replace.
- **`p5litbuild` gives nothing the pass does not also give, except in 4
  decisions where the pass has no value** (task 3.1). Of its 94,369
  decisions, 88,143 equal the pass's value bit for bit, and 6,222 equal it
  in the word that gets written. The 4 others are in `t40_print.bas` line
  66, `f=-2.5E-12`: a minus sign on a literal below 2^-60, where today's
  `p5encode` has no value. "The case for the coordinator" below has the
  details.

## Method

A debug counter, not committed (a scratch diff of `eval.c`,
`exprtyping.c/.h`, `libcall.c`, `eval.h`, `clirun.c`,
`tests/corpus/amiga/tedstub.c` and its `CMakeLists.txt`, and of the
runners' `tests/corpus/runner/util.c`,
`tools/lib/amiga_emulation/amiga_emulation.c` and `_cov.c`):

- Each run of the compiler added a counter per decision and the first
  place where it happened (source and line) to `TEST:cov/p5count.log` in
  an emulator session, or to `CORPUS:p5count.log` under volamos and in
  sessions without `TEST:cov`, when the program ended. Places that
  differ from today's value were also written down one by one.
- The runners appended these files to one host file before they removed
  a work directory or collected the coverage. `AMIGA_EMULATION_COVERAGE`
  was set so that `TEST:cov` exists in every session.
- The source name comes from the job (`tedstub-c`, `blitz2-compiler`).
  The line is `linenumat`, which counts from 0. The examples below give
  the line of the source file, that is `linenumat` + 1.

The prev build was e3f0cc731 itself (`-DBLITZ2_PREV=e3f0cc731`), so
`all`'s prev comparisons checked that the counter build writes the same
executables, files and libraries.

Results of the runs:

- `all`: 2,923 of 2,924 passed. `blitz2_program_start_a1200` failed
  once and passed again when rerun on its own: the load from the other
  agent's parallel tests.
- `bug-orig`: 19 of 26 failed on purpose, as without the counter.
- An earlier run crashed in the counter's own recursion on
  `expr-stack`'s chains of 3000 terms. The counter was changed to walk
  the left operands in a loop, and the counts below are all from the
  second complete run.

Counted: 2,992 compiler processes, of which 12 `corpus_cd` sessions (the CD
sources) and 16 of `bug-orig`. An evaluation compiled on both
passes of a compile is counted twice. A cell compiled in several
configurations is counted once per configuration.

Example places are given as `test file: line`. "matrix" means a source
generated for the expression matrix (`corpus_exprmatrix_*`).

## Counts

All evaluations; the CD and `bug-orig` columns are the parts of the total
from those sets.

### `p5constkeep` (each reason, by caller)

| Reason | From `p5constapply` | From `p5constconv` (`p5end`'s kfold) | Of them CD | Example |
|---|---|---|---|---|
| not kept: relaxed (`p5relaxed`) | 2,944 | 0 | 0 | `compiler-expr-1235-db-*` |
| **kept: the pass has no value** (`!ok`) | 106 | 0 | 0 | `t02_float.bas:8` `NPrint "small ",0.001*0.001` |
| not kept: build type differs from the type taken | 139,509 | 2,770 | 14,802 | `DEFENDER.BB2:7` |
| not kept: same type, value not equal (`!p5consteq`) | 1,390 | 48 | 0 | `compiler-compare-fraction-const`, matrix |
| not kept: Mod with a fraction (`p5constmodfrac`) | 0 | 0 | 0 | - |
| not kept: raised (`p5constlowered`) | 0 | 0 | 0 | - |
| not kept: Pi (`p5pifold`) | 554 | 54 | 356 | `CATHWHEEL.BB2:4`, `LINE_TORUS2.BB2:33` |
| **kept: Float class, not compared** (`p5constsame`'s `cls == T_FLOAT`) | 1,010 | 30 | 12 | const-fold `f8.f=0.1*3*10`; `PGC.BB:67` |
| **kept: a literal under minus signs** | 784,492 | 0 | 100,435 | `DEFENDER.BB2:7` |
| kept: not classed, same type | 0 | 0 | 0 | - |
| **kept: compared equal** (`p5constsame`) | 16,503 | 1,532 | 1,098 | `DEFENDER.BB2:276`, `ZOMBIES.BB2:279` |

Both the Mod and the raised check (`p5constmodfrac`, `p5constlowered`)
are reached only after the type and the value have been compared, and
the sets never get to them as the deciding reason.

### What `p5constapply` writes for a kept constant

| Path | Count | Of them CD | Compared with the pass's `p5encode` value |
|---|---|---|---|
| `p5litbuild` gave the value | 94,369 (calls 794,859) | 3,547 | 88,143 equal; 6,222 equal in the word written; **4 without a pass value** |
| `p5buildvalue` gave the value | 20,979 | 1,110 | 20,817 equal; **128 differ**; **34 without a pass value** |
| the build's code stays (`P5F_BUILD`), a lone constant | 685,885 | 96,808 | 685,691 equal to the leaf's value; 194 differ (below) |
| the build's code stays, a tree with a pass value | 810 | 80 | (computed at run time) |
| the build's code stays, no pass value | 68 | 0 | `t40_print.bas:61` `f=9E+18` |

"Equal in the word written": a Byte or Word taken, where `p5litbuild`
gives the value sign-extended to 32 bits ($FFFFFDC9) and `p5encode` gives
it zero-extended ($0000FDC9). `p5constact` writes the low word (`move.w
#v,Dn`), so the code is the same.

All 20,979 values of `p5buildvalue`, compared with the value D2f gives
(a scratch `p5encode` on decimal literal values with the cross-reduction;
a Float result by `SPFlt`/`SPDiv` of the rational, R2):

- 20,925 equal.
- 8 without a value: the R2 halving sets the denominator to 0, see
  finding 3.
- 46 differ, in 3 forms:
  - const-fold `f8` $C0000142 → $C0000042 and `f9` $AAAAAB40 →
    $AAAA0040, both in D2.4;
  - `0.001*0.001` (`t02_float.bas:8`, `prev-include`) $8637BE2D →
    $8637BD2D. The nearest FFP of 10^-6 is $8637BD2D, so R1 gives the
    same. This one is not in D2.4's table (finding 2).

Most of the 128 today-differences ($FFFE8000 against $FFFE0000: the
build's -1.5 Quick against today's pass value) are equal under D2f.

The 194 lone-constant differences are a lone literal under `bit` (whole
part: 1.5 → 1, $18000 against $10000) and a Byte compared with sign
extension (200 → -56). The leaf's code stays for them (D8: `P5F_BUILD`
is not part of the block).

The 810 trees whose build code stays although the pass has a value are
almost all the minus sign of a whole literal in a comparison:

- `DEFENDER.BB2:409` `If Joyb(0) OR k<>-1 ...`
- `ZOMBIES.BB2:513` `If bloodx(l)<>-1`
- `SCROLL.BB2:161` `If ved<-8`
- and the matrix

Task 3.1 hands these to the pass (`p5constset`). The values written
(-1, -8, ...) are the literal negated, but the code changes in CD
executables: prev list, `corpus_cd_prev`.

### `p5constbuild` (a Float-class constant under a wanted Quick)

| Calls | Value as today's pass (`p5encode(T_QUICK)`) | Value as D2f | Examples |
|---|---|---|---|
| 38 (CD 4) | 0 equal, 38 differ | 24 equal, 14 differ | const-fold `q1.q=0.1*3` $4CCB (D2f $4CCC); `q2` $75304CCC and `q3` $80010007 equal under D2f; `CHECKBOARD.BB2:16` `z1` $1B1562 (D2f $1B13B1), `:17` `z2` $580581 (D2f $580000); `compiler-quick-literal-wrap` `l_one_minus` equal under D2f |

Every value that differs under D2f is a row of design D2.4. Outside them,
`p5constbuild` decides nothing.

### `p5pifold`

| Nodes | FFP walk = the classes' Float value | Differs | Examples |
|---|---|---|---|
| 608 (CD 356) | 596 | 12 (CD only) | equal: `CATHWHEEL.BB2:4`, `TOWERGEN.BB2:13` `unit.q=Pi/160`; differs: `LINE_TORUS1.BB2:31`, `LINE_TORUS2.BB2:33`, ..., `LINE_TORUS6.BB2:234` `ang1=(2*Pi)*(#sc1/#num)`: $80ADFC3E against $809BE43E |

The `LINE_TORUS` rows are D2.4's `ang1.q` row. The classes cut the
Quick-class `#sc1/#num` (4/200) to 1/65536.

### `p5foldbuild` (trees the pass refuses, and the `P5F_BUILD` path)

| Origin | Calls | Folds made | Of the folds CD | Example |
|---|---|---|---|---|
| an assembler operand (`constmode`) | 164,137 | 1,259 | 1,197 | `STARFIELD2.BB2`, `MIKESMAPLIB.BB` |
| deeper than `P5DEPTH` | 0 | 0 | 0 | - |
| a string asked for | 75,347 | **0** | 0 | `a$=...`, `DEFENDER.BB2:7` |
| a string inside (`p5hasstr`) | 31,861 | **0** | 0 | `DEFENDER.BB2:115` |
| from `p5constapply` (`P5F_BUILD`) | 686,763 | 0 | 0 | lone constants |

D6's check holds: `p5foldbuild` folds nothing in a string expression.

### `p5constresult` in a refused tree, and D6

| Branch | Count | Of them CD | Example |
|---|---|---|---|
| folded by `p5foldbuild` (`cset`) | 1,259 | 1,197 | `STARFIELD2.BB2` |
| a lone constant | 162,003 | 14,642 | `MOVEQ #1,d0` |
| **the refused branch** (`p5buildvalue`) | 875 | 737 | `t122_palscreen.bas:16` `JSR -900(a6)`; `ANIM.BB2`, `MIKESMAPLIB.BB` |
| the classes' branch | 0 | 0 | - |
| none | 0 | 0 | - |
| **D6: the classes' value compared** | 164,137 | 16,576 | 164,129 equal, 0 differ, 0 where today has none and the classes have one; 8 lone literals without a classes value (above) |

### `p5divzero`

| | Float handler | Whole handler |
|---|---|---|
| decided (past its guards) | 2,761 | 3,613 |
| value known, not 0 | 2,753 (CD 212) | 3,552 (CD 76) |
| value 0: "Division by Zero" | 8 | 61 |
| not known | 0 | 0 |

Every one of the 69 zero divisors meets A1's criterion for
`binopbuild`: whole constants, operators that cannot cut, every
intermediate in -128..127. The checked tree is at most 40 levels deep.
No divisor that A1's criterion gives as 0 has another value today.

Examples:

- `expr-errors` n008, `expr-tsr-div0-const` n001, `divzero-next-compile`
  (whole);
- `expr-tsr-div0-const` b002/n003, `compiler-constdiv-float` (Float
  handler, whole divisor).

None of them is in the CD.

### The pass's "not known" constants

| | Count | Example |
|---|---|---|
| a folded constant with no value in its class (`p5qval` not ok) | 70 | `t02_float.bas:8` `0.001*0.001`; `expr-div0-notree.test.bas:20` `x.f = 5000000000000000000.0 + 1/1`; `compiler-point-literal-overflow-limit` |
| a value in its class but no encoding (`p5encode` false for another reason) | 0 | - |
| a literal beyond the pass's range (from 2^60, below 2^-60) | 88 | `t40_print.bas:61` `f=9E+18` |

### Float-class folds and D2f's fallback

A fold here (a node that is not a lone literal) holds at least one
Float-class literal with a point. The decimal value is the reader's
digits: `decsig * 10^(litexp - litdigits + decdropped)`, with its "rest"
bit. The arithmetic is `rq_op` with and without the cross-reduction.

| | Count | Of them CD | Example |
|---|---|---|---|
| Float-class folds | 1,178 | 14 | const-fold `f8.f=0.1*3*10`; `PGC.BB:67`, `SIN.BB:8` |
| unknown today, known with D2f | 30 | 0 | `t02_float.bas:8` `0.001*0.001`; `expr-div0-notree.test.bas:20` |
| **D2f's fallback without the cross-reduction** | **0** | 0 | - |
| **D2f's fallback with gcd(a.n,b.d), gcd(b.n,a.d)** (for `/`: gcd(a.n,b.n), gcd(a.d,b.d)) | **0** | 0 | - |
| the same with + and - over gcd(a.d,b.d) as well | 0 | 0 | - |
| of them: a literal without exact digits (more than 19, "rest") | 0 | 0 | - |
| of them: a literal beyond int64 (n·10^k) | 0 | 0 | - |
| of them: an operation beyond int64 | 0 | 0 | - |
| of them: a Float-class division by an exact 0 (D5) | 0 | 0 | - |
| a fold with a literal written with an exponent | 32 | 0 | `warn_longwrap.bas:16` `r=1e5*1e5` |

A lone literal is not counted. Its reading stays, D2.1. In the first run
lone literals were counted by mistake: then 16 "fallbacks" appeared,
`#b2=0.0000000000000000001`, whose 10^19 is beyond int64.

## Findings

1. **The fallback (D2.2) is reached by no source of the sets**, with or
   without the cross-reduction. Its forms are in task 1.1's tests only:
   `1E-6*1E-6*1E-6*1E-6`, a literal of more than 19 digits in a sum.
   Task 2.4 therefore moves no value of the sets. Its prev list will be
   empty unless 1.1's new sources reach it.
2. **`0.001*0.001` moves 1 LSB under D2f and is not in D2.4's table.**
   `t02_float.bas:8` in `corpus`, and `prev-include`, go from
   $8637BE2D (the build's FFP product of two FFP 0.001) to $8637BD2D,
   the nearest Float of 10^-6, under both R1 and R2. Task 1.1 calls
   `0.001*0.001` an "overflow form". Under D2f it is exact (10^-6), so
   it takes no fallback. Today the pass has no value for it (FFP
   denominators), and the block keeps the build's value. Its expectation
   in 1.1 and the `corpus` row of `t02_float` (it prints the value)
   should be checked in task 2.3.
3. **R2 cannot convert some values that D2f knows.** `p5encode`'s Float
   case halves numerator and denominator until both fit 32 bits, and
   then has no value when the denominator becomes 0:
   - `warn_longwrap.bas:16` `r=1e5*1e5`: 10^10 / 1;
   - `expr-div0-notree.test.bas:20` `5000000000000000000.0 + 1/1`.

   These are the 8 cases "without a value" above, and some of the 34
   where today's pass has none. R1, which task 2.3 is written for, needs
   to cover a whole value beyond 32 bits (to the nearest FFP).
4. **Exponent literals.** The reader keeps the digits and the exponent
   of a literal written with E (`decsig`, `litexp`); the scratch read
   them for all 32 folds with such a literal. If task 2.3 gives these
   literals no exact value (the design's point under D2.7), these 32
   folds of `warn_longwrap` and `blitz2_bundle_11` (the second at line
   144 of its generated source) take the fallback. Otherwise none does.

## The case for the coordinator (task 3.1)

`p5litbuild` decides only where the pass has no value: 4 decisions, of
`t40_print.bas:66` `f=-2.5E-12` (`corpus`, `corpus_runerr`). The literal
is beyond the pass's range (below 2^-60), so `p5qval` is not ok and
`p5encode` returns FALSE before it reaches its literal branch. That
branch would give the literal's FFP value with its minus sign without
`p5qval`. `p5litbuild` gives that value today.

The other places where the block writes a value although the pass has
none are the ones task 3.1 also needs a rule for:

- `p5buildvalue` (34);
- the build's code (68, `f=9E+18`).

Under D2f with R1, `0.001*0.001`, `1e5*1e5` and `5000000000000000000.0 +
1/1` get a value. The literals beyond the range keep only their FFP
value: `f=9E+18`, `f=-2.5E-12`, `rf=9223371487098961920.0`. In
`compiler-point-literal-overflow-limit`, `rf=...` is a lone literal and
is not affected.

## Contradictions with the design

None of the design's expectations is contradicted:

- D6: no deep tree is refused; no assembler value differs; nothing is
  folded in a string expression.
- D2.4: the values of `p5constbuild`, `p5pifold` and `p5buildvalue` that
  D2f changes are its rows (const-fold q1, f8, f9, CHECKBOARD z1/z2,
  LINE_TORUS1-6).
- D5/A1: every Division by Zero of the sets is A1's immediate case.

Additions, not contradictions:

- `0.001*0.001` (finding 2) should be added to D2.4's list.
- D2.7's remark that the cross-reduction "decides how often the fallback
  is taken" does not apply over the sets: the fallback count is 0 either
  way (finding 1).
