# Design: type-system-rework

## Context

The typing pass `programs/blitz2/src/exprtyping.c` types every operation by
rule P+ (#1216, archived change `expr-tree-5-operand-typing`) and its
follow-ups (#1221-#1228): the wanted type (destination, parameter, index)
sets the format of intermediates (16.16, 48.16, whole at once for a `/`
under a Long), a constant subtree is typed by `const_flow` (the original's
"type so far"), and the code generator (`eval.c`) keeps the first build's
code for a constant when `p5consteq`/`p5constapply` see the same type.
`exprfold.c`/`exprarith.c` fold constants, `libs/compilerlib/compilerlib.c`
holds the 48.16 routines (D-027: any change there is acceptable, named).
The matrix model `tools/lib/exprmatrix/model.c` is the independent oracle of
the matrix; its port side is wrong for several constant shapes (#1232).

The user's decisions that this change writes down (rounds/tree/decisions.md,
quoted there; read by heading, not reworded here):

- "2026-11-27 Rework of the whole type system (direction)" (active,
  direction; details open)
- "2026-11-27 Type system rework, round 1: width, constants, whole division,
  conversion" (active; the width rule, said as a leaning, is confirmed by
  "type-system-rework Q9, Q12, Q6, Q8", Q6)
- "2026-11-27 Type system rework, round 2: bit operators, shifts, overflow,
  no destination" (the no-destination rule confirmed in round 3)
- "2026-11-27 Type system rework, round 3: comparisons, point constants, the
  shift exception, AB3"
- "2026-11-27 Type system rework, round 4: the shift exception's reach;
  planning"
- "2026-11-27 Type system rework, round 5: LSR vs LSL in the shift
  exception"
- The answers to the planning questions: "2026-11-27 type-system-rework
  Q9, Q12, Q6, Q8", "... Q1, Q2, Q4, Q7", "... Q3, Q5, Q10, Q13-Q15, Q17",
  "... Q11, Q16, Q18, Q19, Q20" and "2026-11-27 type-system-rework: shift
  widths" (all active), and the answers to the Q12 classes:
  "2026-11-27 type-system-rework Q12 classes" (A, B, C1, C3, D, E, J
  adopted, each a named exception replacing the answer named with it; F
  not adopted) and "2026-11-27 type-system-rework N1, N2".
- The answers to the interaction questions: "2026-11-27 type-system-rework
  I1–I3", "... I4" to "... I8", "... I9 and exception warnings", the
  answer to conflict item 29: "2026-11-27 type-system-rework conflict item
  29 (destination influence)", and "2026-11-27 type-system-rework
  warnings: scope, names, volume" (all active).

Issues: #1235 "[blitz2] The operand-only type system" (enhancement,
compiler) tracks the change; #1236 is the constant shift beside a Quick
(bug-port, shift-print/report.md option A, closed by task 3.4).

## Goals / Non-Goals

**Goals:** one type system for constants and variables, independent of the
destination and of the order of operands; the rules as a spec with values;
every replaced decision, requirement, doc line and test named; the cost
measured and kept low by value-keeping optimizations; AB3 mode the same.

**Non-Goals:** FFP arithmetic itself, string operators, functions (`Int`,
`Abs`, `Frac`, library commands take their argument by its type), new
types, the expression limits, the runtime error checks of indexes.

## Decisions

### 1. The rules (spec delta, requirement by requirement)

| Rule | Source (heading, 2026-11-27) | Spec requirement |
|---|---|---|
| destination only converts | direction | "The destination does not change the computation" |
| whole ops one step wider, cap Long; unary minus too | round 1 (width), Q6 "Bestätigen, beides" | "A whole-number operation is one step wider than its operands" |
| Quick ops in 48.16, cap 48.16 | round 1 (width) | "An operation with a Quick is computed in 48.16" |
| Float operand -> Float | direction (upcasting) | "An operation with a Float is computed in Float" |
| whole constant smallest type, no DEFTYPE; `-8` a negation (a Word) | round 1 "(c) kleinster Typ", N2 "Negation" | "A whole constant takes its smallest type" |
| point constant a Quick only when exact or beside a Quick, else Float | round 3, Q8 "Quick nur wenn exakt" | "A constant with a point is read by its operands" |
| whole `/` towards zero | round 1 "Auf null hin" | "A whole division rounds towards zero" |
| whole `/` at the top or reached through `+ - * /` and unary minus under Quick/Float keeps its fraction, every operand combination; under a Float a Float quotient | Q9; Q12 C1 "Ja, für alle"; I3 A; I4 B | "The whole-division exception under a Quick or Float destination", "A divisor 0 of a quotient that keeps its fraction" (derived from C1 and Q4) |
| whole `/` beside a Quick-class operand (variable, Quick subtree, Quick constant; not a Float) keeps its fraction | Q12 C3; I1 A | "A whole division beside a Quick keeps its fraction" |
| under a Float destination the top operation with a Quick runs in Float; a point constant there read as a Float | Q12 D "Float reicht oben hinein"; I2 A | "The top operation under a Float destination runs in Float" |
| 48.16 `*`, `/` cut down | Q1 "Immer abrunden" | "An operation with a Quick is computed in 48.16" |
| floor Mod | Q2 "Floor" | "Mod takes the sign of the divisor" |
| `/` and `Mod` by a run-time 0: the division trap for every type; a constant 0 the compile error | D1/D7 "Trap für alle Typen" (replaces Q4's run-time values) | "A division or Mod by a run-time 0 raises the division trap" |
| D only at an arithmetic top operation; D and E not through a unary minus | D2 | "The top operation under a Float destination runs in Float", "A shift at the top under a Quick destination" |
| a unary minus does not change a point constant's reading; a Quick reading is the FFP value cut down | D3; planner's P1 (section1-decisions.md) | "A constant with a point is read by its operands" |
| C3 at arithmetic operators, Mod, `^`, comparisons, not at bit operators and shifts; with C1 under a Float the Float quotient | D4; I3 | "A whole division beside a Quick keeps its fraction", "A whole division reached by two exceptions under a Float destination" |
| Quick and Float parameters take the exceptions like a destination | D5 | "Only the named exceptions depend on the destination" |
| `NOT` one step wider, of a Quick a Long | D6 | "A whole-number operation is one step wider than its operands" |
| conversion: a Quick rounds down, a Float towards zero (SPFix); B/W/L wrap, a Float beyond the Long range too; to a Quick a whole value wraps (the whole number modulo 65536), a 48.16 or Float value saturates, a Float cut towards zero to 1/65536; `Data.b` with a point as a Float | round 1, Q12 B "Float auf null hin", round 2 "Umbrechen", direction, I7 A, I8 A+C; "2026-11-29 type-system-rework: Q12, a whole value converted to a Quick wraps" (option (d)); "2026-11-30 type-system-rework: review 1's questions" (a Float to a Quick) | the three conversion requirements |
| bit operators whole; Float refused | round 2 (option 1), Q17 "Weiter verweigern" | "Bit operators take whole operands" |
| Quick: LSL/ASL/ASR in 48.16, LSR on 16.16; whole: LSR/ASR own width, LSL/ASL a Long; count whole | round 2, Q15 "48.16", Q14 and F "Eigene Breite", Q12 A "LSL immer Long" | "A shift keeps the type of its left operand" |
| shift exception under a Quick: at the top or through `+ -`; right shifts on the 16.16 bits, beyond the range in 48.16; left shifts a Long; a left shift that is the whole expression (whole or Quick operand) wraps, one in a sum converts as the sum (a whole sum wraps, Q12 of 2026-11-29; a 48.16 sum saturates) | round 3-5, Q13, N1 "16.16, außerhalb 48.16", Q12 E "Shift durch + -", Q12 J "LSL unter Quick umbrechen", I5 A, I6 B, I9 A | "A shift at the top under a Quick destination", "A left shift at the top under a Quick destination wraps" |
| the destination reaches in only through the named exceptions (a closed list) | conflict item 29 "Richtung + Ausnahmeliste" | "Only the named exceptions depend on the destination" |
| each exception place warns, one name per exception; `longwrap`, `datafrac`, `quickwrap` (Q12 of 2026-11-29: a whole constant that loses bits in the wrap to a Quick; a `$`/`%` pattern of 16 bits does not warn); editor none (decision 2026-11-29), console all | I8, I9 (warnings), "warnings: scope, names, volume" | compiler/warnings delta |
| no destination: Quick / Long / Float | round 2 (counter-proposal), round 3 "Ja, so" | "Without a destination ..." |
| comparisons on the full value; result a Word | round 3, Q5 "Word, wie Original" | "Comparisons compare the full value" |
| folding = variable form | direction; "Constant shift beside a Quick ..." | "A constant expression gives the value of its variable form" |
| AB3 the same | round 3 "Ja, dieselbe Regel" | "Both compiler modes follow the rework's rules" |

The coordinator's equivalence note (round 1) holds and is used: with the
cap at Long, the whole `+ - *` give the exact value modulo 2^32, so every
whole `+ - *` can be computed as a Long operation with wrap; `/`, `Mod`,
comparisons and the shifts need the true width (right shifts in the
operand's own width, left shifts one step wider: "shift widths").

### 2. Implementation shape

- **One rule table, three users.** The typing pass (`exprtyping.c`) gives
  each node its class (whole width, 48.16, Float) from its operands only; a
  node gets the wanted type only at the root (conversion) and for the named
  exceptions (the whole-division exception, the shift exception with J, the
  top operation under a Float); where an exception changes a node's type,
  the pass raises its warning (`ext_warning`, compiler/warnings delta;
  editor none, console all). `const_flow`, `const_fetch`'s "type so far" cases, `has_long`,
  `frac_side`, the wanted-type parameters of `typed()` and the A1/E
  special cases go. The fold (`exprfold.c`, `exprarith.c`) computes a
  constant subtree with the same table (whole as int32 wrap, 48.16 as
  int64 with the cut of Q1, Float as today's FFP fold), so folding is the
  variable form by construction (closes #1225, #1229, #1230, #1233, the
  constant shift). `p5consteq`/`p5constapply` compare the value, not only
  the type (shift-print/report.md, point 1).
- **Code.** Whole operations: the narrow 68000 code where "Optimizations"
  below allows it, else `ext` + Long code. 48.16: the existing pair
  representation (low 16.16 in one register, the upper 32 bits in the
  other, the user's remark of 2026-11-24 on the C7 format), the existing
  compilerlib routines (`q48add` .. `q48trunc`), new: a saturating 48.16 ->
  Quick conversion, a 48.16 -> no-destination conversion (Quick / Long /
  Float at run time); a Float -> whole conversion stays the library's
  `SPFix` towards zero (B) except beyond the Long range, where the value
  cut towards zero wraps (I8). 16.16 code stays only where it is
  value-identical (below).
- **Print and untyped parameters** take the converted value in the form
  the run-time test chose (a Quick, a Long or a Float), by the existing
  print routines of each type.

### 3. Optimizations that keep the value

A narrow form is used only when it gives the rules' value for every operand
value (spec "Optimizations keep the value"):

- **Narrow whole code.** `+`, `-`, `*`, `NOT`, `AND`, `OR`, `EOR`, `LSL`/
  `ASL` modulo 2^n give the low n bits of the exact value. So under a
  wrapping destination of n bits (Byte 8, Word 16) a chain of these
  operators on operands of at most n bits runs in n-bit code:
  `x.b=b1+b2+b3` in Byte code (44 for 100+100+100). Not for `/`, `Mod`,
  `LSR`, `ASR`, comparisons, a Quick/Float destination or no destination;
  there a range bound may still allow it (`NPrint b1+b2+b3`: at most 381,
  Word code; `w*v` one `MULS.W` gives the Long).
- **Reordering whole and Quick terms.** For a sum of whole terms W and Quick
  terms Q under a whole destination, `floor(W+Q) = W + floor(Q)` because W
  is whole, and the wrap is modulo 2^n: `b1+q1+q2+b2+b3` under a Byte is
  `b1+b2+b3 + floor(q1+q2)` in Byte code, and `q1+q2` may even run in 16.16
  (its integer part modulo 2^16 is enough for n <= 16). Conditions: only
  `+` and `-` between the groups; whole destination with wrap of n <= 16
  bits for the 16.16 Quick part (n = 32 needs the 48.16 Quick part); not
  under a Quick destination (saturation is not modular), not without a
  destination, not across `*`, `/`, `Mod` or a comparison.
- **16.16 with an overflow test under a Quick destination.** One `+`/`-`
  of two Quicks whose result is converted to a Quick: the 16.16 add with a
  `BVS` to the saturation gives the 48.16-then-saturate value (+6 cycles).
  A chain needs the exact intermediates (`q*q-q*q` may come back into
  range), unless every intermediate is shown in range; the user's 64-bit
  pair with the fast path "upper part = sign extension" applies there.
- **Whole-valued Quick at run time** (the 4.3 fast paths: `q48divw`,
  `qqmult` with a whole factor, a whole Quick divisor): kept where they
  return the exact rule value; a fast path that gives a less exact value
  than the rule is changed or removed (Q20 "Immer exakt").

### 4. Plan and Monitor choices (the planning agent's, for the coordinator-decisions file)

- **P1 (Plan):** "untyped parameters" are the places where the pass has no
  wanted type today other than the comparison places: `Print`, `NPrint`,
  `Str$` and library parameters typed "any"; `If`, `While`, `Until`,
  `Select`/`Case` and comparison operands compare the full value. Reason:
  the counter-proposal names "bei unbekanntem Datentypen", round 3 names
  comparisons and If; the code's no-type places are exactly these.
  Point: the list of no-type places — L1 Unlikely / I3 Observable / E2
  Reasoned → Plan.
- **P2 (Plan):** saturation gives $7FFFFFFF above and $80000000 below the
  Quick range (the largest and smallest 16.16 values). Point: saturation
  bounds — L1 Unlikely / I3 Observable / E2 Reasoned → Plan.
- **P3 (Plan):** the old tests of the replaced rules are rewritten to the
  new values in the commit of the rule they test, with the before value in
  a comment (expr-top-div-trunc, expr-q48-cut-down, expr-q48-paths,
  compiler-quick-long-arith, compiler-operand-order, compiler-pow-negative-
  base, expr-constmod-right/-larger/-exact, compiler-array-later-index's
  shift case, the `Mod` tests of #1197/#1198, and the matrix by
  regeneration). Point: test rewrite instead of new
  tests beside them — L2 Possible / I2 Medium / E2 Reasoned → Plan.
- **P4 (Monitor):** the measurements below come from a one-off evaluator of
  the new rules (D-002 addition: scratch analysis), not from the model; task
  1.3 repeats them with the model's new rule set. Point: evaluator
  differences to the model — L2 Possible / I1 Low / E3 Proven (spot-checked
  on the emulator, table below) → Monitor.
- **P5 (Monitor):** requirements of `compiler/expression-types` whose values
  do not change stay untouched (the exact Long/Quick compare, booleans in
  both modes, AB3 power, the index low word and index code size,
  comparisons as right operands, NOT/AND under a
  Quick, negative constants under a Quick); `testing/expression-matrix` has
  no requirement change (its rule "the expected value comes from a recorded
  rule" is met by the new rule set). Point: spec scope — L2 Possible / I1
  Low / E2 Reasoned → Monitor.
- **P7 (Plan):** the folding commit (task 3.4) fixes #1225, #1229, #1230,
  #1233 and #1236 (the constant shift beside a Quick) together (one `Fixes` line and one
  `fixed = N` test each): one rule table makes all of them the variable
  form at once; round 4 folded the series ("one commit per issue") into
  the change. Point: one commit for five bug-port issues — L2 Possible /
  I2 Medium / E2 Reasoned → Plan.
- **P6 (Monitor):** the precedence of `MOD` (above `*`/`/`) and of `NOT`
  (the rest of the expression) is unchanged; the measurements use it.

## Measurements

Method: a one-off evaluator of the decided rules (all answers of
2026-11-27) over (a) the typed CD expression dump of the expr-tree-5
analyses (27,899 expressions of 724 sources, 60 value sets each, 20 of
them non-negative; `cd.values` of f3-narrowing with the model's `P+` =
the current port and `orig` = 1.95), (b) the committed matrix sources,
(c) the hand-written tests. Data and scripts:
`~/.local/share/bb2-c-work/type-system-rework/` (`scripts/tsr2.py`,
`cdrun2.py`, `classes.py`; `data/cd2.pkl`, `data/q12-places.tsv`).
Before-values confirmed on the emulator (port at 82ee59f73 with the C
libraries, 1.95 with the CD's; `data/emu-values.txt`):

| # | Line (values) | Port now | 1.95 | New (before the Q12 classes) |
|---|---|---|---|---|
| P01 | `x.q=1/16` | .0625 | .0625 | .0625 (top `/`) |
| P02 | `x.q=w/9` (w.w=200; TRIPLANES.BB2) | 22.2222 | 22.2222 | 22.2222 |
| P03 | `x.q=(2*f)*(4/200)` (f.f=108; LINE_TORUS2.BB2:33) | 4.32 | 4.32 | 0 (class C) |
| P04 | `x.q=q-(w/2)` (10.5, 7; ISOBLASTER.BB:80) | 7 | 7 | 7.5 (class C) |
| P05 | `x.w=(q+(w/2))-2` (149.75, 135; INTUITOOLS2.BB:69) | 215 | 215 | 214 (class C) |
| P06 | `x.f=q/100` (20.875) | .20875 | .20875 | .2087402 (class D) |
| P07 | `x.f=(q/360)*(2*f)` (194, 85) | 91.6111 | 91.6111 | 91.6095 |
| P08 | `x.l=q ASL 4` (139.375) | 2224 | 2224 | 2230 |
| P09 | `x.w=q/2` (-139.125; PLAYBACK.BB2:13) | -69 | -70 | -70 |
| P10 | `x.b=b*0.8` (b.b=-29; EXPLORER1.4.BB:1540) | -23 | 0 | -24 (class B) |
| P11 | `x.l=-1.5` | -1 | -1 | -2 (class B) |
| P12 | `x.l=f` (f.f=-2.5) | -2 | -2 | -3 (class B) |
| P13 | `x.q=(q+w)-((l LSR 3)-m)` (QUIKASM.BB2:3063) | 182.875 | 182.875 | 183 (class E) |
| P14 | `x.q=-1/w` (w.w=7; AGA_FADE.BB2:47) | -.1429 | -.1429 | -.1429 ($FFFFDB6D, cut down) |
| P15 | `NPrint 100000+q` (1.5) | 100001 | 100001 | 100001.5 |
| P16 | `NPrint w LSR q` (3, 2.5) | .75 | .75 | 0 |
| P17 | `x.l=l*0.1` (100) | 10 | 10 | 10 |
| P18 | `x.q=b+100000` (3) | $86A30000 | $86A30000 | $7FFFFFFF |
| P19 | `If 1.5/l` (100000) | true | true | false |
| P20 | `x.l=(l/3>3.2)` (10) | -1 | 0 | 0 |
| P21 | `x.q=100000 LSR 2` | 25000 | 25000 | 25000 |
| P22 | `x.q=q+q` (20000) | $9C400000 | $9C400000 | $7FFFFFFF |
| P23 | `NPrint w+w` (20000) | -25536 | -25536 | 40000 |
| P24 | `x.l=q LSR 2` (-8) | 1073741822 | 1073741822 | 16382 |
| P25 | `x.q=f/10` (f.f=-144) | $FFF1999A | $FFF1999A | $FFF19999 |
| P26 | `x.l=q/2*2` (7.5) | 6 | 6 | 7 |
| P27 | `x.l=i/2*2` (i.l=7) | 6 | 6 | 6 |

The model's `P+` and `orig` values agreed with the emulator on every line.
The column "New" holds the values of the rules before the Q12 classes and
the answers I1-I9; P03-P06 and P10-P12 change with them (classes C, B, D;
P12 is -2 by B). The final values are those of the spec scenarios; task
1.3 recomputes this table with the model.

Final numbers, with every answer including the adopted Q12 classes and
N1, N2 (`scripts/tsr3.py`, `cdrun3.py`; `data/cd3.pkl`,
`data/final-away.tsv`, `data/final-classes.txt`):

**CD against the port today.** 1,668,952 (expression, value set) pairs
evaluated; 21,070 change (1.3 %) at 468 places, 205 places at values that
do not overflow, 83 at non-negative values.

**CD against 1.95** (the user's measure for Q12, "gemessen an den uns
vorliegenden Beispiel-Programmen"): 26,052 pairs differ from 1.95. 188
places move away from 1.95 where the port agrees with it today (74 at
non-negative values, in 45 files; before the Q12 classes: 337 and 169);
149 of the 337 come back. 102 places differ from 1.95 today and still do.
The 188 by class (section "Q12"): G (the 48.16 cut, one 1/65536 step) 80
fully and 55 partly (40 at non-negative values), F (not adopted) 17 (none
at non-negative values), C1/C2 partly 11 (8; their quotient's last step,
class G), H 7 (3), J 4 (4; see I6), B partly 5 (3), K 2 (0), I 1 (0), C
partly 1 (0), other 5 (3).

**With I4 B** (the C1 reach through `/` and unary minus;
`i4-option-b-impact.md`): 26 more pairs evaluable (an inner whole quotient
no longer gives a `/0`), 147 fewer pairs differ from the port and from 1.95
(20,923 and 25,905), at three places under a Float destination
(FILEREQUESTER.BB2:11, AGAFADESDEMO.BB2:356 and :380); none moves away.
The matrix and the hand-written checks do not change. The place counts
above are recounted by task 1.3. Emulator: `(7/2)/2` 1.75, `7/(1/2)` 14,
`-(7/2)` -3.5 under Quick and Float, port and 1.95 alike.

**Matrix.** 30,591 cells of the committed sources evaluated (7,130 string
or index cells and cells without a scalar expectation skipped); 2,233
change. By operator: `Mod` 536 (floor Mod), `^` 452 (the evaluator's exact
power differs from `SPPow` in the last bit: many of these are the
evaluator's, to be recounted with the model in task 1.3), `+` 196, `LSR`
192, `-` 180, `*` 160, `/` 106, `LSL`/`ASL` 156, bit operators 224, `ASR`
42, unary 21; 32 newly refused (a shift count with a point). List:
`data/matrix-changed3.tsv`. The named cells and classes are regenerated by
the model's new rule set (task 6.1).

**Recounted with the model (task 1.3).** `exprmatrix candidates` with the
column `TSR` (`EM_RULES_TSR`, model.c "the rules of type-system-rework",
written from the spec delta), against the model's `P+` and `orig` columns,
with the comparison tolerances of `cdrun3.py`:

* *The table above:* every line P01-P27 by the rules, the spec's values where it names the line (P03 4.3176
  and P07 91.6095: the C1 quotient and the Quick subtree below the top are
  cut down to 1/65536, class G; P10 -23 by B; P12 -2; P13 182.875 by E).
* *CD* (the same input as above: `cdall.exprs.tsv` of div-const-rounding,
  which agrees with `expr-tree-5-rules/data/cd.cases`; the 3.7 copy of
  `cd.cases` has other address constants): 1,668,858 pairs evaluated
  (5,080 not known to the model: a `^` whose result the model cannot give,
  2 a division trap). 20,558 pairs change against the port (above, with
  I4 B: 20,923), 25,554 differ from 1.95 (25,905). The difference is four
  causes, each a change of the evaluator or of a later answer, none of
  the rules: J -390 pairs (the planner's set before I6 B saturated a Quick
  left shift; I6 B wraps it), I4 B -147 (as counted above), `^` beyond
  FFP's range -155 (the evaluator wrapped `2^71`, the model does not know
  `SPPow`'s overflow), and two the evaluator's tolerances hid: a Float
  division by 0 under a Float destination +118 pairs at 39 places (value
  sets with a divisor 0: the model gave the saturated infinity
  $FFFFFF7F/$FFFFFFFF and 0 for the port and 1.95, which both raise the
  division trap there; see task 1.5 below) and a 48.16 quotient printed one
  step lower +62 pairs (class G, -2.8323 for 1.95's -2.8322, within the
  evaluator's print tolerance). Places changed against the port: 501
  (above: 468), 240 at values that do not overflow (205), 84 at
  non-negative values (83); without the 39 places of the Float division by
  0: 465 and 204.
* *Places that move away from 1.95 where the port agrees today:* 226 (78
  at non-negative values, 50 files; above: 188, 74, 45). By class, 184 of
  them are the evaluator's places with the same class: G 80, part G 55, F
  17, part C1+C2 11, H 7, other 5, K 2, part B 2, part B+G 2, part B+C2 1,
  part C1+C2+C3 1, I 1. The class J (4) comes back to 1.95 (I6 B). 42 are
  new: the 38 places of a Float division by 0 under a Float destination
  (crashes in both compilers, see task 1.5 below) and 4 places of class G
  under Print (ABALL2.BB2:137, BSPREAD.BB2:27, :434, :536). Places that
  differ from 1.95 today and still do: 109 by the model (no place moves
  away, a non-overflowing pair differs from 1.95 under both the port and
  the rules); the evaluator counted 102.
* *Matrix* (`tests/corpus/tests-exprmatrix/matrix.txt`, every cell without
  a string; the model's `P+` against `TSR`): by operator `Mod` 536, `+`
  196, `LSR` 192 (8 of them newly refused), `-` 180, `*` 160, `/` 116, `LSL`
  and `ASL` 156 (16 newly refused, 28 index cells), bit operators 224,
  `ASR` 42 (8 newly refused), unary 21: the evaluator's counts except `/`
  (+10: `1.5/100000` prints 0 and `1000/1.5` 666.6667, within the
  evaluator's print tolerance, and two `If` cells it skipped). `^`: 58 cells
  change, 871 are not known to the model (a power converted to a whole
  number or a Quick is known only far from a step). Not counted above: the
  Float-destination cells of the bit operators and shifts that P+ refuses
  and the rules compile (1,696 cells: a whole operation converted to
  Float), and 156 more index cells (`LSR`, `Mod`, `^`, the later index).

**Recounted after the answers D1-D7 and P1 (task 1.5).** The model's `TSR`
set follows the answers (section "Answers to the readings of the model
(task 1.1)"); its `P+` and `orig` columns give the emulator's values of
section1-decisions.md (#1232): a Float division by 0 raises the division
trap in both compilers (the model gave 0), and a point constant read as a
Quick is the FFP value of its text cut down in both (`x.q=q+30000.3`
$75314D00; P+ gave $75314CCC). A Long division by 0 of a negative dividend
stays as it was: +2147483647 by the CD's library (`orig`; the model gives
the same for the port with the CD's libraries, the planner's probes ran
mostly as port/cd), -2147483647 by the port's C library (`P+`; #200, as
`exprarith` and its host test `blitz2_exprarith`, which fails if P+ gives
+2147483647). The committed matrix tests do not change. Same input, tolerances and place counts as task 1.3; a pair
where one side raises the division trap and the other has a value is
counted apart from "away from 1.95" (D1/D7: a crash that becomes a value,
or a value that becomes the trap):

| Measure | Task 1.3 | Task 1.5 |
|---|---|---|
| Pairs evaluated (5,080 `^` not known to the model) | 1,668,858 (2 traps left out) | 1,668,860 |
| ... the rules raise the division trap | 2 | 272 (149 where 1.95 and the port trap too, 123 where both have a value) |
| Pairs changed against the port | 20,558 | 20,512 (123 a value that becomes the trap) |
| Pairs differing from 1.95 | 25,554 | 25,472 (123 a value that becomes the trap, none a crash that becomes a value) |
| Places changed against the port | 501 | 459 (9 only by a value that becomes the trap) |
| ... at values that do not overflow | 240 | 204 |
| ... at non-negative values | 84 | 77 |
| Places moving away from 1.95 | 226 / 78 / 50 files | 186 / 68 / 44 files |
| ... a 1.95 value that becomes the trap, at a value that does not overflow | (not counted) | 1 (GORNY3DLIB.BB2:1670, a Long `/` by 0) |
| Places differing from 1.95 today and still | 109 | 109 |

* *By cause.* The 149 pairs at 54 places with a Float division by 0
  (under a Float destination the 118 pairs at 39 places of task 1.3, the
  rest under other destinations and Print) are a crash in 1.95, the port
  and the rules: they leave every count. The 123 pairs at 65 places that
  become the trap are divisions by 0 of whole, Quick and 48.16 values (64
  places) and BIO.BB2:43, D7's Quick-class Mod; all but one pair
  (GORNY3DLIB.BB2:1670) are overflowing pairs (the largest value of a
  division by 0), which the place counts at values that do not overflow
  leave out.
  D2, D3, D4, D6 and P1 change no pair of the CD's value sets
  (ANDREWSDEMOS/SCRATCH.BB:26 is D3's one place, `v1>-(0.1)`, and gives the
  same truth value), nor any cell of the matrix.
* *Away from 1.95, by class:* G 80, part G 55, F 17, part C1+C2 11, H 7,
  other 5, G under Print 4 (the four places above), K 2, part B+G 2, part
  B 1, part C1+C2+C3 1, I 1: class G 139 places, 4 of them under Print, as
  Monitored. Against the evaluator's 188: J 4 back (I6 B), G under Print 4
  more, and 2 of the evaluator's places (FILEREQUESTER.BB2:11 "part
  B+C2", 3DLIB.BB2:1653 "part B") differ only at a Float division by 0,
  a crash on every side. No cause differs from its expectation by more
  than 1 %.

**Nesting depth under the new rule (task 1.4).** The method of
expr-tree-5 task 3.7 (`~/.local/share/bb2-c-work/expr-tree-5-3.7/`: the
port's dump of the CD with the register of every operator, 171,426 E lines,
`depth.py`), with the typing of the model's `TSR` set (`exprmatrix
candidates --typing`, its rule set recording the class of each operation;
a scratch build) in place of P+'s, and every operation of Quick class (a
48.16 value: a Quick operand, C1, C3, the shift exception) a register pair;
whole and Float operations and comparisons with a Float one register.
27,898 E lines typed (1 not matched, 1,322 strings and other elements taken
as today, as in 3.7). 6,518 E lines have an operation of Quick class (P+:
545), at 2,318 places in 203 files, 10,192 such operations.

| | today | pairs, leaves in one register (A) | every operand of a pair operation widened in place (B, bound) |
|---|---|---|---|
| most registers one E line uses | 6 (2 E lines) | 6 (9 E lines) | 8 (37 E lines) |
| E lines that reach D7 (D6 saved) | 22 | 22 (the same) | 140 |
| E lines beyond D7 ("Expression too Complex") | 0 | 0 | 13, at 7 places |

A raises the highest register of 1,527 E lines (1,510 by one, 17 by two);
the 22 E lines at D7 are today's (operators in a 7th or later argument,
none of Quick class). Nested expressions (an element inside a pending pair
operation, the E lines of one source line and pass with a higher base
moved up by the largest leaf move at their base, recursively): A still
reaches D7 with the same 22 E lines and none beyond; B 159 at D7, the
same 13 beyond. So no CD source reaches "Expression too Complex" when the
emitter keeps a leaf in one register until its operation (A, the
compile-time fast path of 3.7). With every operand widened in place (B),
STARTREK.BB2:884, HYPERHELP2.BB2:103, AGADUAL_PF.BB2:92, BEZIER1.BB2:47
and :69, TEXTVIEW.BB2:40 and INTUITOOLS.BB:274 would need registers
beyond D7 (expressions with a Quick operation that start at D3 to D6).

**Hand-written tests.** 593 checks of `tests/blitz2`, `tests/bug-orig/
compiler` and `tests/bug-port` evaluated by the scan (Print-output tests
and checks inside loops not evaluated); 163 change in 12 files (with the
final rules; compiler-pow-negative-base no longer changes):
expr-q48-paths (85), expr-top-div-trunc (37, all A1 and #1222 checks),
expr-q48-cut-down (8), compiler-quick-long-arith (6), expr-constmod-right
(3), expr-constmod-larger (2), expr-constmod-exact (1),
compiler-operand-order (`l1/3>3.2`), compiler-pow-negative-base (`vf^nw`
-16), expr-leaves, compiler-byte-const-compare, compiler-operand-beyond-d7
and compiler-array-later-index (the last four to be checked by hand).
Plus every scenario the spec delta marks "before:".

**Cost** (68000 cycles per statement on the A500, measured by task 5.1
on 2026-12-01; the estimates this table held before are replaced).
Before: the port at 535a2f5c9 (before the rework's first code change),
the program compiled by that commit's blitz2 with its libraries (a pass
of its own, one run), the budget of `tests/perf/budgets.txt` before task
5.1 in brackets. After: main 1b12e6953, the larger value of the runs of
`ctest --preset perf`. Original: the CD's blitz2 2.10 with the CD's
libraries (a pass of its own; for the library loops it gives the TARGET
column of budgets.txt).

| Path | Loop | Before | After | Original | Note |
|---|---|---|---|---|---|
| `q3=q1+q2` | bmath.qadd | 58.7 (-) | 56.7 | 56.7 | one `add.l` that wraps (package P1); the saturation test of task 4.2 (68.7) is gone |
| `x=l+q+p` under a Quick | bq48.xladdqp | 90.7 (96) | 90.7 | - | 200.7 after task 4.2 (48.16 and saturation), back by P1 |
| `q3=q1*q2` | bmath.qmul | 386.6 (394) | 466.6 | 434.0 | 652.1 after task 4.2 (q48mul, saturation), P3+P2's qmx 466.6; the largest cost |
| `q3=q1/q2` | bmath.qdiv | 1964.2 (1988) | 1884.2 | 3819.5 | q48div; faster |
| `c=q1*q2` under a Long | bmath.qqmul | 504.1 (512) | 504.6 | 394.6 | unchanged (qqmult, the exact floor) |
| `w3=w1*w2` under a Word | bmath.wmul | 84.2 (89) | 84.5 | 84.7 | unchanged (narrow code) |
| `NPrint w+v` | bgfx.nprintwv | 12045.9 (-) | 12053.9 | 13217.9 | the sum a Long (+8, as estimated); Print of a Long in printlib |
| `If l+q>p` (a 48.16 comparison) | bq48.ifladdq | 217.2 (222) | 219.2 | - | `If q1+q2>q4` alone: 219 -> 147 by P5a (its findings) |
| `c=f1` under a Long | bmath.f2l | 224.7 (230) | 193.2 | 224.5 | compilerlib's f2l (the f2l step); faster |
| `q3=(a/b)/c`, Words 7, 2, 2 (I4) | bmath.qndiv | 1032.7 (-) | 2273.2 | 7390.6 | 1.75 (before: 1); two 48.16 divisions |
| `f3=(a/b)/c`, Words 7, 2, 2 (I4) | bmath.fndiv | 2761.7 (-) | 2762.1 | 2761.7 | unchanged: two Float divisions, as the original |

No perf loop measures a Print of a 48.16 value or `f3=q1/100`. The
budgets raised by task 5.1 (23 lines, under Q16) and the lowered ones are
listed with their steps in the header of `tests/perf/budgets.txt`; the
largest costs are the `/` at the top under a Word, a Byte or a Long
(bq48.wndivq and its kin, about 1150 -> 1950: q48div instead of longdiv
on the 16.16 bits), a Long or a Quick times a Quick under a Quick
(bq48.xlmulq 215 -> 397, xlxmulq 219 -> 557), `c=a4/q7` (bmath.lqdivw
324 -> 492) and the floor Mod (+11 to +55 cycles per Mod).

## Conflict list (CLAUDE.md rule 2: named, not resolved)

Recorded decisions (rounds/tree/decisions.md unless named) that the rules
replace or contradict, with the quote:

1. "2026-11-24 C7: the wanted type sets the intermediate format, a
   candidate for Q4" — "Was wäre mit der Idee, dass der Ziel-Typ Einfluss
   auf den Typen des Zwischenergebnisses hat?" and "2026-11-24 expr-tree-5
   Q4: direction C7" — "C7-Familie (Recommended)": replaced by the
   direction ("Der Ziel-Typ sollte keinen Einfluss auf die Berechnung des
   Ausdrucks haben").
2. "2026-11-24 C7K-long as working assumption; goals and fixed points" —
   "Im Grunde möchte ich so nahe am Original bleiben wie möglich ...": the
   rework moves 337 CD places away from 1.95 (Q12, its classes below); the fixed points
   "Symmetrie" and "Quick als Ganzzahlig (Bit-Operatoren, On/Off)" hold,
   "Genauigkeit von Quick-Operationen" improves except before a Float (Q10).
   The quote "`3.0` ist **nie** ein integraler Typ" holds (#1231).
3. "expr-tree-5 Q4 (P+ round 1)" F1 — "Ja, außer unter Long-Ziel
   (Recommended)": replaced (`q+w/2` 1.5, `l1/3>3.2` false).
4. Same entry, F3 — "Option 1: \"Ja, sofort ganzzahlig\" ..." and "P+ F3
   narrowed (N1)" — "N1 (Recommended)": N1's fraction kept with a Quick
   operand holds; "a `/` at the top still cuts towards zero (A1 ...
   stands)" is replaced by rounding down (`r.l=q/2` -2).
5. Same entry, F5 — "16.16 wie Original (Recommended)": replaced, every
   Quick operation is 48.16 (`NPrint i*300` 90000, `NPrint q+20000` 40000).
6. "expr-tree-5 Q4 (P+ round 2)" F2 — "Float wie Original, sonst Quick
   (Recommended)" and "P+ part 3 under Byte/Word (A1) and F2 ..." (b) —
   "Option 1, accept (Rec.)": replaced by round 3's point constants (Quick
   by default; `x.w=-1.5+z` -2).
7. Same entry, F7 — "Lassen wie entschieden (Recommended)" (a Quick
   rounded down before a shift): replaced by round 2 "Bleibt Quick, 16.16"
   (`r.l=q LSL 2` 6; the 4 ISOBLASTER places change).
8. Same entry, F4 — "Heutige Regel, exakt (Recommended)", and rounds/quick
   "2026-11-22 Matrix questions Q-A, Q-C, Q-D, Q-E", Q-D — "Wert des
   Originals (Recommended)": replaced by "type-system-rework Q1, Q2, Q4,
   Q7" Q2 "Floor (Recommended)" (floor Mod; #1197/#1198 close with the
   rework).
9. rounds/quick "2026-11-21 #1178 rounding rule decided" — "Zwischenlösung:
   / gegen Null (Recommended)": the `/` towards zero of a Quick quotient is
   replaced by rounding down at the conversion (`r.l=l/n` with `n=-1.5`
   -7); the floor of `+ - *` and negation holds.
10. "2026-11-26 Quick rounding: down stays; the 48.16 cut in the final
    direction (E)" — Q2 "E: as the final rounding (Recommended)": the cut by
    the destination contradicts the direction; replaced by Q1 "Immer abrunden (Recommended)"; Q4 "Keep, fix wording
    (Recommended)" (FIT rounded down) is replaced by the no-destination rule.
11. "2026-11-26 Division under Byte/Word; ..." (a) and "P+ part 3 under
    Byte/Word (A1) ..." (a) — "A1, deeper / named (Rec.)": replaced.
12. "2026-11-25 expr-tree-5: division by 0 per format ..." — "Nur 48.16,
    16.16 wie heute (Recommended)" and "Größter Wert des Ziels
    (Recommended)": there is no 16.16 division any more; the largest value
    of the destination is a conversion rule now (Q4 "±unendlich, gesättigt (Recommended)"); the
    run-time values of Q4 are replaced in turn by D1/D7 (item 30).
13. "2026-11-26 #1222 overflow on the longdiv path; constant Mod exact" —
    "Accept (Recommended)" (the low bits of an overflowing quotient):
    replaced by saturation under a Quick, exact otherwise.
14. "2026-11-26 Optimisations may lose accuracy within limits" (this case
    only) — "Wenn sich durch die Optimierung die Genauigkeit
    verschlechtert, dann ist es kein Problem ...": a less exact fast path
    contradicts "Das Ergebnis des Ausdrucks muss identisch sein"; Q20 "Immer exakt (Recommended)" settles it.
15. "2026-11-27 Shift under Print; the matrix model's port-side errors" —
    "Eigenes Issue (Recommended)" (the model fixed before it serves again):
    Q11 "P+ bis Abschluss (Recommended)": a new rule set as the oracle, the P+ sets removed at the end.
16. "2026-11-27 Constant shift beside a Quick; the series of constant-typing
    fixes" — "Eine Serie, #1231 mit (Recommended)": replaced by round 4
    "Planer übernimmt (Recommended)" (the series folded into the change).
17. "2026-11-26 Division under Byte/Word; ..." (b), the proposed "-1 ist die
    richtigere Antwort": lapsed by round 1 (recorded there).
18. "2026-11-25 rb.b=1.5 LSL 2 stays 6": holds; `r.l=1.5 LSL 2` follows it
    now (6, before 4).
19. D-003 — "funktionale Kompatibilität ohne sichtbare Seiteneffekte
    (Bug-Fixes ausgenommen)": the rework changes visible results that are
    not original bugs (Q9, Q12): a conflict to be weighed by the user.
20. D-007 — "Also alles, was in einer \"hot loop\" ist, sollte ganz genau
    geprüft werden": Quick arithmetic under a Quick destination gets slower;
    accepted by Q16 "Annehmen, optimieren (Recommended)".
21. "2026-11-27 type-system-rework: shift widths" — "LSR/ASR eigen, LSL/ASL
    breiter (Recommended)": its left-shift part replaced by Q12 class A "LSL
    immer Long" (`1 LSL 17` 131072).
22. Q9 "Ausnahme für `/` - aber wie bei der anderen Ausnahme nur auf der
    obersten Ebene; das sollte ausreichend sein.": its reach replaced by
    Q12 class C1 "Ja, für alle (Recommended)" (through `+ - *`).
23. Round 1 "Immer abrunden (Recommended)" ("for Quick and Float alike")
    and Q7 "Exakt abrunden, umbrechen (Recommended)": for a Float replaced
    by Q12 class B "Float auf null hin" (towards zero as SPFix; a Quick
    keeps rounding down). For a Float beyond the Long range settled by I8
    A+C (cut towards zero, then wrap, as Q7's wrap; a warning when known
    at compile time).
24. Round 1 "Auf null hin (Recommended)" (a whole `/` is whole): replaced
    beside a Quick by Q12 class C3 "`/` neben Quick".
25. Q10 "Annehmen (Recommended)" (a Quick subtree in Quick precision until
    it meets a Float): replaced for the top operation under a Float
    destination by Q12 class D "Float reicht oben hinein".
26. Round 4 "Nur der Shift ganz oben (Recommended)" (`x.q=qa+3 LSR 3` is
    1.25): replaced by Q12 class E "Shift durch + -" (1.625; without a
    destination still 1.25).
27. Round 5 (a left shift in the exception "saturated at the conversion"):
    replaced by Q12 class J "LSL unter Quick umbrechen".
28. Q13 "In 48.16 schieben" against Q15 for a negative right shift in the
    exception: settled by N1 "16.16, außerhalb 48.16 (Recommended)".
29. The direction ("Der Ziel-Typ sollte keinen Einfluss auf die Berechnung
    des Ausdrucks haben - außer am Ende bei der Konvertierung"): the named
    exceptions (shift through `+ -`, whole `/` through `+ - *`, the top
    operation under a Float) make the destination reach into the
    expression by the user's choice. Settled by "type-system-rework
    conflict item 29 (destination influence)", "Richtung + Ausnahmeliste
    (Recommended)": the direction stays the rule; C1, D, E and J are the
    closed list of exceptions to it, each warns where it changes the type;
    a further destination-dependent exception needs a decision of its own.
30. Q4 "±unendlich, gesättigt (Recommended)" (shown as "= bisherige Werte",
    which a Float division did not have: both compilers trap) and
    "2026-11-25 ... division by 0 per format ..." "Wie heute je Typ
    (Recommended)" (Long `/` $7FFFFFFF, Long/Float Mod the dividend; "a
    change would be its own issue"): replaced for this change by "2026-11-28
    type-system-rework D1/D7" "Trap für alle Typen (Recommended)", the
    user's counter-question "Ist der Absturz ein TRAP? ... Und vielleicht
    auch Quick entsprechend umstellen?" answered first.

Spec requirements of `compiler/expression-types` replaced or changed: the
twelve REMOVED and six MODIFIED requirements of the delta, each with its
reason; values change in the scenarios marked "before:".

Doc statements: `docs/blitz2/expression-types.md` sections "The port: a
Quick keeps its fraction (#1178)" (its table: "`/` ... towards zero";
"`^` ... towards zero (`SPFix`)"; "shifts ... the Quick rounded down
first"), "The operand typing (rule P+, #1216)", "A constant with a fraction
under a Byte type so far (#1188)", "Converting to a whole number: Float and
Quick differ", "A comparison starts again"; `expression-type-tables.md`
(all tables); `docs/blitz2/deviations.md` rows of #1178, #1186, #1188,
#1216, #1221, #1222-#1228; site `language/types.md` "A Float becomes a
whole number by cutting off the fraction (-1.5 gives -1)" and "A number
with a fraction or an exponent is a Float constant, unless the expression
it stands in is computed in Quick"; site `language/expressions.md` "The
type of an expression" points 1-4 ("A Quick with a Long, or where a whole
number is wanted, is computed exactly ..."; "its result, a truth value,
takes the type of the context") and the paragraph "Two parts of the rule
need care"; the site pages `compared-with-original/expressions/type-system`
and `how-blitz2-works/compiling`. A contradiction already there, outside
this change's rules: site `language/expressions.md` says "Of a Quick or a
Float the remainder is a whole number: `7.5 MOD 2` is 1", the main spec
("Mod keeps today's sign rule, exact with fractions") gives `x.q=q Mod 2`
1.5; with Q2 the site sentence is rewritten (exact, 1.5; task 7.3).

Tests: the lists in "Measurements"; `tests/perf/bench/bq48.bas` and
`bmath.bas` budgets; the named-cells file and the `compiler-expr-1216-*`
tests (their deviations are 1.95's values, which the regenerated tests
take from the new classes).

## Answers to the planning questions

All twenty questions are answered (rounds/tree/decisions.md, 2026-11-27,
the five "type-system-rework" entries; quoted there). Where the answer is
not the recommendation: Q9 (a top-level exception for a whole `/` under a
Quick or Float destination), Q12 (proposals by class, below), Q2 (floor
Mod), Q5 (a Word), Q14 with its follow-up ("shift widths": right shifts
in the operand's own width, left shifts one step wider), Q11 (the P+ rule
sets stay until the rework ends, then they are removed). The spec delta
carries every answer; no working assumption is left in it.

## Q12: the classes of places that move away from 1.95

Measured with the decided rules (Q9's exception included) on the CD dump:
337 places move away from 1.95 where the port agrees with it today (169 at
non-negative values). Each class is one cause and shape; each proposal is
a candidate rule measured alone ("restores": places whose every changed
value set comes back to 1.95; "part": some value sets; "breaks": places
that agree with 1.95 now and would not). Answered in "2026-11-27
type-system-rework Q12 classes": A, B, C1 (for every operand combination),
C3, D, E and J adopted, each a named exception in the spec delta that
replaces the answer named in its row (conflict list 21-27); F not adopted
("Eigene Breite"); G, H, I, K not proposed. The table keeps the
measurements of each proposal alone; the result of all of them together
is in "Measurements".

| Class | Shape and examples | Proposal (kind) | Restores (non-negative) / part | Breaks | Conflicts with |
|---|---|---|---|---|---|
| A | a small whole constant shifted left wraps one step wider: `#x=1 LSL 17` 0 (INTBITS.BB2:26, ADKBITS.BB2:22, DOSHUNKS.BB2:55-57, the AREXX examples, REQTOOLSEZDEMO.BB:46-52, STARFIELD2.BB2:302-303 `v*(1 LSL n)`) | A: a left shift of a whole operand gives a Long (width rule, not a top-level exception) | 25 (25) / 25 | 1 (GREP.BB:105, a count beyond 31) | "shift widths" ("LSL/ASL breiter") |
| B | a negative Float converted to a whole destination: `x.w=20+f`, `x.l=f*l` (GORNY3DLIB.BB2:1088-1729, LHAFRONT.BB2:72, CHECKBOARD.BB2:33) | B: a Float converted to Byte/Word/Long is cut towards zero, as the original's `SPFix` (a conversion rule) | 79 (21) / 87 | 0 | round 1 "Immer abrunden (Recommended)" (Quick and Float alike), Q7 |
| C | a whole `/` below the top under a Quick or Float destination: `x.q=15-(v/16)` (SQUIRT1-3_TO.BB2), `x.q=1-(v/15)` (PALETTE.BB2:21-23), `x.q=v1-(v2/2)` (DUNGEON.BB:110-111), `x.q=(2*f)*(4/200)` (LINE_TORUS1-6), AGAFADESDEMO.BB2:356/380, LHAFRONT.BB2:70 | C1: Q9's exception reaches from the top through `+ - *` (a whole `/` reached from the root only through `+ - *`) | 14 (14) / 26 | 0 | Q9 "nur auf der obersten Ebene" |
| | | C2: every whole `/` under a Quick or Float destination (destination influence) | 14 (14) / 27 | 0 | direction ("Der Ziel-Typ sollte keinen Einfluss ..."), Q9 |
| C3 | a whole `/` whose other operand is a Quick: `x.w=(q+(w/2))-2` (INTUITOOLS2.BB:69-71), DEFENDER.BB2:386, ISOBLASTER.BB:80, PLOT_SOME_TEXT.BB2:81, TOWERGEN.BB2:70 | C3: a whole `/` beside a Quick keeps its fraction (an operand rule like Q8's point constants, any destination) | 7 (7) / 8 | 0 | round 1 "Auf null hin", F1's removal |
| D | a Quick computed before a Float destination: `x.f=q/100` (CATHWHEEL.BB2, RCANDLE.BB2), `x.f=q*0.002` (ABALL2.BB2:130-131), `x.f=v1/v2` (3DLIB.BB2:1503-1504) | D: under a Float destination the top operation with a Quick operand is computed in Float (a point constant there read as Float) | 19 (18) / 22 | 0 | Q10 "Annehmen" (its places to be checked by these classes) |
| E | a whole shift in a `+`/`-` chain under a Quick destination: `x.q=(v LSR 3)+14` (DEFENDER.BB2:1970), DEFENDER.BB2:1866, QUIKASM.BB2:3063/3133/3162 | E: the shift exception reaches from the top through `+ -` | 5 (5) / 5 | 0 | round 4 "Nur der Shift ganz oben" (`x.q=qa+3 LSR 3` would be 1.625, round 4 says 1.25) |
| F | a right shift of a negative Word/Long at the top under a Long destination or in Print: `NPrint v LSR 4` (BLITZMAN.BB2, STARTREK.BB2:194/216), `x.l=v LSR 6` (FAST21.BB2:566) | F: a right shift at the top under a Long destination or without a destination shifts in 32 bits | 17 (0) / 17 | 0 | Q14 "Eigene Breite", "shift widths" |
| G | the 48.16 cut of `*` and `/` (negative quotients, one 1/65536 step; the original's qdivide cuts towards zero with its last bit): DEFENDER.BB2:1596-1632, STARTREK.BB2:458, FUN_VECTORS, SPHERE | G1: cut towards zero everywhere | 80 (13) / 156 | 80 (3) | Q1 "Immer abrunden" |
| | | G2: towards zero only at the top under a Quick or Print | 36 (6) / 81 | 49 (3) | Q1 |
| H | a Quick shifted left under a Long: `x.l=q ASL 4` (ISOBLASTER.BB:82-106), CCK.BB2:423-429 | H: a Quick rounded down before a top shift under a whole destination (old F7) | 7 (3) / 7 | 45 (40) | round 2 "Bleibt Quick, 16.16" |
| I | a top `/` of a negative Quick under a Long (BSPREAD.BB2:550) | I: a top `/` towards zero (old A1) | 1 (0) / 1 | 17 (9) | round 1, Q1 |
| J | a left shift beyond the Quick range under a Quick destination: DEFENDER.BB2:456, STARTREK.BB2:457/688, CHECKERSCAPE.BB2:74 | J: a top left shift under a Quick destination wraps instead of saturating | 4 (4) / 4 | 0 | round 5 ("saturated at the conversion") |
| K | `Mod` with a negative divisor (ZOMBIES.BB2:703, BIO.BB2:43) | K: today's sign rule | 2 (0) / 2 | 0 | Q2 "Floor" |

Combined (alone counts do not add up; measured together): A+B+D (with D's
division part) leave 211 of the 337 places away from 1.95 (101 at
non-negative values); adding C1 and E 192 (78); adding C3 and F 171 (74).
The rest is mostly class G (one 1/65536 step, negative values), which no
simple rule restores: the original's qdivide cuts towards zero with its
last bit. Not proposed: G1, G2, H, I (they break more places than they
restore), K (signed values only, against Q2).

The planner's view (not a recommendation to adopt, Q12 asks to discuss):
A is the strongest class (AmigaOS include constants compute 0, every value
set); B and D are one-line rules with no place broken; C1 and E extend the
two top-level exceptions by the same reach and break nothing; F restores
only negative values.

## Answers to the interaction questions (I1-I9)

Each one was a reading where two answers meet; all are answered
(rounds/tree/decisions.md, "2026-11-27 type-system-rework I1–I3" to "...
I9 and exception warnings"; quoted there):

- **I1 A:** C3 applies beside any operand of Quick class: a Quick variable,
  a subexpression with a Quick result (`(q*n)+w/2`), a constant with a
  point that is a Quick (`0.5+w/2`); also with a whole variable divisor
  (`q+w/d`). A Float does not (`f+w/2` 1.5).
- **I2 A:** under D a constant with a point beside a Quick is read directly
  as a Float once the top operation's Float type is final (`x.f=q*0.002`
  0.184, as the original).
- **I3 A:** a quotient reached by C1 under a Float destination is computed
  directly in Float (`z.f=(7/2)*2` 7).
- **I4 B:** C1 reaches through a unary minus and through an enclosing `/`,
  at any depth (`(a/b)/c` 1.75, `a/(b/c)` 14); measured in "With I4 B"
  above. Runtime cost not measured yet (task 5.1). A divisor 0 of such a
  quotient raises the division trap, as every division by 0 (D1/D7).
- **I5 A:** J applies only when the left shift is the whole expression; a
  left shift reached through `+ -` is a Long (A) and the sum saturates at
  the conversion (`x.q=(v LSL 4)+p`).
- **I6 B:** J also wraps a Quick left operand when the left shift is the
  whole expression (`z.q=q LSL 2`, restores the four class-J places).
- **I7 A:** convert by the established type: a Quick rounds down, a Float
  cuts towards zero (`x.l=-1.5` -2, `x.l=-1.4` -1). The uneven
  distribution of the Float conversion (a double-wide interval around 0)
  is GitHub #1234, outside this change. A Float converted to a Quick is
  cut towards zero to 1/65536 as well ("2026-11-30 type-system-rework:
  review 1's questions", replacing the floor of a Float in this
  conversion: `(-3)^3` in a Quick is -27, not -27.0000153); a 48.16 value
  still rounds down.
- **I8 A+C:** a Float beyond the Long range is cut towards zero and wraps
  (`r.l=f` with `f=1e10` 1410065408); `Data.b` with a point cuts as a
  Float (-1.5 gives -1). Two warnings: `longwrap` (a wrap known at compile
  time) and `datafrac` (a nonzero fraction of a Data.b value discarded).
- **I9 A:** E reaches through `+ -` only under a Quick destination
  (`x.q=qa+3 LSR 3` 1.625, `NPrint qa+3 LSR 3` 1.25).
- **Warnings** (I9, "warnings: scope, names, volume"): every place where
  an exception gives another type than the standard rules warns, also
  with the same value (`x.q=4/2`): `divfrac` (Q9/C1), `divquick` (C3),
  `floattop` (D), `shiftfrac` (the shift exception and E), `shiftwrap`
  (J of a Quick left operand, Q15 below); A, B and Q8 are the standard rules and do not warn. In the editor
  none (decision of 2026-11-29); on the console every place
  (compiler/warnings delta).

## Answers to the readings of the model (task 1.1)

Task 1.1 named twelve readings the delta left open; the planner took them
through D-011 with emulator probes (section1-decisions.md); answered in
rounds/tree/decisions.md "2026-11-28 type-system-rework D2, D3, D4", "...
D1/D7 ..., D5" and "... D6", the precedents and Plan choices in
coordinator-decisions.md "2026-11-28 ... task 1.3":

1. A point constant under a unary minus beside a Quick is a Quick (D3):
   `x.q=q+(-0.1)` $0002E667.
2. D applies only to an arithmetic top operation, not to a comparison
   (D2): `x.f=(q=0.1)` -1.
3. D and E do not reach through a unary minus; C1 does (D2, I4 B).
4. A quotient reached by C1 under a Float and by C3 is the Float quotient
   (I3, precedent; emulator .8333334).
5. and 11. Every `/` and `Mod` by a run-time 0 raises the division trap
   (D1/D7).
6. `NOT` is one step wider; of a Quick a Long (D6).
7. A point constant beyond the Quick range is a Float (round 3,
   precedent); read as a Quick it is the FFP value of its text cut down
   (planner's P1).
8. Quick and Float parameters take the exceptions (D5); an index is a Long
   destination (spec).
9. A Float left operand of a shift is refused (round 2, Q17, precedent).
10. C3 applies at arithmetic operators, Mod, `^` and comparisons, not at bit
    operators and shifts (D4).
13. (task 1.5) C3 reaches through a unary minus ("2026-11-28 type-system-rework
    C3 through a unary minus"): `NPrint q+-(w/2)` -1. A constant with a
    point left of a shift with no Quick beside it stays a Float and is
    refused (`-0.1 LSL 2`; the model's 1.5 reading made it a Quick).
12. A Float division by 0 raises the trap (D1/D7).

## Findings of task 4.3 (the conversions in compilerlib)

- The routines: `q48sat` ($D612, 48.16 -> Quick saturated; d0/d1 in, d0
  out, d1 kept), `f2l` ($D613, Float -> Long towards zero, wrapped beyond
  the Long range; a Word or Byte the low word, ext.l) and `f2q` ($D614,
  Float -> Quick rounded down, saturated); `f2l` and `f2q` change d1
  (qtof2's contract of a conversion). Oracle: `exprarith_q48_quick`,
  `exprarith_ffp_whole`, `exprarith_ffp_quick` (exprarith.c), checked
  against compilerlib in `libtest_q48.c` (emulator, `libs_emulator`
  filter `libtest compilerlib`) and against the exact double value in
  `test_exprarith`.
- `f2l` computes the value from the FFP bits itself instead of calling
  mathffp's `SPFix`: the libtest compares it with the ROM's `SPFix` for
  every Float in mathffp's form in the Long range, no difference. Outside
  that form the ROM differs: a Float whose low byte is 0 (exponent 0,
  a mantissa not 0: below 2^-64) comes back from `SPFix` unchanged (the
  ROM takes a low byte 0 as the value 0), and a mantissa 0 with a large
  exponent saturates; `f2l` gives 0 for both.
- Speed (bcompilerlib, the call and one load included): `f2l` 183 cycles
  for -2.5, 135 for 1e10; `f2q` 186 for -14.4, 131 saturated; `q48sat` 87
  and 89. Today's `c=f1` through SPFix has the budget 230, `q3=f1` through
  `fltoqu` 1784 (bmath, with the loads and stores).
- A Float -> Quick for a mantissa with bit 31 clear and exponent 16 or
  more (not mathffp's form) saturates in `f2q`; `exprarith_ffp_quick`
  gives the exact value. mathffp never gives such a Float (a program
  can only poke it).

## Risks / Trade-offs

- [Many results change at once] -> one rule per commit where possible, the
  prev comparison names every changed executable; the CD places listed
  per cause; the user decides Q9/Q12 first.
- [The evaluator is not the model] -> task 1 builds the model's rule set
  and repeats the measurements; differences stop the work.
- [Speed of Quick code] -> the optimizations of Decisions 3, the perf
  budgets re-measured and every raised budget named.
- [Register pressure of 48.16 everywhere] -> the nesting count of #1185
  (expr-tree-5 3.7) is repeated for the new rule (every Quick operation a
  register pair); "Expression too Complex" must not appear for a CD source.
- [AB3 differences] -> rows in docs/ab3/variant.md; the AB3 matrix cases
  keep AmiBlitz3's values as REF_EXPECT.
- [The warnings are enabled by default] -> a command-line compile of a
  source with an exception place ends with return code 5 instead of 0;
  the test runners that compile corpus, CD and matrix sources handle it
  (task 3.6), and the warning tests check the lines themselves.
- [The cost of I4 B is not measured] -> more inner divisions run in 48.16
  or Float; the CD has three such places, all under a Float destination;
  D-007 asks for an A500 cycle comparison of the nested forms (task 5.1).

## Findings of the warning scaffold (tasks 3.5, 3.6)

- **The call for the typing pass.** `typewarn(W_NAME)` (`parse.h`) raises
  a type warning at `linenumat`; the names come from one list,
  `shared/ab3job/warnlist.h` (core `W_*`, job `AB3JOB_W_*`,
  `ab3args_warnings`). Only the first pass of a compile reports (a second
  pass for the smallest code or after more memory repeats every place).
  `exprtyping.c` is also a host-compiled file without `parse.h`: tasks
  3.1/3.2 need a way out of it to `typewarn` (a callback or a flag the
  caller reads), not a direct call.
- **The editor's text** (superseded, see "The editor shows no type
  warning" under the findings of task 3.5). On the console every place is
  printed at once, inside an include with the include's name and line (as
  an error's place).
- **`datafrac`** is raised in `dodata` after the value is accepted (no
  warning before a "Bad Data" error); the value stays the one of today:
  the Byte keeps the value cut towards zero, `Data.b -1.5` -1, as the
  scenario "Data.b with a point" gives.
- **`longwrap`** is raised by the typing pass for a constant expression of
  Float class under a wanted Long (findings of task 3.5); `Data.l`
  refuses a Float as bad data.
- **Task 3.6: RETURN_WARN accepted, the warnings not disabled.** The
  runners of corpus, CD, matrix and site examples compile in the editor
  path (tedstub): it took any message during the compile for the error;
  it now logs a message `Warning: ...` as a line `WARNING ID MESSAGE` and
  the compile goes on (the result is the `RESULT` line as before). The
  command-line runner of the test model (`caserun`, `cr_cli_compile`)
  already judges the compile by the executable, so rc 5 is a compile
  "ok". Disabling the warnings for the runners would hide what the
  warning tests check through the same runner (`warn-datafrac-limit`); a
  warning in the error set stays an error in both paths.
- An executable with runtime error checking holds values that depend on
  where the compile had the source in memory (the `TRAP #1` records of
  its lines, observed: they differ between two compiles), so two compiles of
  one source in one session differ; the byte comparison with the warning
  disabled is made with `-r` (`ab3_cli` `datafrac_r`/`datafrac_off`).

## Findings of tasks 3.1, 3.2 (the classes) and the warning sites of 3.5

- **The classes are their own function.** `exprtyping_classify`
  (`exprtyping.c`, "the operand-only classes") gives every node its class
  by the rules of the spec delta (`cls`: a whole width, 48.16, Float) and
  the exception that changes it (`exc`, `ETX_*`), and the set of
  exceptions of the expression. It agrees with the model's
  `EM_RULES_TSR` node by node (the model's `sig` under `EM_R_TSR`, its
  `tsr_sig`): every matrix cell in every context including the indexes,
  the chains of the analysis, every chain of two operators with unary
  minuses under a whole, Quick and Float destination and none, the spec's
  scenarios, and the CD's expressions (`cd.cases`, with
  `EXPRTYPING_CD_CASES`; not in the repository).
- **The cut.** The code still follows `exprtyping_type` (rule P+): its
  decisions (path, operand types, 16.16 or 48.16, the consumer) are what
  eval.c's emitter writes. The new classes cannot be handed to the emitter
  without the code of section 4: a whole operation one step wider is
  4.1's `ext` + Long code, every Quick operation in 48.16 is 4.2 (today
  16.16 with qmul, qdivide where P+ chose it), the saturating conversion
  to a Quick, the shift widths (4.4), the run-time form without a
  destination (4.5) and the comparison of the full value (4.6). So
  `const_flow`, the wanted-type cases of `typed()`, `has_long`,
  `frac_side`, A1 and the cut by direction stay until the emitter takes the
  classes; tasks 3.1 and 3.2 stay open (their removal and the constant
  typing in the code go with section 4).
- **The warning sites.** `p5end` (eval.c) raises `typewarn` once per name
  and expression for each exception of `exprtyping_classify` under the
  expression's wanted type (a typed parameter its type), in both modes;
  the executables do not change. The exceptions keep the original's
  behaviour, which P+ keeps at these places, so today's code does what the
  warning says at the scenarios of the warnings spec (emulator:
  `x.q=w/9` 22.2222, `y.q=4/2` 2, `a.q=1 LSR 7` .0078, `b.q=1 LSL 16` 0,
  `f1.f=q/100` .20875, `pq{1/16}` .0625, `NPrint q+w/2` 120.875 with
  q=20.875 and w=200). `divquick` warns wherever C3 applies, also without
  a destination (`NPrint q+w/2`): the decision "I9 and exception warnings"
  asks for every place an exception applies, C3 does not depend on the
  destination ("conflict item 29"); the warnings spec says "at a
  destination or a typed parameter". Where C1 and C3 reach the same `/`,
  the warning is `divfrac` (C1 decides its type). A run of minus signs is
  one node of the compiler's tree (`p5neg`) and is classed as one unary
  minus.

## Findings of task 4.1 (the whole-number operations)

- **Where the rule sits.** `exprtyping_type` takes the classes of
  `exprtyping_classify` (blitz2 runs it first, `p5end`; without them, as
  in the host test of rule P+, the pass is P+ alone). For a node of whole
  class without an exception (not Mod, not a shift, not a bit test) the
  type the operand typing chose stays where its code gives the class value
  for every operand value, else the node is computed in the narrowest
  whole type whose code does (`wb_type`; the bounds of `wb_need`: Byte 8,
  Word 16, Long 32 bits, + - one bit more, * the sum, / one more unless the
  divisor is a constant of at least 2). The kept code is the design's
  "Optimizations": under a destination that wraps at n bits through + - *,
  the unary minus, NOT and the bit operators (a / of two Byte or Word
  operands in its Byte or Word too: DIVS.W keeps the dividend on -32768 /
  -1, whose low 16 bits are the quotient's), and range bounds (a Word add
  of values of 15 bits, MULS.W of two Words, a 16.16 operation within 16
  bits, a Float one within the 24 bits of the mantissa). Elsewhere: the
  operands extended and the Long code; a minus sign wider than its operand
  (`wide`: the operand converted first); a Long / of two values in the
  Word range by #1179's inline DIVS.W (`o.fast`), not ldivlib.
- **What changes.** `NPrint w+v` (Long add), `x.w=(w+v)/2` (the sum
  Long), a whole operation under a Quick destination (`x=a+1` with a Word
  `a` and the default type Quick: Long code, then today's conversion; the
  value changes only with the saturating conversion of 4.2), a Long product
  under a Float destination (`f.f=l*l` wraps: 1410065408, the matrix cells
  df/pf `l*l`, `l*cl`, `cl*l`), a whole / below another operator under a
  Quick or Float destination without the exception. Of the CD's 27,898
  typed expressions 507 decisions change in 74 sources; 51 executables
  change (each of them has a changed decision; the other sources' changed
  decisions give the build's code already).
- **What of P+ stays.** The wanted-type cases of `typed()` stay as the
  candidate the rule keeps where it holds the value (that is the narrow
  code under a wrapping destination and the range bounds); `cmplong`
  (whole operations in a comparison at least Long) stays for the same
  reason. Not this task's: the fractional world (`frac_value`,
  `frac_side`'s whole arithmetic subtree in 16.16 or 48.16, part 7:
  `has_long`, the 16.16 operands; 4.2), Mod's type and sign rule (4.7),
  the shifts (4.4), the comparisons (4.6), folding (3.4) and the reading
  of constants (3.3). A whole-class operand that P+ computes in 16.16
  counts as 16 bits (its value as computed), so the parent changes only
  when 4.2 makes it 48.16.
- **Resolved (2026-11-28, round tree decisions, "Compilieren").** A bit
  operator or NOT with whole operands under a Float destination
  (`rf.f=b AND 1`) compiles: the operator is typed by its own operands
  and its whole result converts to Float at the end; a Float operand stays
  refused. The build's early refusal is left to the pass for these
  operators (`exprtype_bypasswhole`, `exprtype_bypassnotwhole`, as for a
  constant with a point). Test: expr-tsr-bitop-float (1.95 refuses it);
  the refused matrix cells that compile now are regenerated by task 6.1.

## Findings of task 4.2 (the Quick operations)

- **Where the rule sits.** Under the classes (`c->tsr`) every `+ - * /`
  and unary minus of Quick class (`q48_class`) is computed in 48.16
  (`ETY_Q48`, `ETF_Q48`) wherever it stands: at the root
  (`exprtyping_type`), inside an operation of the operand typing
  (`typed`: beside a Float taken as a Float, by a comparison exactly), and
  in the fractional world (`frac_value`, `frac_side`): an operand is typed
  by its class, a whole operand as the whole number its class is (P+'s
  part 7, a whole subtree in a fractional format, no longer applies under
  the classes; no destination reaches it). Mod keeps rule P+'s format
  choice (16.16 or 48.16; with a Long in it 48.16 in every context, task
  4.7) and so do the shifts (task 4.4); a bit operator, shift or NOT takes
  a 48.16 operand as P+ takes its operand there (the floor as a Long
  where P+ computes in 48.16, else the low 32 bits), so their values stay
  P+'s until 4.4.
- **The consumers.** A wanted Quick saturates (`ETC_SAT`: the inline test
  of q48sat in `p5sat`, D(r+2) its scratch); a wanted Byte, Word or Long
  rounds down (`ETC_FLOOR`; #1222's cut towards zero, `ETC_TRUNC`, and the
  towards-zero code at a / under a wanted Long no longer occur under the
  classes); a wanted Float takes the 48.16 value (`ETC_TOFLOAT`,
  `p5q48tof`, which now converts the magnitude and negates: -0.2087402
  lost its fraction in -65536 + 65535.79 before); no destination as
  before (`ETC_FIT`, the Float form is task 4.5). The conversion of a Long
  or a Float to a Quick at a destination or a Quick parameter
  (`evalexit`, `quicksat`) saturates: a Long by q48sat's test inline
  (D(regat+1) its scratch; q48sat itself in D7), a Float by f2q; a left
  shift at the top (J, `EVF_QWRAP`) keeps the wrapped Long. A Long or
  Float root under a wanted Quick takes the pass's code instead of the
  build's (which converts a Long variable as it fetches it, `zq.q=l`),
  except a constant (#1070's literal near 32768: the reading of constants
  is task 3.3).
- **The cut.** Every product and quotient is cut down (`p5down`: q48mulf,
  q48divw's cut; the fast paths P5F_NDIV and P5F_NMULF in their down
  form). The value of a division by 0 stays the wanted type's largest
  (task 4.7): under a wanted Quick, Long or none an inline test of the
  divisor calls q48divq / q48div only for 0 and q48divw otherwise.
- **Kept as value-identical.** One `+`/`-` at the top under a wanted Quick
  of two values held exactly in 16.16 (a Quick, Byte or Word variable, a
  constant of the Quick range, a whole operation of a Byte or Word result)
  is the 16.16 operation with `BVC` around the saturation (`P5Y_SAT`,
  `p5satmark`); `p5mixfloor` (mixmult, qqmult, mixedop under ETC_FLOOR:
  the exact floor), q48mull (exact), the whole-divisor and whole-Mod paths
  and P5F_WMUL (exact). `P5Y_LOW` (the low 32 bits under a wanted Quick)
  no longer applies: saturation needs the high part.
- **The cut with task 3.3.** Where rule P+ reads a constant with a point
  in such an operation as a Float (`is_floaty`: every constant with a point
  under a wanted Byte, Word, Long or Float, one beside whole numbers
  only), the operation stays P+'s Float one (`r.l=q*0.5`,
  `w=(qt+lz)/2.5`); it becomes 48.16 when the reading of constants
  switches. The expected failure `quick48__cut_under_long`
  (`p=1/65536`) is the folding of a whole division of constants (3.4).
- **What of P+ remains.** For the host test of rule P+ (no classes) the
  pass is P+ alone; `has_long`, `frac_side`'s whole part, the force and
  A1, `ETC_TRUNC`/`P5F_LDIV`/`p5qdivt`, `P5Y_LOW`/`p5lowmark` and the 16.16
  paths stay reachable there (and in blitz2 only where the classes refuse
  an expression that P+ accepts). Under the classes they are used by Mod
  (`has_long`'s force), by the bit operators', shifts' and NOT's operand
  (`frac_operand`'s P+ form) and by the comparisons' P+ routing (4.6).
- **Cost.** bmath and bq48 (one run, cycles per call, against
  `tests/perf/budgets.txt`): `q3=q1*q2` 652 (394), `x=l*q` 397 (220),
  `x=lx*q` 557 (224), `x=l+q+p` 201 (96), `q3=Int(q1)` 97 (67), `Int(q6)`
  113 (81), `c=a4/q7` 492 (329), `r=lx/qw` 634 (462), the divisions under
  a wanted Word or Byte at the top (`rw=n/q` and the like) about 2000
  (1150-1214: longdiv on the 16.16 bits towards zero is no longer the
  value), and seven loops 3-11 % over; faster: `q3=f1` 181 (1784, f2q
  instead of fltoqu), `q3=q1/q2` 1926 (1988). The CD's executables grow
  (DEFENDER.BB2 92148 to 98684 bytes): the 48.16 code of every Quick
  operation.

## Findings of task 4.4 (the shifts)

- **Where the rule sits.** Under the classes a shift of Quick class (a
  Quick left operand, or the shift exception E of a whole one) is typed by
  `frac_shift` (exprtyping.c), in the fractional world and at the top as
  an operation of Quick class (`q_shift`); a shift of whole class by
  `whole_shift`. The new code is the path `ETY_SHIFT` (eval.c,
  `p5shiftop`): a whole `LSR` of a Byte or Word class in its own width
  (`lsr.b` + `ext.w`, the Byte a sign-extended Word in the register;
  `lsr.w`), and the 48.16 shift of a register pair, one bit per step
  (`lsl/roxl`, `asr/roxr`, `lsr/roxr`, `dbra`) by the count modulo 64 in
  D(r+2), the left operand widened first; the `LSR` of a Long under E is
  the 16.16 `lsr.l` when the Long is in the Quick range (its result
  extended to the pair) and the 48.16 one beyond it (N1), decided at run
  time. The count is whole: a Quick count is rounded down by its
  conversion (`quicktoword`), a 48.16 count is taken as its whole part.
- **Kept as the build's code (value-identical).** A Quick's `LSR` (on the
  16.16 bits; of a 48.16 operand its low 32 bits) and the `ASR` of a 16.16
  operand (exact); a left shift of a Quick at the top under a Quick
  destination (J: the low 32 bits of the 48.16 value) or under a Byte or
  Word one (its bits 16-31 depend on the low 32 bits only); E of a Byte or
  Word class (in the Quick range: the 16.16 shift); a whole `LSL`, `ASL`,
  `ASR` and a Long's `LSR` as the build's Long shift (the low bits of
  `asr.l` of the extended value are those of the shift in the operand's
  width), in the build's type (the wanted whole one and the left operand's, not
  the count's; a Quick count at least a Word); the left
  shift at the top under a Quick destination (J) of a whole operand as
  the build's 16.16 shift (its low 32 bits are those of the Long shifted
  and wrapped).
- **The bit operators, NOT and a shift count** take a 48.16 operand as its
  whole part, a Long rounded down, in every context (`frac_operand`; 4.2
  took the low 32 bits where rule P+ did): the spec's "Bit operators take
  whole operands". `wb_need` of a Byte or Word shift is its width, so a
  parent's whole code follows the class.
- **Measured** (emulator, an ad-hoc case set beside the expr-tsr tests):
  `l.l=-3 : x.q=l LSR 3` $1FFFA000, `l=100000` 25000, `l=-100000` LSR
  $7FFFFFFF (the 48.16 shift saturated), ASR -25000, a count 0 -3,
  `(v LSR 2)+0.5` with `v.l=100000` 25000.5; `q=1.5 : rl.l=q LSL 20`
  1572864, `q=-30000 : rl=(q+q) ASR 1` -30000, `(q+q) LSR 1` 2768,
  `xw.w=q LSL 2` 6, `zq.q=q ASL 2` with q=10000 $9C400000, `(q LSL 1)+1`
  40001 with q=20000; `b.b=-8 : rw.w=b LSR c` -8, 0, 124 for c 0, 9, 1;
  `w.w=-1 : rl.l=w LSR 4` 4095; `NPrint (q+q) OR 1` 60001 and `Not (q+q)`
  -60001 with q=30000, `NPrint x1 LSL (q2+q2)` 4 with q2=1.25.
- **What changes.** Every executable with a shift of a Quick (under a
  Long or no destination, in 48.16; under a Long also the LSR and ASR on
  the 16.16 bits instead of the Quick rounded down first), with a whole
  `LSR` of a Byte or Word value, with a Quick count beside a whole
  operand, with E of a Long, or with a bit operator, NOT or shift count
  of a 48.16 value outside a wanted Long. Of the CD's sources one more than
  the earlier tasks' (EXTRAS/LIBSDEV/ACIDLIBSRC/DEFAULTDBUG.BB2: a Word
  `LSR` in its own width, same size). The matrix cells of shifts with a
  Quick (bug-orig `compiler-expr-1216-*-now` dl, i1, i2, pl and
  `compiler-expr-1179-i2-i-u-01`) now give the classes' values (`-1.5 LSL
  3` -12, not P+'s -16; `1.5 LSL 2` in an index 6, not 4); their
  expectations are regenerated by task 6.1, as the dq/pq cells of 4.2.
- **What of P+ remains.** For the pass without classes (the host test of
  rule P+) the P+ shift typing in `typed()` (a Quick count makes the shift
  a Quick one, the Quick rounded down under a Long) and `frac_other` for
  shifts; under the classes no shift goes through them. The `plong` choice
  of 4.2 is gone.
- **Not this task.** A constant shift is folded as before (3.4: `y.q=-(1
  LSR 7)` stays -1/128, `x.q=qa+3 LSR 3` keeps the build's fold, the CD
  idiom `hsp=1 LSR 7` 1/128 as the build folds it).
- **Resolved (2026-11-28, "Compilieren wie Bit-Ops").** A shift with a
  whole or Quick left operand compiles under a Float destination, as the
  bit operators: typed by its own operands (`typed()`'s Float block under
  the classes; a Quick-class shift at the top by the root's fractional
  branch, a 48.16 one by `ETC_TOFLOAT`), its result converted to Float at
  the end; a Float left operand and, as under the bit operators, a
  constant with a point stay refused. The build's early refusal of a
  shift is left to the pass (`exprtype_bypass`). Test:
  expr-tsr-shift-float (`rf.f=b LSR 1` 1.0, `rf.f=q ASL 1` 2.5, `f LSR 1`
  refused; 1.95 refuses the operator). The refused matrix cells I-I, I-Q,
  Q-I, Q-Q of `compiler-expr-refused-lsl/asl/lsr/asr` compile now; task
  6.1 regenerates them, as the AND/OR/EOR/NOT ones of 4.1.
- **Cost.** No loop of the benchmark has a shift other than the timer's
  `th LSL 8` (Long, the build's code unchanged), so the perf loops do not
  change. A 48.16 shift costs about 30 cycles per bit (`lsl.l #1`,
  `roxl.l #1`, `dbra`) plus about 50 for the widening and the count.

## Findings of task 4.7 (division and Mod by a run-time 0, floor Mod)

- **Where the trap comes from.** A divisor 0 raises the CPU's division
  trap (DIVU.W by it) in every division and Mod routine the compiled code
  calls that is the port's own: compilerlib's q48div, q48divq, q48divw,
  q48divb and q48mod (q48divq is now q48div's code and q48divb q48divw's:
  their only difference was the value of a division by 0). ldivlib's
  longdiv and quickdiv keep their defined value (the largest number with
  the dividend's sign, #200: other libraries rely on it, riseriallib's
  rate 0, shapetrixlib's ratio), and so do compilerlib's lqdiv and
  modlib's domodlong and domodfloat (the dividend; the library tests'
  scenarios call them with 0): the compiler tests the divisor before the
  call (`divtrap`: tst.l / bne.s / divu.w, 6 bytes) in dodivl, dodivq,
  domodl, domodf, mixedop and p5qdivt, left out where the pass writes the
  divisor as a constant whose register is not 0 (`p5nonzero`: `l/2`,
  `l Mod 360` keep their code). Byte, Word and Quick DIVS.W and
  mathffp's SPDiv trap by themselves; the exact Float Mod (p5fmod) no
  longer tests b for 0 (SPDiv traps). With runtime error checking the
  checks run as before (ldivlib's divchk, compilerlib's q48divchk); they
  raise the same trap, so the "Division by Zero" error stays.
- **What of P+ goes.** The value of a division by 0 per wanted type
  (exprarith_div0 and the div0 argument of exprarith_q48, 4.2's inline
  test of the divisor before q48divq / q48div, the ftok/tok pair of
  p5wholediv): one routine divides by every divisor. Mod keeps the
  format the operand typing gives it (16.16, 48.16 with a Long, modlib
  for whole operands): every format's code now computes the floor Mod,
  whose value does not depend on the format, so no cut by format is
  left for Mod.
- **Floor Mod.** modlib (#1197), compilerlib's q16mod and q48mod, the
  inline paths p5qmod (a constant divisor: the old code for one above 0,
  the sign known at compile time for one below), p5wholemod and p5fmod,
  and the folds (p5qval, const_value, exprarith's modword) add the
  divisor when the remainder is not 0 and its sign is not the divisor's.
  With a positive divisor every value stays (#1198 closes with the
  decision: Mod follows the floor division). The issue text of #1197
  asked for the remainder towards zero with a negative divisor (7 Mod -3
  is 1); Q2 "Floor" gives -2, the spec's scenario.
- **A constant divisor 0 beside a variable.** `c/0` with a variable `c`
  compiled before (#1044 refuses only two constants) and gave ldivlib's
  value; it now traps at run time, as a divisor 0 that is known only
  then. corpus t01_int divided so (`c/0`): its line is left out (the
  trap would stop the program).
- **An original bug found.** domodword's DIVS.W overflows on -32768 Mod
  -1 and leaves the dividend: the original gives -2, the floor rule -1,
  the true value is 0 (#1237; `BUG(orig)` in modlib.c, test
  `modlib-word-min-mod`; domodquick for the whole parts -32768 and -1).
- **Tests.** The host tests of exprarith, exprtyping and exprfold compare
  with the model's rule sets P+ and today's, which keep today's sign rule
  and a value for a division by 0: those comparisons leave out a Mod by
  a negative divisor and a divisor 0, and new cases check the floor Mod
  and the trap flag. libtest_q48 leaves out a divisor 0 of the 48.16
  division and Mod. The matrix's Mod cells with a negative divisor (the
  `mod-*-B` cells of #1197) keep today's values until task 6.1
  regenerates the matrix.
- **Cost.** One run each of bmath, bq48, bcompilerlib and bmod (cycles
  per call, the budget in brackets; the loops already over after 4.2 not
  repeated): over by this task `bmath.ldiv` 532.5 (528), `bmath.lmod` 581
  (532), `bmath.ldivw` 1266 (1254+4), `bmath.wmod` 288.5 (253, modlib's
  floor test), `bmath.qmod` 668.5 (648), `bcompilerlib.q48mod` 1488.7
  (1451), `bq48.xqmodc` 592.6 (572), `xqmodqw` 310.6 (303), `xqmodh`
  624.6 (604), `xqmodch` 592.6 (569); of the 4.2 loops `xlmodqw` 360.6
  (346 after 4.2) and `xlxmodqw` 490.1 (474) grew, `xldivq` 1947.7 (1956)
  and `lndivq` 2003 (2013) got faster (no inline test of the divisor). No
  budget raised (task 5.1).
- **Changed results.** Every executable with a Mod (modlib's code,
  compilerlib's q16mod and q48mod, the inline Mod code) or with a Long,
  Quick or 48.16 division by a divisor that is not a constant; of the
  CD's 724 sources 200 differ from the prev build (198 already by
  4.1/4.2; DISK_HEM.BB2 and GMOD.BB2 by this task only), the corpus
  output t01_int (100000 Mod -7 is -2) and the library files modlib.obj
  with its variants and compilerlib.obj.

## Findings of task 4.6 (comparisons, If, While, Until, Select)

- **Where the rule sits.** The comparisons already compared the classes'
  values after 4.1 and 4.2: a comparison with a Quick-class operand and
  no Float is the fractional world's exact comparison (`frac_value`'s
  comparison branch: each side by `frac_side`, a Quick-class side in
  48.16, a whole-class side as the whole number its class is; ETY_EXACT),
  one with a Float the comparison in Float (`typed_compare`, ETY_COMPARE:
  a 48.16 side converted by `frac_operand`, a whole side by its whole
  code, kept as Float code only where `wb_type` shows it exact, so `l/3`
  stays the Long 3 beside 3.2 and `l*l` wraps as a Long), two whole sides
  in the wider whole type, a Long against a Quick exactly (`cmplq`). No
  destination reaches an operand (D2: no D at a comparison; C1 does not
  pass through one); the result is the Word -1/0 (Q5, `Scc` + `ext.w`),
  converted at the destination. Checked against the model's TSR rules
  with 57 compound comparisons under `dl`, `if` and `df` (171 values,
  reports/section4-6-report.md): all agree.
- **What this task changes.** The condition of `If`, `While` and `Until`
  without a comparison whose value is 48.16 (`If q*l`) tested the value
  as `ETC_FIT` gives it (a Quick, else the whole part's low 32 bits:
  2^32 was false); it now tests the whole pair (`P5C_TEST` in `p5end`,
  `or.l D(r+1),D(r)` in `p5exit`, a Long for doif2's `tst.l`). A bit
  operator in a condition (`While q*l AND n<1`) takes the 48.16 operand
  as a Long by "Bit operators take whole operands", as before.
- **Changed results.** Of the CD's 724 sources one executable:
  DEFENDER.BB2 (99224 to 99208 bytes, in both modes: corpus_cd_prev and
  corpus_cd_ab3_prev), whose condition with a 48.16 value now tests the
  pair (one `or.l` instead of `ETC_FIT`'s range test and floor); the six
  sources of the matrix's `if` context (if-a/if-b agree, base, fix1187:
  their `If` cells of a 48.16 value, the same values); the test
  executable of expr-tsr-compare (its new case). No corpus output, no
  library file. compiler-compare-compound-left's quotient checks are
  rewritten to 0 (P3; rule P+'s -1 in a comment, the original's -1 the
  declared deviations); they already failed on the base after 4.1.
- **Cost.** bcmp (one run, cycles per call, the budget in brackets):
  `ltq` 108.6 (113), `qgtl` 111.1 (116), `leqq` 114.6 (120), `inteq`
  918.1 (1078), `qgtconst` 95.1 (99), `lgtconst` 90.6 (95), `whilelq`
  18.6 (24): the exact Long/Quick compare (`cmplq`) is the build's code
  as before, every loop within its budget.
- **What of P+ remains.** The comparisons' routing between the exact and
  the Float comparison is still decided by `is_floaty`, because a
  constant with a point is still read by rule P+ (task 3.3): an operand
  P+ computes in Float (`l/3.0` with P+'s Float 3.0) cannot be compared
  exactly. Where P+'s reading and the classes' differ only point
  constants are involved; the routing goes with 3.3 (and P+ with 8.0).
- **Found for task 3.3: the exactness of a literal is judged on its FFP
  value.** `p5elemdone` gives a constant with a point the rational of
  its FFP value (`p5ffpq`), the model and the host tests the written
  decimal. Every literal of magnitude 128 to 32767 has an FFP value that
  is a multiple of 1/65536, so the compiler's classes read 13333.2 as an
  exact Quick (C3 then keeps `l/3`'s fraction: `l/3>13333.2` with
  l=40000 is -1), the model as a Float (0). Below 128 (3.2) both agree.
- **Select/Case (#1238, fixed by the bug-fix workflow).** A 48.16 Select
  kept its value and compared each Case exactly since #1216; the other
  Selects converted each Case to their type. The user's
  answer of 2026-11-28 (rounds/tree/decisions.md, "type-system-rework 4.6:
  Select/Case compares the exact value") makes the original's conversion
  of each Case to the Select's type an original bug and replaces the rule
  "only a 48.16 Select is wide" for this change. docase evaluates every
  Case of a numeric Select as itself (bakevalu, no wanted type, a 48.16
  value kept: evalwide) and selwidecase compares it with the stacked
  Select value in the wider of the two types (selcmptype): a Float beside
  a Float, two whole numbers in the wider whole type, a Quick beside a
  Byte or a Word as a Quick, a Long beside a Quick and a 48.16 value in
  48.16. Where that type is the Select's, the Case is converted to it and
  docase writes the comparison as before; else the Select's value is
  loaded from the stack and raised (selload; a Byte Select's value is the
  word its and #255 left, extended from its low byte). The 48.16 Select
  (selq48case) is as before. String Selects as before.
- **Compact constant Cases (design "3. Optimizations that keep the
  value").** A Case that is a plain constant (a number or #constant,
  perhaps negated: p5end records its exact value when evalwide is set,
  p5caseok/p5caseq) whose value the Select's type holds exactly is taken
  back and read again with the Select's type as the wanted type
  (selcasefits; docase restores srcptr, prevloc, quoteflag, lasta6,
  oldqflag and lastchar), so its code is the original's: a whole number
  in a whole Select's range, a value of the Quick range under a Quick
  Select (read as a Quick, as beside a Quick in a comparison: spec "A
  constant with a point is read by its operands"), every constant under a
  Float Select. An operation of constants (`Case 2*3`) is not taken back:
  under its old wanted type it would be computed in the Select's type
  (300*300/1000 wraps in a Word); under a Long, Quick or Float Select it
  is now its own type converted (2 to 8 bytes more). A first attempt read
  the constant from the Case's code instead; in a pass without room for
  the code (nomemleft, before the buffer is enlarged) the code is not
  there, the pass took the longer form and the final buffer, sized from
  that pass, kept the difference as zeros (DEFENDER.BB2 grew 8 bytes): the
  decision must not depend on the written code.
- **Changed results of Select.** Of the CD's 724 sources one executable,
  STARTREK.BB2, in both modes (corpus_cd_prev, corpus_cd_ab3_prev; 99332
  to 99320 bytes): its `Case -sw` under a Quick Select, a negated Quick
  (48.16), was saturated to a Quick and compared as a Long; now the pair
  is compared (another branch only for sw=-32768). No other test
  executable changes except the new test's (select-case-exact, both
  runtime-error settings); select-fraction and select-fraction-runerr
  are unchanged. One corpus output: t14_select (corpus and
  corpus_runerr) prints `byte -56` for `c.b=200`, whose `Case 200` the
  original matched (the Byte's and #255); now the pair
  t14_select.orig.out / t14_select.fixed-1238.out. A Case 10/3.0 alone is still the Long 3 (P+'s reading of
  3.0 as a whole number until #1231, task 3.3), so the report's row
  `Select l/3` / `Case 10/3.0` still matches; the test uses `Case l/3.0`.
- **Cost.** No loop of the perf benchmarks has a whole, Quick or Float
  Select (bq48's `selladdq` is a 48.16 Select, unchanged); bcmp has no
  Select. A Case wider than its Select costs 2 to 12 bytes (the Select's
  value loaded and raised); the common constant Case keeps its code.

## Findings of task 4.5 (no destination: a Quick, a Long or a Float)

- **Where the rule sits.** The typing pass gives a 48.16 value without a
  wanted type `ETC_FIT` (unchanged); where the type got is pushed (the
  type word of Print, NPrint, Str$ and every library parameter of unknown
  type: push flag 1) `p5exit` now writes `p5fit`: the Quick when the
  high 32 bits are the sign of the low ones (q48sat's test), else the Long
  (`p5floor48`) when the fraction word is 0 and bits 47-63 are one sign
  (`move.w`/`ext.l`/`cmp.l` of the high part), else the Float
  (`p5q48tof`); the type word 4, 3 or 5 in D(r+1). The pass asks for the
  FFP base (`tokuse(getffpbase)`) for every such place, as `ETC_TOFLOAT`
  does. A whole value keeps its own type and type word (the classes give
  no `ETC_FIT` for it). The Float prints as the library prints a Float
  (`NPrint q*m*4` with q=1.5, m=$40000000: 6.44245E+9).
- **Places without a type word stay as before.** Where no type word is
  pushed and no condition is compiled (push flag 0 or -1) the value is
  still taken as a Quick (its low 32 bits); in a condition `ETC_FIT`
  keeps the Quick-or-whole-part code (comparisons: task 4.6).
- **The argument of an intrinsic (push flag 2).** Int and Frac of a
  Quick argument are inline code (spec `compiler/intrinsics`) and their
  argument has no wanted type. The user's answer of 2026-11-28 ("Inline.
  Mit Fehler-Prüfung, falls eingeschaltet"; without the checking the
  conversion of 48.16 to a Long may overflow): a 48.16 argument is offered
  to the entry as a Quick (`p5end`), and when the entry takes it
  (`intrinsic_quick`) `intrinsic_q48` marks the argument (`EVF_INTINT`,
  `EVF_INTFRAC`) and the call (`libexit`'s flag 2, `intrwide`): `p5exit`
  writes the result itself and the entry's code is left out. Int
  (`p5int48`): the pair towards zero (a negative value with a fraction
  + $10000), its bits 16-47 as the Long, wrapped beyond the Long range;
  with runtime error checking and overflow checking (below) a whole part
  beyond the Long range raises
  "OverFlow Error" (runerrlib's text; inline as BLITZ_RUNERR raises it:
  `lea msg(pc),a0`, `move.l a0,d0`, `trap #0`, the text behind it, 24
  bytes; no JSR, so the intrinsic tests' JSR counts stay with the
  checking too). Frac (`p5frac48`): fracquick's code with the sign of the
  high part, always a Quick. Where the entry declines (Frac outside the
  whole right side of an assignment to a Quick) the call gets p5fit's
  run-time form (`NPrint Frac(q+l)` .5).
- **The check's switch.** As BB2's own overflow checks of conversions
  (`overchk`, blitz2.s:8573: `w.w=l` and the like): the check is written
  only with runtime error checking (`debugga`'s high byte), the
  "overflow checking" option (`optreq2ga4`, GFLG_SELECTED; the .xtra's
  word at byte 22, read by `loadxtra_c` in data.c, set by the options
  requester and AB3 mode's `OverflowCheck`) and not in a constant
  expression the compiler runs itself (`cfetchmode`, where overchk writes
  nothing either; a `trap #0` would stop the compiler). Without either
  option the Long wraps (the user's answer of 2026-11-28, "Wie die
  anderen Überlaufprüfungen", decisions "type-system-rework 4.5: the
  switch of Int's overflow check"; the first implementation checked with
  runtime error checking alone). The JSR counts of intrinsic-int,
  -int-lib and -frac are the same with the option off and on (the check
  has no JSR). The BASIC test model got the key `overflow-check`
  (`off`/`on`, default `off`; tests/README.md) for it: tedstub's
  `overflow=on` sets the word in the compiler's start options; the prev
  comparison compiles once per combination with runtime-errors (the
  compile `ID-runerrs-overflow`). expr-tsr-intrinsic-checked runs with
  runtime error checking and the axis overflow-check: the error with it
  on, the wrapped value ($80000000) and no error with it off. The
  original (blitz2 1.95) with overflow checking on already stops at the
  sum `q+l` of the range case (the Long 100000 does not fit its Quick):
  "OverFlow Error", a declared deviation. Changed results: the
  executables with runtime error checking that take Int of a 48.16
  value lose the check (24 bytes and the compare; list in
  prev-intended/4.5-overflow.txt).
- **Tests.** expr-tsr-print passes (its three forms, Str$, and a new case
  with a negative fraction beyond the Quick range, a whole value beyond
  the Long range and a Quick in range); expr-tsr-order's Word sums pass;
  compiler-operand-order-print 09/10 rewritten to 40000.5 (P3; before
  40000). The site example type-system-5 prints 100001.5: its expect
  file changed; the page text (`q+l`: "port: 100001", "NPrint gets their
  whole parts") is the site's, not changed here. expr-tsr-intrinsic
  (Int and Frac beyond the Quick range, in it, the wrap; no extra call)
  and expr-tsr-intrinsic-checked ("OverFlow Error" above and below the
  Long range with the checking) are new; intrinsic-int, intrinsic-int-lib
  and intrinsic-frac keep their counts and values.
- **Changed results.** Every executable that prints or passes a 48.16
  value to a parameter of unknown type (the FIT code grows by the Float
  branch, and the FFP base is got) or takes Int or Frac of one (their
  48.16 form): 15 of the CD's sources in both modes (5 of them by Int or
  Frac: BLITZMAN, TEXTVIEW, EDIT, INTUITOOLS2, POP),
  the corpus t01_int, t05_proc, t06_flow (outputs as before; in ted_ab
  the same three), four site examples, the matrix's print cells and the
  tests' programs (AB3 mode as well: the print cells of tests/ab3;
  intrinsic-int, -int-lib and -frac with and without the checking); the
  list in `prev-intended/4.5.txt`. No library file changes.

## Findings of task 4.8 (AB3 mode)

- **Where the rules sit.** The rework changed only shared code (eval.c,
  exprtyping.c, tokens1.c, compilerlib); no `ab3*.c` file has a rule of
  its own (D-029), so blitz2-ab3's AB3 mode compiles every expression as
  blitz2 does. Checked with throw-away AB3 copies of all 33 expr-tsr
  tests of `tests/blitz2` and of select-case-exact (the keywords `MOD`
  and `NOT` in upper case, as AB3 mode needs; the compile-error data
  sources left out; runtime error checking as in the originals), run
  with the cells `ab3` and `amiblitz3` (reports/section4-8-report.md):
  of the 150 + 4 cases blitz2-ab3 fails the same 13 as blitz2 (the
  constants of tasks 3.2/3.4, below) and three more, each by a library
  that AB3 mode links from AmiBlitz3 instead of the port's: nothing in
  the compiler differs between the modes.
- **The three library differences.** (1) A whole `Mod` calls modlib
  (`domodlong`, `domodword`), and AB3 mode links AmiBlitz3's modlib,
  which has the original's sign rule (#1197): `7 MOD -3` is 1 and
  `-7 MOD -3` -4 in AB3 mode, -2 and -1 in blitz2 (the Quick and Float
  `Mod` are the port's code and floor in both modes). The spec requires
  both modes alike, and docs/blitz2/deviations.md's row of #1197 says
  "both modes": decided 2026-11-28 (user, "Ok, wie empfohlen"): AB3 mode
  keeps AmiBlitz3's modlib, as for #1189; the spec, the #1197 row and the
  variant row `tsr_mod_sign` name the exception.
  (2) `^` with a negative base keeps AmiBlitz3's library 44 (#1189, the
  user's decision of 2026-11-22, the row of `^`): `r.l=v^n` 15 for
  `v=-2.5`, `n=3`. (3) AmiBlitz3's `Frac` takes a Float, so `Frac` of a
  48.16 value is the library's call, not the inline code (the
  intrinsic's library form, as in the row `intrinsic_int`): the value is
  the same (.5), only the call count of expr-tsr-intrinsic differs.
- **The 14 expr_tsr failures on main.** 13 are the cases of blitz2's
  expr-tsr tests that wait for tasks 3.2/3.4 (const-point 3, const-whole
  3, conv-whole 2, div-exception, div-whole, fold #1229, quick48
  cut_under_long, shift-top below_another_operator); the fourteenth,
  `ab3_expr_tsr_ab3__ab3_scenarios`, fails at the check that fails in
  div-whole and div-exception (`x.q=(7/2=3)` 0: the division of the two
  constants folded with its fraction, task 3.2/3.4) and passes its other
  checks. None of them is AB3 mode's.
- **AmiBlitz3 v3.14.0.** Its compiler computes by the original's rules:
  83 of the 133 measured expr-tsr cases and 3 of the 4 Select cases
  differ (the report lists the values): the
  destination's type computes the operation, Quick operations in 16.16,
  the conversion to a Quick wraps, a Word's `LSR` as a Long, comparisons
  of a wrapped 16.16 sum, `Not` of a Quick on its 16.16 bits (#1209),
  `Mod` without the fraction, no trap for a division by a run-time 0,
  each Case converted to the Select's type (#1238); it refuses bit
  operators and shifts under a Float destination and `Data.b -1.5`.
  Each is a row of docs/ab3/variant.md (`tsr_destination`,
  `tsr_quick48`, `tsr_shift_width`, `tsr_compare`, `tsr_mod`,
  `tsr_mod_sign`, `tsr_div0`, `tsr_select`, `tsr_refused`, and the row
  of #1209); the row `hex_error` now names the rework.
- **Tests.** `tests/ab3/model/expr-tsr-ab3` gets one case per rule where
  AmiBlitz3 differs (destination, 48.16 and saturation, Int and Str$ of
  a 48.16 value, shift width, comparisons, Not, Mod with a fraction,
  Select/Case) and its `amiblitz3` cells, with the measured values as
  deviations (each table with its row); `expr-tsr-ab3-div0` the trap.
  The `ab3` cells pass except `x_compare` (tasks 3.2/3.4); the
  `amiblitz3` cells (oracle) pass.
- **Changed results.** None: no compiler or library code changes; the
  executables of the two tests are of new sources. No PREV_INTENDED
  list.
- **What waits.** The AB3 matrix cases (`tests/ab3/model/exprmatrix`)
  are regenerated by task 6.2; their check on both sides (the matrix
  part of 4.8's verify) runs then, and `x_compare` passes with task
  3.2/3.4. 4.8 stays open until then and until the question of the
  whole `Mod` in AB3 mode is answered.

## Findings of task 3.3 (the reading of constants, #1231)

- **Where the rule sits.** With the classes (`c->tsr`) a constant with a
  point is read by its class (`exprtyping_classify`), not by rule P+'s
  part 2: `is_floaty` takes a constant with a point as a Float only when
  its class is the Float; `const_type` gives a constant subtree with such
  a constant whose class is a Quick or a Float that type (`3/2.0` the
  Quick 1.5, `7/2.0+0.5` 4), never a whole number, except as an operand
  of a bit operator or a shift count (rule P+'s whole part, the same
  value). A constant subtree of Quick class whose value is beyond the
  Quick range is taken as its 48.16 value would be: under a whole
  destination, or whole and without one, the Long rounded down
  (`Str$(42.5*1000)` 42500, `rl.l=-5.25 Mod 2-100000` -100000), else the
  Float. Rule P+ itself (`const_fetch`, `const_isfloat`; the host test of
  P+) is unchanged.
- **The exactness is judged on the written value.** blitz2 gives a
  literal with a point its FFP value as num/den (`p5elemdone`, `p5ffpq`);
  every literal from 128 to 32767 has an FFP value that is a multiple of
  1/65536, so 13333.2 would be an exact Quick. The fetch now keeps the
  written digits (`litwhole`, `litfrac`, `litdigits`, `litexp` in
  libcall.c; `litinexact`: the reduced decimal's denominator divides
  65536) and marks the leaf `inexact` (`exprtyping_node.inexact`, through
  `p5constleaf`); `cls_pcexact` asks it before num/den. The model and
  the host tests give the decimal as num/den and leave the flag 0. The
  read value of a Quick stays the FFP value cut down (spec).
- **The comparisons' routing.** A comparison with an operand of Quick
  class and no Float is the fractional world's exact comparison also
  where no Quick variable is in it (`has_qcls` beside `has_quick`, at the
  root and inside `typed`): `l/3.0>3.2` compares the 48.16 quotient with
  the Quick 3.2 exactly, `w/2<1.5` too (C3 beside the Quick 1.5); before
  both were compared in Float. With 3.3 the routing by `is_floaty` takes
  the classes, so "What of P+ remains" (findings of 4.6) is done for the
  constants. Select: `Select l/3` with `l=10` no longer matches
  `Case 10/3.0` (select-case-exact `long_quotient_const`; the original
  matches).
- **Kept.** A folded root keeps the build's code where `p5same` finds
  its type the wanted one (`x.f=0.5`, `x.q=0.1`: the same value); the
  exemption of a constant at a Quick destination in `p5end` stays (#1070:
  32767.9999 is a Float class, the build's Quick saturated alike). The
  value of a folded constant expression in the type its class gives is
  `const_value`'s exact one; where the build's type equals the wanted
  one `p5consteq` keeps the build's fold (task 3.4: "p5consteq/
  p5constapply compare the value").
- **Tests.** The bug-orig test of 2.2 (`compiler-point-whole-div`) is
  FIXED (`fixed-orig = 1231`); expr-tsr-const-point
  `print_point_and_no_fraction` and `beside_whole_numbers` and
  expr-tsr-conv-whole `negative_fractions` pass; the host test
  test_exprtyping gets the new codes (`q*0.5`, `l*0.5`, `l/3.0>3.2`,
  `w/2<1.5`) and a case for the written value (13333.2 with its FFP
  num/den: a Quick unmarked, a Float marked). Rewritten by P3 with the
  value before in a comment: expr-constmod-right (`0.5-6 Mod 4` -2; the
  original's -2 is no deviation any more), expr-constmod-larger
  (`-0.5-5.25 Mod 2` -2), expr-q48-cut-down (`qt*0.5+lz`,
  `(qt+lz)/2.5` -1), expr-q48-paths (`1.5-l` -99, `qn*0.3` -1,
  `qn*1.5` -3), expr-top-div-trunc `pointconst` (-2, -2, -2, -3, 0), the
  AB3 case `plain` `byte_fraction_const` l8 (`rb.b=-1.5` -2; AmiBlitz3's
  -1 the deviation of its cell, variant row `tsr_point_constant`).
- **Still failing, not 3.3's.** Of the 14 expr_tsr failures of main:
  const-point `beside_a_quick` (`x.q=(0.1=0.1)`, #1230, 3.4), const-whole
  (3: the fold of whole constants, 3.2/3.4), conv-whole
  `beyond_the_range` (`rl.l=f` with `f=1e10`: the conversion of a Float
  beyond the Long range, not a constant), div-exception and div-whole
  (`x.q=(7/2=3)`, 3.4), fold `mod_over_a_division_1229` (3.4), quick48
  `cut_under_long` (`p=1/65536`, 3.4), shift-top
  `below_another_operator` (3.4), ab3 `x_compare` (3.4). The matrix
  cells (corpus_exprmatrix_*, ab3_*_01, the generated bug-orig matrix
  tests compiler-expr-1188-db-a/b) expect rule P+'s values for a
  constant with a point under a whole destination (`vb - -1.5` -1, now
  -2): they are regenerated by task 6.1/6.2. expr-constmod-sign `printed`
  (`NPrint q+(-1 Mod 40000)` 39999.5, the test expects 39999) and
  expr-top-div-trunc `topdiv` (a division by 0 now traps, task 4.7)
  fail on the base already.
- **Changed results.** Executables only, no library file, no corpus
  output: of the CD's 724 sources 11 in both modes (corpus_cd_prev,
  corpus_cd_ab3_prev: CHECKS, FUN_EXAMPLE4/4AGA/6/6AGA/7AGA,
  LINE_TORUS4/5, WBSNAKE, QUIKASM, EXPLORER1.4; QUIKASM grows most, about
  1.7 KB, by `vl(cw)*.75` and `windhp LSR 3+1.5` in 48.16), the corpus
  programs t02_float, t03_str, t40_print, t41_io (corpus, corpus_runerr;
  in ted_ab t02_float and t03_str), the ab3_cli case `int_tests_nostop`,
  the expression matrix's sources and the tests with such constants:
  217 entries in `prev-intended/3.3.txt`.
- **Cost.** bq48 `wwmulhaddz` (`rw=w*0.5+z`: 0.5 a Quick, 48.16 instead
  of Float) 386.6 cycles per call (budget 1952); the other budget failures
  of perf_bmath and perf_bq48 in this run have no constant with a point
  (qmul, ldiv, xlmulq ...) except `xqmodc` (`x=q Mod 1.5`, 592.6 against
  572; 1.5 was a Quick there before too, not measured on the base);
  budgets.txt unchanged.

## Findings of task 3.4 (folding = variable form)

- **Where the rule sits.** A classed constant subtree (exprtyping_classify
  has set `cls`; `exprtyping_foldcls`) is folded by its classes (`cls_val`
  in exprtyping.c, the rule table of the model's `tsr_eval`): a whole
  number in its width (wrapped; `/` towards zero, `Mod` floor), 48.16 as
  int64 with a product or quotient cut down (`exprarith_q48_down`, Q1), a
  Float exactly from its operands' values (a literal its FFP value; rounded
  to FFP where the code takes it, as the fold before), a comparison on the
  full values, the bit operators on the whole parts, the shifts as the
  68000 (#1233: the count modulo 64, `LSR` in the operand's own width,
  `LSL`/`ASL` as a Long, a Quick's `LSR` on its 16.16 bits, the shift
  exception E with 16 fraction bits). `const_value` (the typing pass),
  `exprtyping_constvalue` and eval.c's `p5qval` give that value, so the
  operand typing beside a constant (range bounds, `has_long`, the
  whole-width rule) sees the variable form's value too. A refused
  classification leaves no class behind (`cls_clear`); without classes
  (the host test of rule P+) the fold stays P+'s exact one.
- **The build's code compared by its value (#1236).** `p5consteq` and
  `p5constapply` keep the build's code of a constant subtree only where it
  gives the class value: `p5buildval` folds the subtree on the build's
  decisions (`p5todaybin`, exprfold; a Long `Mod`, which the build does not
  fold, by domodlong's value; lmullib's product only inside the Long
  range), `p5constsame` compares the bits in the type taken. A subtree of
  Float class keeps the build's FFP fold (its code is run, so its value is
  the variable form's). A lone literal is the constants' reading (task
  3.3), compared as before.
- **The root.** A constant subtree at the root is taken in rule P+'s type
  where that type holds the value (a whole value of a whole, Quick or
  Float type that fits; a 48.16 value as a Quick; a Float as a Float), else
  in the destination's type, converted at compile time as its class
  converts (`p5encode`: a Float cut towards zero, else rounded down, the
  low bits kept; to a Quick rounded down and saturated, the left-shift wrap
  J wrapped), without a destination in its class's type (a 48.16 value a
  Quick, a Long or a Float as the no-destination rule says).
- **Constants with a point.** Before task 3.3 the fold of a constant with
  a point by its class disagreed with the variable form beside it (P+'s
  reading, a Float under a whole destination: expr-constmod-right
  `rl=0.5-6 Mod 4` -2 against -1), so the first commits left such subtrees
  to rule P+'s fold; with 3.3 on main (0a8fe5db6) the commit of #1225
  removes that exclusion, which also closes #1230 (both sides of
  `(0.1=0.1)` a Float). The host test gives its literals their FFP value
  and `inexact`, as p5elemdone does.
- **#1236 already gave the expected values.** At ddb0260f2 the issue's
  cases print and compare as the variable form (tasks 4.2 and 4.4 route
  every operation of Quick class through the pass's 48.16 code); the
  comparison by value (the commit of #1229) closes the mechanism, the
  commit of #1236 is its test. Likewise #1230's test needs no code of its
  own after the commit of #1225.
- **Tests.** Host: test_exprtyping folds the constant form of every
  matrix cell (each operand a constant of its set's value) and every
  operator on pairs of 28 constants (whole of each width, fractions exact
  in 16.16 and not, beyond the Quick range) in eleven contexts, and compares
  the folded value, taken by the model as a variable of the root's class,
  with the model's value of the variable form (EM_RULES_TSR); a Float root
  is left out (the FFP fold of the build, above). Emulator:
  expr-fold-division (`fixed = 1225`), expr-fold-mod-division (1229),
  expr-fold-compare-point (1230), expr-fold-shift (1233),
  expr-fold-shift-quick (1236), the AB3 test tests/ab3/model/
  expr-tsr-ab3-fold with AmiBlitz3's values as deviations (rows
  `tsr_destination`, `tsr_shift_width`), the case
  `print_mod_beside_a_quick` of expr-tsr-fold (no destination: the 48.16
  sum printed, a shape that expr-constmod-sign no longer has since it
  stores the sum in a Long, fef11827f). The expr-tsr cases of 3.4 pass:
  fold `mod_over_a_division_1229`, quick48 `cut_under_long`, shift-top
  `below_another_operator`, const-whole (3), div-whole, div-exception,
  const-point `beside_a_quick` (#1230) and the AB3 `ab3_scenarios`. Still
  failing: conv-whole `beyond_the_range` (`rl.l=f` with `f.f=1e10`, a
  conversion of a Float variable, not a fold).
- **Changed results** (against 219827010): the executables with a
  constant subtree whose class value differs from the build's fold or
  whose fold moves to the pass's code: of the CD's 724 sources six in each
  mode (the LINE_TORUS1-6 demos, `(2*Pi)*(#sc1/#num)`: 4/200 the 48.16
  quotient under a Quick, as `(2*Pi)*(a/b)`), the corpus t01_int and
  t10_sort (output unchanged; ted_ab 06-compile, 29-cmp-t10_sort), the
  matrix's constant cells (corpus_exprmatrix, the AB3 matrix and the
  bug-orig cells of #1188, regenerated by tasks 6.1/6.2), the expr-tsr
  tests of the issues, expr-constmod-exact, expr-tsr-ab3 and the new tests.
  The list: prev-intended/3.4.txt. No library file changes.
- **What of P+ remains.** The typing of a constant subtree (`const_type`,
  `const_flow`) still gives it rule P+'s type, now from the class value;
  `has_long` forces Mod's 48.16 and the P+ forms of `frac_side`,
  `frac_operand` and `typed()`'s wanted type remain for Mod, the bit
  operators' operands and the comparisons' routing: tasks 3.1/3.2 stay open.

## Findings of task 3.5 (the warnings)

- **The sites, checked against the classes.** `p5typewarn` (eval.c) is
  called by `p5end` for every expression the pass types, under its wanted
  type (a destination, a typed parameter of a procedure or a library
  command, a `Function Return`, an array element, a `For` limit; none for
  `Print`, a condition and a `Case`), and raises one warning per name and
  expression for each exception `exprtyping_classify` marks. Since tasks
  4.1 to 4.8 the code takes the same classes, so the warning stands where
  the exception changes the code. Checked on the emulator (blitz2-ab3, AB3
  mode), the warnings against the values where the value tells the
  exception apart: with a warning (and the exception's value) `x.q=w/9`, `y.q=4/2`, `pq{1/16}`, `Function Return w/9`
  of a `Function.q`, `QAbs(w/9)`, `Frac(w/9)`, `Len(a$)/3`, a NewType field
  and a field through a pointer divided by 3 under a Quick, `aw(1)/3` of a
  Word array, `Peek.w(&w)/9`, `ar(1)=w/9` of a Quick array, `For i.q=1 To
  w/9`, `x=w/9+3`, `x=(w/9)*2`, `z.q=-(w/9)` (divfrac); `NPrint q+w/2`,
  `x=q+w/2`, `If w/2>q`, `While q<w/9` (divquick); `f1.f=q/100`,
  `pf{q/100}`, `Function Return q/100` of a `Function.f` (floattop);
  `a.q=1 LSR 7`, `(1 LSR 7)+(1 LSR 6)`, `qa+3 LSR 3` (shiftfrac); `b.q=1
  LSL 16`, `pq{1 LSL 16}` (shiftwrap). Without a warning and with the
  standard value: `ar(w/9)=1` (an index), `Abs(w/9)`, `Int(w/9)`,
  `Sgn(w/9-22)`, `Select w/9` (Case 22 matches), a `Case w/9` (no wanted
  type, no Quick beside it), `r.l=w/9`, `NPrint w+v`, `NPrint w/9`,
  `x.q=q/2`, `s.l=1 LSR 7`. No site had drifted; none was changed.
- **`longwrap`** (added): in `p5typewarn`, for a root under a wanted Long
  (a destination or a typed Long parameter) that is a constant expression
  (`p5folded`) of Float class whose value cut towards zero is beyond the
  Long range: `r.l=1e10`, `r=-3e9`, `r=1e5*1e5`, `r=-(1e10)`,
  `r=1.5*3e9`, `pl{1e10}`. None for `s.l=f` (a Float variable), `r=q*1e10`
  (not a constant), `u.l=2e9` (in the range), `ww.w=1e10` (a Word: the
  spec names the Long only) and `x.q=1e10` (a Quick saturates). The value
  is the conversion's: today `r.l=1e10` still gives 2147483647 (SPFix at
  run time) until the f2l step gives the wrapped value; the warning does
  not depend on that code.
- **Limits.** An expression the pass does not type (`p5fail`: deeper than
  `P5DEPTH`, a leaf of a type it does not know, a string in it) has the
  build's code and no class, so it gives no warning; a literal with a
  point beyond the pass's range (`p5ffpq`: more than about 2^60, e.g.
  `r.l=1e19`) makes the expression one of these, so it gives no
  `longwrap`. A literal with a point whose whole part is 8388608 or more
  (`r.l=2147483647.0`, `r.l=-2147483648.0`) is "Numeric Over Flow" at
  compile time (`fetchnum`, blitz2.s:10734), on the base too.
- **Tests.** Console (tests/ab3/model, cell ab3): warn-divfrac,
  warn-divquick (the scenario "A typed parameter and no destination" and
  a comparison), warn-floattop, warn-shift (shiftfrac, shiftwrap),
  warn-longwrap, warn-none (rc 0, no entry), warn-divfrac-many (10 places,
  all on the console, rc 5). Editor (tests/blitz2, cells port and
  orig195, `extension = 1235`): warn-types (one place of each of the
  seven warnings, no entry, the original none), warn-types-none (no warning in either cell; not an
  extension test, as the original gives none either). ab3_cli:
  `typewarn_r` and `typewarn_off` (`-r -w none`, `SAME`: the executable
  unchanged with the warnings disabled), `typewarn_werr` (`-werr
  divfrac`: rc 10, no executable) and `typewarn_err` (deliberately broken
  input: a refused expression with a whole division under a Quick gives
  the error and no warning, the line before it its warning).
- **Changed results.** No executable, library or corpus output. The
  compiler's console output of the new ab3_cli case `typewarn_r` differs
  from the prev build (5bd0ee5e6 has no `longwrap`): its executable is the
$1- **The editor shows no type warning** (user's decision of 2026-11-29,
  rounds/tree "seven open points", point 6, option (a)): no requesters
  for now. `typewarnend`, the queue and the at-most-8 count are removed
  (parse.c); the console prints every place. The editor's earlier text
  (`Warning: line N: TEXT [NAME]`, then `Warning: NAME: K more`, at most 8
  places per name) is suspended until a non-blocking display is decided in
  a change of its own (TODO.md). The setting WARNINGS still acts in the
  editor: OFF silences and ERRORS makes a type warning an error.

## Findings of the f2l step

- **The place.** Every conversion of a Float to a Byte, Word or Long goes
  through convtable's floattobyte, floattoword and floattolong
  (`floattolong2`, eval.c): an assignment, a whole parameter of a
  procedure or a library command, an array index and
  every other `convtype`/`convprep` from T_FLOAT to a whole type or an
  address (the table's column 6 is floattolong too). `floattolong2` now
  calls compilerlib's `f2l` (`qtof2(f2l)`) instead of mathffp's `SPFix`
  through `getffpbase` (`fdo2(-30)`); `convprep` asks for `f2l` where it
  asked for the FFP base. A Byte and a Word keep the low bits of the Long
  (no code, as before), the overflow checks of runtime error checking
  (`ftobover`, `ftowover`, `ftolover`) stay before the call. No other place
  converts a Float to a whole type in compiled code: the fold does not
  fold a Float conversion (`exprfold_conv`), a constant with a point is
  made whole at compile time only where `makeint`'s `SPFix` does not
  overflow (under a Byte or a Quick type so far, Data.b), so in the Long
  range, where `f2l` gives the same value; `r.l=1e10` is a Float constant
  converted at run time (case `beyond_the_range_parameter_and_constant`).
- **Not changed.** The Float `Mod` (`p5fmod`) keeps its `SPFix`/`SPFlt`
  pair: it is the Float quotient cut towards zero inside a Float
  computation, not a conversion to a whole destination (beyond the Long
  range it saturates the quotient; a question of the Float `Mod`, not of
  this rule). The libraries' own uses of `SPFix` (mathtranslib, vallib,
  floatquicklib, ...) are library behaviour, not code generation.
- **No SPFix kept.** design.md "3. Optimizations that keep the value"
  allows the shorter form only when it gives the rule's value for every
  operand value; `SPFix` saturates beyond the Long range, so it never
  does for a Float that is not known at compile time.
- **Size.** A conversion site is `jsr f2l` (6 bytes) instead of
  `getffpbase` (nothing when a6 already holds the base, else a JSR) and
  `jsr -30(a6)` (4 bytes); a program that did not link compilerlib before
  now links it (D-027; e.g. compiler-pow-negative-base 14540 -> 16236
  bytes), one that did grows by a few bytes or shrinks.
- **Tests.** expr-tsr-conv-whole: `beyond_the_range` (`rl.l=f`, f=1e10:
  1410065408) passes; the new cases `beyond_the_range_word_and_byte`
  (3e9 and -3e9 to a Long, 2^31, the low word and byte of 3e9) and
  `beyond_the_range_parameter_and_constant` (a Long parameter, the
  constant 1e10) pass in the port; the original's saturated values are
  their declared deviations (measured with blitz2 1.95). The other
  expr-tsr tests pass. The matrix cells of `^` under a whole destination
  beyond the Long range (db/dw/dl/pw/pl `pow` cells, 142 checks; the
  tests corpus_exprmatrix_db_a_base_01__cells,
  bug_orig_compiler_expr_1189_dl_b_01__cells and
  bug_orig_compiler_expr_1189_pl_b_01__cells fail newly) now give the
  wrapped value where their expectations still saturate: they are
  regenerated with the matrix (tasks 6.1, 6.2).
- **Speed** (bmath, against the prev build in the same build directory):
  `c=f1` (bmath.f2l) 224.1 -> 195.1 cycles (the FFP base is no longer
  got); `c=Abs(a)` (bmath.abs, Abs is a Float function, a6 already holds
  the FFP base, so the old code was the `SPFix` call alone) 736.1 ->
  750.6, over its budget 747: for 123456 `f2l`'s long shift by 15 is
  slower than the ROM's `SPFix`. bmath.ldiv32 1255.1 -> 1256.6 (budget
  1256; no Float in its loop). The budgets are not changed here (task
  5.1). bcompilerlib's f2l loops are unchanged (180.6, 136.6).
- **Changed results.** Every executable with a Float -> whole conversion:
  46 of the CD's sources in each mode, the corpus t02_float, t11_math,
  t152_poly, t156_bmpoly, t157_chunky, t162_anim, t72_wedit and
  t64_serialrx (outputs as before; ted_ab 29-cmp-t02_float and
  29-cmp-t11_math), the matrix programs, the tests' programs (blitz2 and
  AB3 mode) and ab3_cli's inc_datetime; the list in
  `prev-intended/f2l.txt`. No library file changes.

## Findings of tasks 3.1, 3.2 (the last P+ parts)

- **The tool.** Each family's switch was checked on the host first: the
  pass of the commit before and the new one, both run after
  `exprtyping_classify` as blitz2 runs them (`p5end`), on every cell of
  the matrix in its context, the chains and order pairs of the analysis
  and every chain of two operators of twelve operators and fifteen
  operand kinds in three bracketings under each destination and none
  (8,789,532 expressions); every decision of every node (path, operand
  types and formats, result, fast path, the consumer) compared. A changed
  decision is a changed code; the value changes among them were run on
  the emulator. The differ is a throw-away program (scratchpad), not part
  of the repository. From 45101e5da to the last of these commits
  1,165,414 expressions change a decision and none its refusal: what
  compiles is unchanged.
- **Mod (has_long).** A Mod of Quick class is computed in 48.16, in 16.16
  only where that is value-identical: both operands held exactly in 16.16
  (`q16_wide`: a constant in the Quick range, a Byte, Word or Quick
  variable, an operation of whole class whose code gives a Byte, Word or
  Quick, a Quick shift whose code is the 16.16 one, a Mod of such
  operands); a 48.16 Mod takes every Mod below it to 48.16. Rule P+'s
  `has_long` (and its force from the destination: a wanted Long, a wanted
  Byte, Word or Quick with a Long in the expression) is no longer asked
  under the classes; it stays for the pass without classes (below,
  "Not removed"). 17,918 of the expressions change their decision: under
  a Long destination `q Mod 2` is now 16.16 (rule P+: 48.16 because a
  Long is wanted), a Long variable inside a comparison operand no longer
  makes the Mod 48.16 (`1.5 Mod (l<f)`: the comparison is a Word), and two
  value changes where P+ took a value beyond 16.16 into 16.16: a whole sum
  of Long class that P+ typed as a Word sum (`q Mod (w+w)` with q=1.5,
  w=30000: P+ -5534.5, now 1.5; the original 1, a declared deviation of
  the new case `long_operand` of expr-tsr-mod) and a constant subtree
  beyond the Quick range (`b Mod (40000+1.5)`). No executable of the CD,
  the corpus or ted_ab changes; the changed results are the matrix
  programs of Mod under a Long destination and the tests with such a Mod
  (24 entries, prev-intended/3.1-3.2.txt).
- **The wanted-type cases of `typed()` (whole operations, bit operators,
  NOT, `^`).** The type an operation's code may take beyond its operands'
  (`wt`) is under the classes no longer the wanted type but only the whole
  type of a destination that wraps, as it reaches the node through the
  operators that keep the low bits (`ctx.wrap`; at the top also where the
  root goes through the fractional world, `frac_other`): the narrow code
  of design "Optimizations that keep the value". A wanted Quick or Float
  (and the Float of a comparison) no longer makes a whole operation a
  16.16 or Float one (`x.f=w+v`: the Long sum converted, before a Float
  add; `x.q=b AND b`: a Byte AND converted, before a Quick AND); a Float
  class node is a Float operation by its class; `^` takes each operand
  straight to a Float (before through the wanted Quick or whole type).
  811,037 of the differ's expressions change their code, by the rule
  value-identical but for the cases named below (a whole operation in its
  operands' type where `wb_type` shows its class value exact, else
  widened; the conversion at the end). Changed results: 14 of the CD's
  724 sources in each mode (corpus_cd_prev, corpus_cd_ab3_prev), the
  corpus t02_float (corpus, corpus_runerr; output as before) and
  t64_serialrx (corpus_serial, corpus_serial_runerr; output and serial
  data as before; found after the commit, its two entries added with the
  fix of the Float Mod), ted_ab 29-cmp-t02_float, the matrix programs of
  the Quick and Float destinations and the tests' programs (127 entries
  more in prev-intended/3.1-3.2.txt). The value tests of
  blitz2, AB3 mode, the regressions and the corpus outputs pass as before;
  the value changes in the matrix cells and a regression of a Mod of
  Float class: below, "The matrix cells against 45101e5da".
- **The shifts' wanted type.** A whole shift's code type is the left
  operand's or `wt` (a wrapping destination), no longer the wanted one
  (`whole_shift`); a constant shifted below the top is read in its
  smallest type, not in the wanted one (`const_type`; only a constant
  alone at the top is read in the wanted type, the conversion done at
  compile time). Under a Quick destination `b+(3 LSL b)` shifts the Byte
  3 by the build's Long handler instead of the Long 3. 39,844 of the
  differ's expressions change their code, by the rule value-identical (a
  whole LSL, ASL as a Long, LSR, ASR in the left operand's width
  regardless of the type the build's handler starts from). Changed
  results: the CD's EXAMPLES/TOOLS/INTUITOOLS.BB and SHAPESMAKER.BB in
  each mode (4 entries more); the value tests as before.
- **The comparisons' routing and the Float reaching an operand.** Under
  the classes `is_floaty` is the class: a node of Float class, a
  comparison with an operand of Float class (rule P+'s reading of the
  constants and its adjustment for a constant beside a Quick are not
  asked); a whole operation in a comparison is no longer at least a Long
  (`cmplong`: `b+c>150` a Byte sum, its Word compared); the root of Float
  class under a Quick destination or none is typed as under a Float
  destination (rule P+'s part 7, `reachedf`, is not taken), and a bit
  operator, shift or NOT that a Float operation or comparison takes is
  typed by its operands and converted by the operation that takes it (its
  node no longer marked as a Float of its own). 566,098 of the differ's
  expressions change their code. Two value changes:
  - a constant sum with a point that is a Float by its operands compared
    with a Quick is compared in Float (`q=3.1 : (0.1+3=q)` 0; rule P+
    compared it exactly as a Quick: -1; the original 0): spec "A constant
    with a point is read by its operands" (0.1 beside the whole 3 is a
    Float). `(3.1=q)` stays -1 (3.1 beside the Quick: a Quick; the
    original 0). expr-tsr-compare `a_float_constant_beside_a_quick`.
  - a NOT whose whole value a Float operation took was emitted as if it
    were the Float's bits (`q=1.5 : f.f=2.5 : b.b=3 : rq.q=q+(f+Not b)`
    3.96875, `rw.w=((Not b)+f<0)` 0; under a Float destination it was
    right): now 0 and -1 (the original refuses the first, gives -1 for
    the second). A port bug of the pass, not of the original; tests
    expr-tsr-bitop-float `not_in_a_float_sum_under_a_quick` and
    expr-tsr-compare `a_not_in_a_float_comparison`.
  Changed results: the executables of expr-q48-bigconst,
  expr-tsr-bitop-float, expr-tsr-compare, compiler-compare-compound-left
  and compiler-operand-order (5 entries more, 160 in all against
  45101e5da); no CD source, corpus program or ted_ab file.
- **The matrix cells against 45101e5da.** The cells tests (`__cells`,
  263 tests, known to fail until 6.1/6.2) were run with 45101e5da's pass
  and with the new one and their failed checks compared: the only
  differences are the dq and pq Mod and `^` cells with a Long and noise
  of two index cells that read memory beyond an array (i2-neg-cf-J, both
  runs fail with other garbage). These are value changes of the switch
  of the whole operations (above, not named there): a whole Mod or `^`
  with a Long under a Quick destination or parameter is no longer
  computed in Quick with the Long taken as a Quick, so `rq.q=l Mod b`
  with l=100000, b=3 is 1 (before and in the original 2), with
  l=-100000, b=-3 -1 (before -2), `rq.q=l^b` with l=-100000, b=3 the
  saturated $80000000 (before $7FFFFFFF); the expectations of these
  cells are the original's values, regenerated by task 6.1. The first
  comparison also showed a regression of that switch, fixed in the
  commit of this finding: a Mod of Float class (D: `rf.f=l Mod q` with
  l=100000, q=1.5) fell to the Long Mod of the Quick rounded down (0
  instead of 1); it is the exact Float Mod by its class again (case
  `long_under_quick_and_float` of expr-tsr-mod; the original 0 and 1);
  six matrix programs of the Float destinations get 45101e5da's code
  again and leave the PREV_INTENDED list (156 entries with the two of
  t64_serialrx).
  The differ now also checks that every operation of Float class computes
  in Float and every arithmetic one of Quick class in a fractional
  format: no expression breaks it.
- **Cost** (bmath, bq48, bcmp, bmod; one run each with 45101e5da's pass
  and the new one in the same build directory): no loop changes by more
  than 3 cycles per call (the largest: bmath.intn 113.2 -> 110.5, sgn
  212.7 -> 210.0, abs 750.2 -> 752.0, bq48.xqmodh 626.7 -> 624.5,
  xldivq 1945.7 -> 1947.5); budgets.txt unchanged (task 5.1).
- **Not removed: the pass without classes (an open question, answered
  2026-11-29: "Decided and removed" below).** Under
  the classes rule P+ now decides no type, format or path any more (a
  constant under a bit operator is still read as its whole part, a
  shifted one as a Quick, by `const_type`'s P+ branches: the values of
  their classes, taken at compile time); it is left in three places, each
  tied to what compiles:
  1. *Expressions the classes refuse and rule P+ accepts.* When
     `exprtyping_classify` refuses, blitz2 runs the pass without classes,
     rule P+ alone (`p5end`): a constant with a point that is a Float by
     the classes (not exact in 16.16, not beside a Quick) as an operand of
     AND, OR, EOR, NOT or as the shifted operand, a shift count of Float
     class, a constant shift with a point as count under a Quick
     destination. Measured with the port (blitz2-ab3, BB2 mode):
     `rl.l=b AND 0.1` 0, `rl.l=w AND 30000.3` 30000, `rl.l=Not 0.1` -1,
     `rl.l=0.1 LSL 2` 0, `NPrint 0.1 LSL b` (b=3) .7999,
     `rq.q=0.1 LSR b` .0125, `rq.q=3 LSL 2.5` 12; `rl.l=l LSR (l*0.1)`
     and `rl.l=1 LSL 2.5` are refused by the build already. The original
     (the model's EM_RULES_ORIG) compiles them under a Byte and a Quick
     destination and refuses them under a Word, Long or Float destination
     and without one. The spec (Q17, "Bit operators take whole operands",
     "A shift count is a whole number") refuses a Float operand. No CD
     source has such an expression: with blitz2 refusing every expression
     the classes refuse (a throw-away build), corpus_cd_prev and
     corpus_cd_ab3_prev were unchanged. 714,197 of the differ's
     expressions, 32 matrix cells (the constant shifts with a point count
     under dq and pq).
  2. *Refusals of rule P+ where the classes accept.* `const_flow` refuses
     a bit operator or shift of constants reached with a Float type
     (`rf.f=3 AND 3`, while `rf.f=b AND 1` compiles by the decision of
     2026-11-28), `const_type` a constant subtree with a point as a shift
     count (`l ASR (3/1.5)`, `l LSL -(40000=1.5)`), the Float block of
     `typed()` a constant with a point beside a bit operator or shift
     under a Float destination (`rf.f=1.5 AND b`: kept refused by the
     decision of 2026-11-28 for the shifts and by task 4.1 for the bit
     operators). 130,426 of the differ's expressions, 548 matrix cells
     (df and pf, bit operators and shifts of constants).
  3. The host tests of rule P+ in test_exprtyping (the cases without the
     `[tsr]` tag, against the model's EM_RULES_DECIDED) test that pass;
     they go with it (and the model's rule sets with task 8.0).
  So `const_flow`, `has_long`, `frac_side`'s P+ form, A1 (ETC_TRUNC,
  P5F_LDIV, p5qdivt) and the cut by direction are reached only through
  1 and 2; their removal changes what compiles and waits for the user's
  answer (the coordinator's question). Tasks 3.1 and 3.2 stay open.
- **Decided and removed (the user's answers of 2026-11-29, Q-A "Option
  (a)", Q-B "Option (a1)").** `exprtyping_type` refuses a tree the
  classes refuse (place 1 above: what the classes refuse is refused); the
  pass without classes goes, with `const_flow`, `has_long`, `has_bigconst`,
  `frac_side`'s P+ form, the wanted-type cases of `typed()` (`wt` is only
  a wrapping destination's whole type), `is_floaty`'s and `frac_value`'s
  P+ parts, the part-7 branch of the root (`reachedf`), `quickhere`,
  `cmplong`, `const_isfloat`, `bit_fraction`, `const_quick` and its
  helpers, A1 (`ETC_TRUNC`, eval.c's `P5F_LDIV`, `p5qdivt`, `p5truncd0`,
  the ldiv paths of `p5wholediv`, the cut towards zero under a wanted
  Long) and the cut by direction (`p5down`: every cut rounds down), and
  the P+ host tests of test_exprtyping (the fast path and the floor Mod
  tests kept, now after the classes; test_exprarith's mirrors of the
  removed ldiv and p5qdivt steps go with them). The model's rule sets stay
  for task 8.0; nothing forced their removal. The constants are read by
  their classes only (`const_type`): a Quick or Float class that type, a
  whole value its smallest type (alone at the top the wanted type), a
  shifted operation of whole class its class (an LSR in its width), under
  a bit operator a fraction cut down, a shift count whole by its value (a
  fraction refused, also inside a folded subtree: `counts_whole`). Under a
  wanted Float a constant with a point as an operand of a bit operator or
  NOT, or shifted, stays refused (decision of 2026-11-28; `float_point`),
  now also a whole-valued folded bit operator or shift at the top with one
  (`rf.f=1.5 LSL 2`, as `1.5 LSL b`); a constant count (Q-B) is exempt,
  a count with a point that is no constant stays refused.
- **What compiles now (a differ of 65ff7647c's pass against this commit's,
  a throw-away program as above: the chains, the matrix cells and every
  chain of two of 15 operators and 20 operand kinds in five bracketings,
  each under every destination and none, 54,149,532 expressions; 1,867,742
  change a decision).** Newly refused: 4,261,586 expressions the classes
  refuse (Q-A), and 105,521 whose constant shift count inside a folded
  subtree has a fraction (`300 LSR (3/2.0)`: rule P+ read 2.0 as whole, a
  count 1; now refused as `l ASR (3/2.0)`, Q-B). Newly compiled:
  1,774,283, the forms of Q-B (a bit operator or shift of whole constants
  under a Float destination, `rf.f=3 AND 3` 3.0, `rf.f=3 LSL 2` 12.0, also
  inside an operation, `(3 AND 3)+3`; a constant count whose value is
  whole, `l ASR (3/1.5)`, `b LSL (1+1.0)`) and, by the same reading of
  the constants by their classes, forms Q-B does not name (open point of
  the report): a constant bit operator of exact constants with a point
  inside an operation under a Float destination (`rf.f=(1.5 AND 3)+b`,
  the whole part 1 + b; rule P+ refused it but compiled
  `rf.f=(1.5 AND 3)/1.5`), a whole-valued constant subtree with a point
  that rule P+ took as a Float (`NOT (b+-(40000=1.5))`,
  `b LSL (b+-(40000=1.5))`, `(40000 AND 1.5) LSR b`), and NOT of a Quick
  constant beyond the Quick range (`NOT (40000*40000*1.5)`).
- **The code of the constants.** A folded constant's type is no longer
  rule P+'s flow typing: `x.b=3+3` is the Byte 6 (before the Word 6
  converted), `x.l=3=3` the Long -1 (before a Word converted), a constant
  beside an operand its smallest type (`(3+-8)+w`: a Byte, before a
  Word); the values are the same, the code shorter in places. Changed
  executables: 19 of the CD's 724 sources in each mode (none changes whether
  it compiles), the corpus t01_int, t07_pre, t20_strfunc (output as
  before), ted_ab 06-compile and 29-cmp-t07_pre, the tests'
  programs (prev-intended/3.1-3.2-final.txt). One value change: a
  shifted constant operation of Long class is shifted in its class's
  width (`r.l=(3+-8) LSR b` with b=1: 2147483645; the pass before took the
  constant as rule P+'s Word and decided a Word LSR, by that decision
  32765, not run), case `a_long_constant_sum_shifted_right` of the
  new test expr-tsr-const-bitshift. A subtree that rule P+ computed in
  Float because of a constant with a point of whole value
  (`r.l=3+-(40000=1.5)+w`) is now whole, exact where the Float was not.
- **The original on Q-A's forms (measured, blitz2 1.95 with the CD's
  libraries, expr-tsr-const-bitshift's data sources):** `rb.b=Not 0.1`,
  `rb.b=0.1 LSL 2` and `rq.q=3 LSL 2.5` compile, `rb.b=w AND 30000.3` is
  refused there too (the model's EM_RULES_ORIG reading above, a Byte
  destination, does not hold for it); the constant forms of Q-B
  (`rf.f=3 AND 3`, `l ASR (3/1.5)`) are refused.
- **The matrix programs.** dq-a-base-01, dq-b-base-01, pq-a-base-01 and
  pq-b-base-01 hold Q-A's cells (`rq=3 LSL 2.5`, `pq{-3 LSL 3.5}`) and no
  longer compile: their `__cells` tests fail as a whole until task 6.1
  regenerates the matrix.
- **The documentation table.** `docs/blitz2/expression-type-tables.md`,
  "Constants beside an operand", is generated from the pass
  (`ett_pplus_beside`, now after the classes): its rows show the classes'
  types (1.5 beside a Byte the Quick of the 48.16 operation, 5 beside a
  Word the Long the whole-width rule computes in); the page is rewritten
  by task 7.1.

## Findings of the Float Mod beyond the Long range

- **The decision.** The user's answer of 2026-11-29 (point 4, "Option
  (a)"): the whole part of a/b of a Float `Mod` is found in Float, not by
  `SPFix`, which saturates at 2^31 (`f.f=1e10 : g.f=3 : rf.f=f Mod g` was
  about 3.56e9; the constant form `1e10 Mod 3` and the original 1).
- **The code.** `p5fmod` (eval.c) finds the remainder on the FFP values'
  mantissas instead of a quotient: |a| below |b| when a's exponent is the
  lower one, else (ma mod mb) doubled modulo mb once per step of the
  exponent difference (at most 127 steps), normalized to FFP; the floor
  Mod's |b| - r by `SPSub` where the signs differ. Its value is the exact
  remainder of the two FFP values, the value the fold of a constant `Mod`
  gives (`cls_val`, exact from the operands' values), so the variable and
  the constant form agree (case `float_quotient_beyond_the_long_range` of
  expr-tsr-mod; the host test "the exact Float Mod's remainder" of
  test_exprarith checks the steps against a 128-bit remainder). A divisor
  0 still calls `SPDiv` (the division trap, D1/D7). A quotient in Float
  (`SPFloor` or the quotient itself above 2^24) would not do: beyond 2^24
  the product b * q is rounded, so `1e10 Mod 3` came out 0.
- **The original.** blitz2.s:9463 `domodf` calls modlib's `modfloat`
  ($D404), which cuts both operands with `SPFix` and takes the Long `Mod`
  (libs/acidlibs/modlib.c, `domodfloat`; "now a long"): 1e10 is cut to
  2147483647, whose remainder by 3 is 1, the right value only by chance
  (-1e10 Mod 3 is 1 there, the floor Mod 2). `f=100000 : g=0.3 : f Mod g`
  is 100000 there: 0.3 is cut to 0 and the Long `Mod` by 0 gives the
  dividend; the fractions lost are the known behaviour of `modfloat`
  (modlib.c, #222). The port gave .093 (the FFP rounding of b * trunc(a/b))
  and now gives the exact remainder of the FFP values 100000 and 0.3
  (0.3's FFP value is not 0.3 exactly, so not 0.1; not measured).

## Findings of task 6.1 (the matrix regenerated)

- **The generator.** `exprmatrix expect` makes the named cells by the
  rework's rules (`EM_RULES_TSR`; `EM_RULES_PORTFIX` is now that set): a
  named cell is one whose value under the rework's rules differs from the
  port's before it (`EM_RULES_PORTNOW`, the base of every other class, as
  before); the classes of the rework are the three of #1216 (another
  value, compiles now, refused now) under the issue #1235, an extension of
  the port by Q19 ("Ein Issue, extension"): `compiler-expr-1235-CTX-SET
  [-now][-u|-c]-NN` and `compiler-expr-1235-refused` with `extension =
  1235` and 1.95's values as the deviations, no `BUG(orig)` line. The
  `compiler-expr-1216-*` tests are gone (their cells are cells of #1235 or,
  where the rework gives the port's old value, cells of the other classes
  again). `named-cells.tsv` lists the 5,377 named cells (before: 2,015 of
  P+); 2,318 are in tests with another value, 2,827 in sources that
  compile now, 152 in the refused data sources, 318 left out (a power the
  model does not know whose conversion differs, below). `left-out.txt`:
  385 cells (before 60).
- **Model fixes, each by a decision or a measurement** (every cell of the
  matrix was run on the emulator on both sides, port with the C libraries
  and with the CD's, 2.10 with both; a disagreement with the model is one
  of these or the port bug below):
  1. Under a Float destination a bit operator, NOT or shift that is the
     whole expression with a constant with a point as an operand (the
     shifted one; a count with a point that is no constant) is refused, also
     folded (`rf.f=1.5 AND b`, `NOT 1.5`, `1.5 LSL 2`): "2026-11-28
     type-system-rework: a shifted constant with a point under a Float
     destination" ("Ok, wie empfohlen"), for the bit operators "2026-11-28
     ... bit operators with whole operands under a Float destination" (Q17
     stays), the count by O3. 296 cells the model of 1.3 compiled.
     Refused by the typing (exprtyping_type's `float_point`), not by the
     classes: the model refuses in `tsr_eval`, its class signature is the
     pass's (test_exprtyping).
  2. A constant count of Quick class is whole by its value (Q-B "Option
     (a1)": `l ASR (3/1.5)`), refused with a fraction also folded (O1:
     `300 LSR (3/2.0)`); a count of Float class stays refused, also a
     constant one (as the pass classes it). No matrix cell has such a
     count (host cases).
  3. `^` of a negative base with a fractional exponent is |x|^y in both
     libraries (measured: `(-1000)^-1.5` $84A2B032 with the port and 1.95,
     C and CD libraries); #1189 keeps the sign of whole odd exponents only.
     69 cells the model did not know.
  4. The port with the CD's libraries (the side `originals`): a whole
     `Mod` calls modlib, whose CD form has the original's sign rule (#1197;
     as AB3 mode with AmiBlitz3's, "2026-11-28 type-system-rework 4.8: the
     whole Mod in AB3 mode"); a constant Long `Mod` is not folded under a
     Long destination (nocando: `-1000 Mod -3` -4 there, -1 under .w, .q,
     .f and in Print, measured); a bit operator of a Quick without a Long
     operand is held as a Quick and goes through the CD's quicktofloat,
     which gives 0 as the FFP "-0" $80 (#146; `rf.f=w AND q` 128 for
     w=1000, q=1.5; with a Long operand a Long operation, 0); the CD's
     SPPow drops the sign of a negative base (#1189). 452 cells of the CD
     column.
  5. The original compiler with the C libraries (2.10 with them, the
     model's column `orig-clib`): modlib's floor Mod (Fixed #1197, task 4.7;
     a new flag `EM_R_1197`): `3 MOD 100000` under a Quick type so far is
     $86A30000 there (the Long wrapped to the Quick -31072, the floor Mod).
     The 11 cells where only this configuration differs are left out (an
     agreement or baseline source has no fixed issue that could declare
     it; open point of the report).
  6. A power the model does not know (SPPow's last bits): the rework's
     value is the measured one where the operands and the conversion are
     those of the rules before (`?-` the sign of #1189 as P+ marks it; the
     operands compared by `em_value.sig`), an `If` on a power that is not 0
     is true; a conversion that is not the one before (a Float beyond the
     Long range wrapped, I8 and Q7; a negative or large one to a Quick
     rounded down and saturated) is `?c` and the cell is left out (318
     named cells: dq, pq, the index contexts and the whole destinations
     beyond the Long range).
- **A port bug** (not papered over: the cells keep the original's and the
  model's value and fail): `- -1.5` loses a minus under a whole destination
  and without one: `rl.l=- -1.5` -2 (expected 1, 1.95 and 2.10: 1),
  `NPrint - -1.5` -1.5 (1.5), `ia(- -1.5)` reads outside the array; under a
  Quick or Float destination it is right (1.5). The cells `*-neg-cf-B` of
  db, dw, dl, pl, pw, print and `i1/i2-neg-cf-J` (index, both modes): 18
  `__cells` tests (port side, 10 of them AB3) and 10 `__cells_originals`
  fail for them alone. Reported to the coordinator.
- **The cells changed against the previous expectations** (the model's
  P+ against the rework's, every cell without a string and every index
  cell in both modes, 3,905 cells), by cause:

| Cells | Cause | Example (P+ -> rework) |
|---|---|---|
| 764 | the conversion to a Quick saturates, every operation with a Quick in 48.16 (round 1, spec "The conversion to a Quick rounds down and saturates") | `dq-add-b-l-A` $86A30000 -> $7FFFFFFF |
| 640 | shifts with a whole or Quick left operand compile under a Float destination ("2026-11-28 ... shifts under a Float destination") | `df-lsl-b-b-A` refused -> 24.0 |
| 522 | floor Mod, exact with fractions (Q2; #1197, #1198) | `db-mod-b-w-B` 21 -> -3 |
| 496 | bit operators and NOT with whole or Quick operands compile under a Float destination ("2026-11-28 ... bit operators ...") | `df-not-b-A` refused -> -4.0 |
| 474 | `^` the model does not know whose conversion differs (f2l wrap, Quick saturation): left out (318 named cells; the rest index cells in both modes) | `dw-pow-l-b-A` -1 -> ?c |
| 264 | Q-B: bit operators, NOT and shifts of whole constants under a Float destination ("Zu Frage B: Option (a1)") | `df-not-cb-A` refused -> -4.0 |
| 224 | a Quick shifted with its fraction under a whole destination (round 2 "Bleibt Quick", Q15) | `dl-lsl-q-b-A` 4 -> 6 |
| 144 | right shifts in the operand's own width (Q14 "Eigene Breite") | `db-lsr-b-b-B` -1 -> 31 |
| 133 | a constant with a point exact in 16.16 is a Quick, a Quick to a whole destination rounded down (Q8, round 1; P+: a Float cut towards zero, #1222 F2), 73 of them constant forms (folding = variable form, 3.4) | `db-sub-cf-b-A` -1 -> -2 |
| 88 | `^` with a known value: the conversion to a Quick saturates (57, 19 of them constant forms, 3.4), a Float beyond the Long range wrapped (31; Q7, I8) | `dq-pow-l-q-A` $FFFFFFFF -> $7FFFFFFF |
| 32 | Q-A: a literal with a point as a shift count, also under a Quick destination ("Frage A: Option (a)") | `dq-lsl-cb-cf-A` $000C0000 -> refused |
| 32 | a Quick count rounded down (round 2) | `if-lsr-b-q-A` T -> F |
| 24 | no destination: a 48.16 value printed as a Quick, a Long or a Float (round 2, round 3) | `print-add-l-q-A` 100001 -> 100001.5 |
| 22 | #1225: a constant `/` as its variable form (3.4) | `dq-div-cw-cl-A` 0 -> $0000028F |
| 16 | the destination only converts: a whole product wraps in its width (direction; 3.1/3.2) | `df-mul-l-l-A` 1e10 -> 1410065408.0 |
| 12 | a constant `Mod` as its variable form (3.4; exact with the fraction) | `dq-mod-cf-cl-A` 1 -> 1.5 |
| 10 | a Mod of Quick class with a Long in 16.16/48.16 (3.1/3.2, `has_long` removed) | `dq-mod-l-b-A` 2 -> 1 |
| 6 | #1233: a constant shift as the 68000 shifts (3.4) | `dq-lsr-cl-cb-B` $CF2C0000 -> $7FFFFFFF |
| 2 | Q1: a 48.16 quotient cut down to 1/65536 | `if-div-cf-l-A` T -> F |

  #1229, #1230, #1231, #1236 have no cell (the matrix has one operator
  per cell and no constant with a point without a fraction; the equal
  fraction constants of #1230 compare equal under both rule sets in the
  matrix); #1237 (-32768 Mod -1) and #1238 (Select/Case) have none either
  (no such value set, no Select context); #1232 is the model itself (every
  row above). The overflow check, Int/Frac and the exact Float `Mod` beyond
  the Long range have no matrix cell (no context with the overflow option,
  no function, no quotient beyond 2^31).
- **Against 1.3** (the same count, one mode per index cell, as
  `exprmatrix candidates`): `Mod` 536, `+` 196, `-` 180, `*` 160, `/` 116,
  `LSR` 192 (8 refused), `LSL`/`ASL` 128 plus 28 index cells (16 refused),
  `ASR` 42 (8 refused), bit operators 224, unary 21: as 1.3. Differences
  above 1 %, each a model fix of this task: the cells under a Float
  destination that P+ refuses and the rework compiles 1,400 (1.3: 1,696;
  -296, fix 1: the constants with a point refused by the decisions of
  2026-11-28); `^` 78 known changes (1.3: 58; +20, fix 3) and 288 not known
  (1.3: 871; -583: 376 differed only by the marker of #1189's sign, 162 `If`
  cells on a power that is not 0, 45 of a negative base with a fractional
  exponent, fixes 3 and 6); the index cells of `^` 98 (1.3: 110; -12, fix
  3). The model of 1.3 (prev build's library, the same dump) gives 1.3's
  numbers exactly.
- **The executables.** The generated sources change, blitz2 does not: the
  matrix tests' `_prev` comparisons (249 tests: corpus_exprmatrix_*,
  bug_orig_compiler_expr_*, regression_compiler_expr_refused_*, the AB3
  matrix tests) pass against a prev build of ea600b06c without a
  `PREV_INTENDED` entry (each compiles the current driver with both
  compilers). `prev-intended/6.1.txt` is empty.

## Findings of task 6.2 (the AB3 matrix cases)

- **What changed.** With 6.1 the AB3 tests of the agreement and fixed
  sources lost the rework's cells (a named cell is in no other test), so
  the rework's matrix cells had no AB3 test. `exprmatrix expect` now also
  writes an AmiBlitz3 test of each source of the rework's cells with
  another value (`compiler-expr-1235-CTX-SET[-u]-NN`; not the checked
  index sources, not the sources that compile now, whose cells AmiBlitz3
  refuses as the original does): `tests/ab3/model/exprmatrix/
  compiler-expr-1235-*`, 24 tests, 2,179 cells (74 AB3 matrix tests,
  24,714 cells in all; 273 cells left out as AmiBlitz3 refuses them, 28
  `If` cells on a folded Float constant). Their checks have blitz2-ab3's
  values (the model's rework values with the CD's libraries, whose
  behaviour AB3 mode's AmiBlitz3 libraries share: modlib's sign rule, task
  4.8; #146, #1189, #199, #234); AmiBlitz3's values (1.95's, or the
  measured ones of `measured.tsv`) are the deviations of 2,021 of the
  cells (1,889 checks, 132 lines of the two `Print` tests), with the new
  row `tsr_matrix` of `docs/ab3/variant.md` (the REF_EXPECT of the old
  form).
- **Verified.** `ab3_*__cells` (blitz2-ab3, 74 tests): the 24 new ones
  pass; 8 agreement tests fail only at the cells of the port bug `- -1.5`
  (6.1). `ctest --preset oracle` (181 tests, AmiBlitz3 v3.14.0 against
  `tests/ab3`): all pass, the 24 new ones with their deviations. The
  `ab3_*_prev` comparisons of the 74 matrix tests pass against ea600b06c
  (blitz2-ab3 unchanged): `prev-intended/6.2.txt` is empty.

## Findings of the fix of `- -1.5` (the port bug of task 6.1)

- **Cause.** blitz2 builds a run of minus signs as one node (`negate`:
  `EXN_NEG`, `op` the count; its code one `neg` or SPNeg per sign), and
  the typing pass wraps it as one `ETN_NEG` without the count. Its value
  (`cls_val`, `const_value`; eval.c `p5qval`, the sign parity of
  `p5literal`) negated once, so `- -1.5` was -1.5 and every even run lost
  a sign. Before 0a8fe5db6 (task 3.3) a constant with a point kept the
  build's reading, so the count was never asked; since then its value is
  the class's value: `rl.l=- -1.5` -2, `NPrint - -1.5` -1.5,
  `ia(- -1.5)` index -2, `- - - -1.5` -1.5. A whole constant has the
  same fault where it folds by its classes (`NPrint - -128` -128). An odd
  run (`- - -1.5`) and two runs (`-(-1.5)`) were right; a Float
  destination too (the literal's FFP value with the build's signs).
- **Fix.** `exprtyping_node.even`: a NEG that is a run of an even number
  of signs (set by `p5wrap` from the count). Its value is its operand's,
  taken in the node's class (two negations in one width are the identity);
  the node stays one node for the typing (one step wider, as the code
  negates the whole run in one width). The model and the host test's
  parser keep one node per sign; their classes differ only in that the
  model widens per sign, which gives the same value.
- **Changed results** (`prev-intended/negneg.txt`, against ffe41e13e):
  the executables of the matrix sources with the cells `*-neg-cf-B` and
  `i1/i2-neg-cf-J` (db, dw, dl, pl, pw, print of `-b-agree-01`, i1/i2
  `-j-u-` and `-j-c-` in blitz2, the same minus the checked index sources
  in AB3 mode: 19 entries with expr-tsr-const-point, whose source has the
  new cases). No library file, no corpus output, no CD source.

## Findings of task 8.0 (the P+ rule sets)

- **Removed.** The candidate rules of the decision round that nothing but
  the round used: `exprmatrix candidates` and `exprtables candidate` with
  their README sections, host tests and CMake entries; the candidates C2,
  C4, C5 and C6 of the model (`EM_CAND_C2`, `C4`, `C5`, `C6`, the 32.16
  product with its `wide` register state and `EM_R_C5ERR`, `EM_R_C7KDEST`,
  the branches of `consttarget`, `cmixed` and the operators), `EM_RULES_P`
  (P, the changes 1-6 beside P+) and the test cases of the candidates
  (`test_exprmatrix_model`, `test_exprtables`). The leftover mirrors of
  `test_exprarith` (`fast_ndiv` cut 0 and 1, the NMULF variant without the
  down cut, `q48cut`) are gone: the fast paths exist only in their cut-down
  form.
- **Not removed: `EM_RULES_DECIDED` (P+) and its model.** Three consumers
  need the rule's values and cannot do without the model while the files
  stay byte-identical: (1) `exprtables page` takes every cell of
  `docs/blitz2/expression-type-tables.md` from `em_cand_cell` under
  `EM_RULES_DECIDED` (`cand.c`; the page is 7.1's to rewrite from the
  rework's rules); (2) `issue_rule("1216")` in `expect.c` is
  `EM_RULES_PPLUS`, the marker by which the classes of the matrix tell the
  cells #1216 fixed from the others; (3) the host tests of blitz2
  (`test_exprarith`, `test_exprtyping`, `test_exprtype`, `test_exprfold`)
  compare the compiler's pass without classes with the model under
  `EM_RULES_DECIDED`. `EM_RULES_CANDBASE` (the port before the rework)
  is `EM_RULES_PORTNOW`, no P+ set, and stays with `EM_RULES_ORIG` and
  `EM_RULES_TSR`. What is left of the candidate machinery (C1, C3, C7, the
  parts `EM_R_P*`) is the code P+ runs on.
- **The three consumers, then P+ removed.** (1) `exprtables page`
  generates `docs/blitz2/expression-type-tables.md` from the rework's
  rules: each cell is the class of the operation (B W L, Q the Quick class
  in 48.16, F, illegal) under each destination with the exception that
  gives it (`divfrac`, `floattop`, `shiftfrac`, `shiftwrap`), from the
  model's classes (`EM_RULES_TSR`, `em_exprval.sig`), the bit test
  operators from `exprtyping_classify`; `test_exprtables` checks the
  compiler's classes against the model's on every cell of the page. The
  page is regenerated for task 7.1 (its tick stays with the text part of
  7.1). `cand.c`, `ett_page_opts` with its options and the page option
  `--tsv` (nothing of the page is taken from `exprtype.c` any more) are
  gone; the tables of the flow of `exprtype.c` (`ett_page`, `exprtype.tsv`)
  stay with their tests. (2) `issue_rule("1216")` had no user: no class
  of the matrix carries the issue 1216 (the named cells are #1235's), so
  the entry went without a marker of its own; the matrix is unchanged.
  (3) Of the blitz2 host tests only `test_exprarith` still compared with
  P+ (`test_exprtyping` was already on `EM_RULES_TSR`, `test_exprtype`
  and `test_exprfold` on `EM_RULES_PORTNOW`): its comparisons are on
  `EM_RULES_TSR` with the routines blitz2 takes there (48.16 cut down,
  saturated to a Quick, rounded down to a whole number, the trap, the
  floor Mod, the whole numbers by the Long code); the case of no
  destination (`exprarith_q48_fit` against P+) is dropped. Then the model
  lost `EM_RULES_DECIDED`, `EM_RULES_PPLUS`, `EM_RULES_CANDBASE`, the
  candidates C1, C3 and C7 (`EM_R_CAND`, `EM_R_SCOPEB`, `EM_R_C7K*`), the
  parts `EM_R_P*`, the fixes of P+ `EM_R_1221` to `EM_R_1227` with their
  branches in the flow (`modexact`, `constraise`, the constant of
  `wholesub`), `em_cand_cell`, `em_cand_consttype`, `em_cand_name`,
  `em_cand_title` and `em_exprval.consumer`, with the P+ cases of
  `test_exprmatrix_model` (the #1232 case keeps the original's values).
  Kept: `EM_RULES_ORIG`, `EM_RULES_TSR`, `EM_RULES_PORTNOW` (the port
  before the rework: the flow of `exprfold.c`'s and `exprtype.c`'s tests
  and the classes of `expect.c`), `EM_RULES_PORT`, `EM_RULES_PORTCD`,
  `EM_RULES_FIXED`, `EM_RULES_MATRIX`, `EM_RULES_LIBFIX`,
  `EM_RULES_PORTFIX`. The committed matrix and every Amiga result are
  unchanged.

## Findings of the whole-to-Quick wrap (Q12 of 2026-11-29)

The decision "2026-11-29 type-system-rework: Q12, a whole value converted
to a Quick wraps" (option (d), rounds/tree/decisions.md) replaces, for
whole values, the saturation of the conversion row (I7, task 4.3).

- **The code.** `quicksat` (eval.c) converts a Byte, Word or Long (an
  address as a Long) to a Quick as `convtype` does (`longtoquick`: the
  original's overflow check of runtime error checking, then `swap`,
  `clr.w`), a Float by `f2q` as before; the inline q48sat test for a Long
  and the call of compilerlib's `q48sat` in D7 are gone (compilerlib is
  unchanged; `q48sat` has no caller in the compiler now, `p5sat` keeps its
  inline 48.16 form). `p5end` takes the build's code again for a Long root
  under a wanted Quick (`zq.q=l`): it converts the Long wrapped as it
  fetches it, which is the rule now; only a Float root takes the pass's
  code. A 48.16 root keeps `ETC_SAT`. Every Quick destination goes
  through the same two places (a variable, an array element, a NewType
  field, a Quick parameter, a `Function.q` result), tested in
  expr-tsr-conv-quick `every_quick_destination_wraps`. The constant fold
  (`exprfold_conv`) already wrapped (`longtoquick`); a whole constant at
  the top is converted by `quicksat` at the exit of the evaluation, so it
  wraps with it (`fl=$10000` 0, `fl=40000` $9C400000).
- **The left-shift wrap (J).** For a whole left operand J is now the
  standard conversion; `EVF_QWRAP` still matters for a Quick left operand
  (I6 B, `z.q=q LSL 2`). The classes are unchanged; the warning
  `shiftwrap` is only the Quick left operand's (Q15, below). I5 A's "the sum saturates" holds only for a
  48.16 sum (`u.q=(v LSL 4)+p` with `p=0.5`); a whole sum wraps.
- **The warning `quickwrap`** ("Whole constant wraps in a Quick", bit 8,
  after `datafrac`): `p5typewarn` for a root of whole class that is a
  folded constant under a wanted Quick, when its value is beyond
  -32768..65535 and every constant in it is a `$` or `%` pattern
  (`fetchhex`/`fetchbin` set `litpattern`, `fetchnum3` hands it to the
  pass as `p5node.pattern`), or beyond -32768..32767 otherwise. A `#`
  constant is a pattern when its value comes only from such constants
  (Q14, below). `1 LSL 16` gives it (Q15, below). Tests:
  tests/ab3/model/warn-quickwrap, warn-types (the editor shows none), the
  usage text and test_ab3args.
- **The model.** `tsr_convert` (exprmatrix model.c) wraps a value of
  class `K_W` under `TQ` as J does; `test_exprmatrix_model` checks
  `b+100000`, `l`, `w AND 65532` and `sx AND 65520` wrapped. The page of
  the tables states the conversion (`docs/blitz2/expression-type-tables.md`,
  regenerated).
- **The matrix** (regenerated): 472 named cells of the rework (dq and pq,
  `+ - * AND OR EOR`, unary minus and NOT of whole operands beyond the
  Quick range) are no longer named, their value is the port's before the
  rework again: 392 are baseline cells (`dq-*-base-01`, `pq-*-base-01`,
  +96/+100 per value set), 28 go back into the fixed #1209 tests
  (`compiler-expr-1209-dq/pq-a/b-01`, NOT/OR/EOR of a Long), 52 are
  whole products that the original computes by the CD's quickmult (#199,
  `vb * vl` $93DFFFFF): the new fixed tests `dq/pq-a/b-fix199-01` with
  their AB3 tests, whose AmiBlitz3 values (its quickmult has #199) are
  the deviations under the row `tsr_matrix` (`ab3_variant` maps 199 to
  it; docs/ab3/variant.md: the #199 part of the CD-library row moved
  there). Four `-now` cells per context give the wrapped value instead
  of the saturated one (`100000 OR 1.5` and `EOR` of set A, `-100000 AND
  -1.5` and `EOR` of set B). The `compiler-expr-1235-dq/pq-*`
  tests lose 118 cells each.
- **The CD lines** of the question: `INTUITOOLS.BB:262` `fl=$8000` and
  `CCK.BB2:697` `mx=WMouseX AND $fffc` give the original's values again
  (expr-tsr-conv-quick `a_whole_constant_wraps`, `a_whole_expression_wraps`,
  whose originals cells pass with 1.95's values without deviations). The
  report of task 8.2 (`reports/8.2-cd-aminet-values.md`, line 302) records
  the state before this decision.
- **AB3 mode.** AmiBlitz3 wraps a whole value as the original:
  `ab3_cli`'s `hex_error` (`result2.q = SPFlt_(temp)`, a Long) gives 194
  in both again, so its `.ref.expect` and its row of docs/ab3/variant.md
  are gone; the case `ab3_quick48` of expr-tsr-ab3 checks the wrapped
  `x.q=b+100000` and `z.q=l` without deviations of AmiBlitz3.

## Findings of Q14 and Q15 (2026-11-29: `#` patterns, `shiftwrap`)

The decisions "2026-11-29 type-system-rework: Q14, a `#` constant defined
from `$`/`%` literals" (option (b)) and "... Q15, shiftwrap for a whole
left shift" (option (a)) (rounds/tree/decisions.md). Only warnings change;
the code is the same (every executable byte-identical to the commit before,
checked with the prev build against it).

- **Q14, where the flag lives.** A `#` constant is a `struct label`
  (`refs` 1, the value in `pc`); the label is written into a resident as it
  is (`resconsts`), so the flag is not kept in it: a hash set of the
  labels of the pattern constants (`constpattern`, `setconstpattern`,
  `constpatclear` in parse.c, emptied by `freelabels` and `freeres`).
  `handleconst` records it after `evalconst2`, which notes the constants
  its evaluation fetched (`fetchnum3`: some, and one that is not a
  pattern; `evalconstpat`). `fetchconst` sets `litpattern` from the set, so
  a pattern constant is a pattern leaf of the typing pass as `$8000` is, and
  `#P=#HIRES OR $FF` is a pattern too. The rule is the leaves' one of
  `p5pattern`: `#M=$7FFF+1` is decimal by its decimal 1 (as `fl=$7FFF+1`),
  `#M2=$7FFF+$1` would be a pattern. Without memory for the set a constant
  counts as decimal (more warnings, no other effect). Limit (changed by Q16, below): a resident does not keep how a
  constant's value was written. The user's wish that `#` constants work like C's `#define`
  and keep their tokens is a TODO entry for a change of its own.
- **Q15, what remains of `shiftwrap`.** J sets `ETX_SHIFTWRAP` on the root
  left shift under a Quick destination of a whole and of a Quick left
  operand (cls_shift); the mark still selects the code (`whole_shift`'s
  16.16 shift, `EVF_QWRAP`, the fold's wrap), so it stays, and only the
  warning changes: `cls_mark` adds `ETX_SHIFTWRAP` to the warnings only for
  a node of Quick class. For a whole left operand the 16.16 shift of the
  operand and the Long shift wrapped by the conversion of Q12 give the same
  low 32 bits for every count (both shift by the count modulo 64), so J is
  no deviation there. For a Quick left operand the standard rule shifts in
  48.16 and saturates (`z.q=q LSL 2` with `q=10000` $7FFFFFFF), J wraps
  ($9C400000): `shiftwrap` stays for that case only. A left shift in
  `+ -` (I5 A, I9 A) is a Long without J and never warned `shiftwrap`.
  So the warning is kept (its name, bit 5 and text unchanged; the usage
  text and `-w` list unchanged). `p5typewarn` no longer leaves out a root
  with `ETX_SHIFTWRAP` for `quickwrap`: `y.q=1 LSL 16` warns `quickwrap`
  (65536, decimal), `y.q=w LSL 4` none (not a constant); a Quick root is
  not of whole class, so `quickwrap` never meets `shiftwrap`.
  One difference J still makes for a whole operand, outside the warnings:
  with overflow checking (runtime error checking with its overflow
  option) J converts the operand to a Quick before the shift (`overchk`
  in `longtoquick` checks the operand), while the standard rule would
  check the shifted Long; `y.q=w LSL 4` with `w=$1000` therefore gives no
  overflow error. This is the original's behaviour (the build's 16.16
  shift) and not a type warning.
- **The page of the tables** (docs/blitz2/expression-type-tables.md,
  tools/lib/exprtype_tables): a cell names `shiftwrap` only where it warns,
  the Quick rows of `LSL`, `ASL`; the whole rows are `L`.
- **Tests.** warn-quickwrap: the `#` cases (`#wqw_big`, `#wqw_d`,
  `#wqw_m` warn; `#wqw_hires`, `#wqw_hires OR $FF`, `#wqw_p` do not) and
  `fl=1 LSL 16` with `quickwrap`; warn-shift and warn-types: `shiftwrap`
  by a Quick left operand, `1 LSL 16` with `quickwrap`; ab3_cli
  `typewarn_r`: line 9 `b.q=1 LSL 16` gives `quickwrap` (the source and its
  executable unchanged); test_exprtyping: the warning set of `1 LSL 16` is
  empty, its class mark `Lj` stays.
- **Q16 (2026-11-29, option (b)): constants of a resident.** A `#`
  constant of a resident counts as a bit pattern for `quickwrap`: it warns
  only beyond -32768..65535. `fl=#HIRES` with `HIRES` ($8000) of
  `amigalibs.res` is silent, a resident constant of $10000 or more warns;
  the resident format is unchanged. `fetchconst` tells a resident's
  constant by its position: the labels from `firstlabel` to `lastrescon`
  (`isrescon`, eval.c) are the residents', the source's own are appended
  after `lastrescon`; the walk costs as much as `findadd`'s. The AB3
  extension's constants (`ext_constant`) and the debugger's `#__debug`
  (`debugconst`, a source without the resident) are patterns the same way.
  A source's own constant keeps Q14's rule.
  Only warnings change; the code is the same (prev build against main).
  Test: the case `quickwrap_res` of `tests/ab3/cli` (`ab3_cli_1`; a
  model test cannot take a resident: its cell is the command line without
  `jobline`, and the editor path shows no type warning): the resident
  `quickwrap_res.res` (`blitzres create`: `#wqr_hires` 32768, `#wqr_big`
  65536, `#wqr_dec` 40000); `#wqr_hires`, `#wqr_dec` silent, `#wqr_big`
  and the source's own `#wqr_own=40000` warn. Its prev comparison differs
  in the compiler's output by design (the prev build warns at
  `#wqr_hires`; `PREV_INTENDED=ab3_cli_prev:quickwrap_res`), the
  executable is the same.

## Findings of the Float -> Quick conversion cut towards zero (review 1, F4)

The decision "2026-11-30 type-system-rework: review 1's questions"
(rounds/tree/decisions.md, "(b) Zur Null hin abschneiden") replaces, for
a Float converted to a Quick, I7's floor by the cut towards zero (as the
originals' `fltoqu` and as a Float to a Byte, Word or Long); a 48.16
value still rounds down, saturation stays (Q12).

- **The places.** compilerlib's `f2q` ($D614, the run-time conversion of
  every Float to a Quick destination or parameter, `quicksat`): the
  magnitude `M >> s`, negated for a negative Float (8 bytes shorter: every
  program that links compilerlib changes by them); `exprarith_ffp_quick`
  (its oracle, `libtest_q48`); the typing pass's folding of a constant
  subtree of Float class (`p5encode`, eval.c: `m / d` towards zero); the
  matrix model's `tsr_convert` (`rat_trunc`) and `tsr_convsafe` (a Quick
  from a Float inside the Quick range is the conversion before the rework
  now, for negative values too). floatquicklib's `fltoqu` (the
  original's, towards zero) is not touched.
- **Values.** `x.q=f/10` with `f=-144` $FFF1999A (was $FFF19999), `-1.4`
  $FFFE999A, `(-3)^3` in a Quick -27 ($FFE50000; SPPow's -27.0000057),
  `-100000` $80000000; test `expr-tsr-conv-quick`, case
  `a_float_cut_towards_zero` (the original's values: 27 for the power,
  #1189, and the wrapped $79600000 as the declared deviations).
- **The matrix.** The 80 `^` cells of `dq` and `pq` in set B (group b of
  review 1, section 5.2) have the conversion before the rework now and
  are no `?c` cells: they go back as cells of #1189
  (`compiler-expr-1189-dq-b-01`, `compiler-expr-1189-pq-b-01`, the
  original's value under `libs=cd`), 80 lines fewer in `left-out.txt`
  and `named-cells.tsv`.
- **The CD.** The 107 value tests of review 1 (106 lines, "a Float value
  converted to a Quick") compiled again with this port and its C
  libraries and run on the emulator (review 1's trees and pass files,
  `corpusrun cd` and `amiga_run`): 87 lines give the originals' values
  in every value set outside the four edge sets (before: none), 38 lines
  in all 24 sets, as review 1 inferred. The other 19 lines differ by
  other causes: a Quick quotient cut to 16.16 before the Float (C1:
  `ang1=(2*Pi)*(#sc1/#num)` of `LINE_TORUS1` to `6`, `Sin(a/180*Pi)` of
  `CHECKERSCAPE.BB2`, `CATHWHEEL.BB2`, `RCANDLE.BB2`) and the saturation
  beyond the Quick range (`ABALL2.BB2`:76, 77, `SQUIRT.BB2`:60,
  `ASin` in `CATHWHEEL.BB2`, `RCANDLE.BB2`). Per test:
  `reports/review1/data/f4-measured.tsv`. `CHECKS.BB2`:40
  (`j=j+(Joyx(1)*0.07)`, accepted on 2026-11-29 with -4588) gives the
  original's -4587 again (`expr-tsr-const-point`,
  `cd_checks_joystick_step`, its deviation removed).

## Findings of Q10, way 1 (the `^` cells back into the matrix)

The decision "2026-11-30 type-system-rework: review 1's questions"
("(1) Per Regel (Recommended)"): the model learns the conversion of the
Float power, the powers of the index sets are measured as `df` cells,
exact checks with the originals' values as declared deviations, no
tolerant checks.

- **The model.** `em_matrix.pows` holds the measured Float powers
  (`em_pows`, expect.c: per `df` cell of `^` 1.95's value, keyed by the
  operands' Float bits `em_value.sig` under the original's rules; two
  cells of the same operands with other bits, or a value that is no
  Float, are errors). `tsr_value` (model.c) takes the measured power
  where the model does not know SPPow's result and the conversion is not
  the one before the rework (`EM_F_POWCONV`, the former `?c`) or the `^`
  is an array index (`ev.index`): the C libraries with the sign of #1189
  (a whole odd power of a negative base), the CD's without; the value is
  then converted by the rework's rules. `EM_F_POWCONV` stays set, so
  `decided_model` keeps the value. The other unknown powers (`?`, `?-`)
  keep their way through the port's measured values, so no other cell
  changes.
- **The measurement.** Block `fpi` of `matrix.txt`: `df`, `^`, all
  kinds, sets I and J (162 cells), measured on 2026-11-30 with 2.10,
  1.95, the port with the CD's libraries, the port with its C libraries
  and AmiBlitz3 v3.14.0 (BASIC test model, `corpusrun case` on the sides
  port, originals and oracle). All five agree in the 90 cells without a
  whole odd power of a negative base; in the 72 others the port with
  its C libraries has the sign bit set (#1189). The `clib` column of the
  matrix is the port as measured for the matrix (before #1189's fix:
  the rows of sets A and B have the original's bits there, e.g.
  `df-pow-b-b-B` $D8000345), so the 162 new rows carry 1.95's value in
  `clib` as well; the port of today differs from it only by the sign of
  #1189, which the model applies.
- **The result of `expr-matrix-update`.** `left-out.txt`: the 238
  remaining lines "named cell: no value to compare" are gone (with the 80
  cells of the Float -> Quick commit all 318). The 108 `dl`, `pl`, `dw`,
  `pw` cells are cells of #1235 (`compiler-expr-1235-{dl,pl,dw,pw}-{a,b}-01`,
  `extension = 1235`): the port's wrapped value checked (`dl-pow-l-b-A`
  1410054144, `dw-pow-l-b-A` -18432, `dl-pow-l-b-B` 268435456), the
  original's saturated value under `compiler=orig195`, the CD libraries'
  under `libs=cd` where the sign differs ($F0000000). `named-cells.tsv`
  gives them their value instead of `?c`. The 98 index cells (`i1`, `i2`
  checked: set J 48 each, set I `cl ^ cf` each) are no named cells any
  more: the rework's value is the one before it (the runtime error at
  -27 by #1189, element or runtime error as before), so they are cells of
  their classes again (`compiler-expr-1189-{i1,i2}-j-c-01`: -1 against
  the original's 433; the baseline and agreement sources). The 32
  unchecked index cells of set J with base `b`, `cb` (index -27 with the
  C libraries) are outside the array and left out by the matrix's rule
  for unchecked cells (design decision 8 of expression-type-matrix): such
  a cell is not listed in `left-out.txt`. New: `df-i-base-01`,
  `df-j-base-01` (baseline) and `compiler-expr-1189-df-j-01` (72 cells).
  The AB3 tests of the named cells (`tests/ab3/model/exprmatrix/
  compiler-expr-1235-{dl,pl,dw,pw}-*`) gain the same cells.

## Findings of review 2's options A, C, E and F (2026-11-30)

The user's decision of 2026-11-30 (rounds/tree "review 2's options A, C,
E and F"; the analysis `reports/review2/review2-operator-speed.md`,
sections 4 and 5). One commit per option.

- **A, the constant of a comparison.** The report guessed `p5binapply`
  (ETY_COMPARE); the cause is the build's code: a comparison's right
  operand starts at type 0 (#1177), so a whole constant is a Word or Long
  that `compareop` converts up at run time (`convtype`: `ext.l` and
  `SPFlt`, or `swap`/`clr.w`), and `p5same` keeps that code because its
  value is the pass's. `cmpconst` (eval.c, called by `binopbuild`) gives
  the constant's leaf the compared type when the right operand is one
  integer constant with only minus signs after it (`bcst`, which now also
  follows the minus signs, `EXF_INTCONST` from `exprtree_left`): a Quick
  `move.l #k<<16`, a Float `move.l` of `SPFlt(k)` computed at compile
  time (`ffpcall`), the minus signs negated in the constant's own type
  (`neg.w`/`neg.l` semantics) and their code absorbed (`EXF_ABSORBED`).
  Only Quick and Float targets (a Long target from a Word is `ext.l`,
  no gain). Not covered: a constant on the left (`If 5<f`: `convtypef` of
  the left operand), a constant expression that is not one literal.
  Measured (perf, a500): `bcmp.qgtconst` (`If x>1`, a Quick) 95.1 -> 90.7
  cycles, the original's 90.7; the Float case (`If f1>5`, 777 cycles in
  the review) loses its `SPFlt` call (the original's code). Changed
  results: `prev-intended/perf-a-cmpconst.txt` (301 entries: 103 CD
  sources in each of `corpus_cd_prev` and `corpus_cd_ab3_prev`, 30
  matrix programs, 5 corpus programs, the model and AB3 tests that
  compare with a constant).
- **E, modlib's Word and Byte Mod.** `domodword` (and `domodbyte`, its
  alias) is assembler: `ext.l`, `divs.w`, `swap`, the floor fix-up by
  `eor.w d0,d1` / `bpl.s` and `eor.w d0,d1` back before the `add.w`, no
  saved d2 (GCC's `mod_w`). d0 is the C code's in every case (the
  quotient in the high word, the overflow of `-32768 MOD -1` with
  BUG(orig) #1237 unchanged: `modlib-word-min-mod` stays REPRODUCED); d1
  is free by the contract. `domodquick` keeps `mod_w`. Measured:
  `bmath.wmod` 287.1 -> 258.6 cycles (the original 248.5). Changed
  results: `prev-intended/perf-e-wordmod.txt` (137 entries: modlib.obj,
  its variants, `blitz2/acidlibs` and the executables with a Byte or Word
  `Mod`).
- **C, the minus sign of a Quick.** Changed by the user on 2026-11-30
  (after review 2's option C proposed `neg.l / bvc.s / subq.l #1`): `-q`
  at the top under a wanted Quick wraps like `0-q` (H(a)), so it is the
  original's `neg.l` and -(-32768.0) is -32768.0, not 32767.99998.
  `p5negmark` (eval.c, next to `p5satmark`) takes a minus sign of Quick
  class under ETC_SAT whose operand is a 16.16 value (`ETF_Q16`: a Quick
  variable, a 16.16 Mod) out of 48.16: the node becomes a Quick of one
  register, `p5neg` writes one `neg.l` per minus sign (none widened, no
  `negx.l`, no `p5sat`). A minus sign inside an expression, or of a
  48.16 operand, stays 48.16 (the follow-up of the `+`/`-` chains). Value
  change: `-q` for `q=-32768` under a Quick destination ($80000000, the
  original's and AmiBlitz3's value): tests `expr-tsr-whole-width`
  (`unary_minus`, its deviation of 1.95 removed) and `expr-tsr-ab3`
  (`ab3_quick48`, check renamed `unary_minus_wraps`, AmiBlitz3's
  deviation removed), docs/ab3/variant.md row `tsr_quick48`. New test
  `expr-tsr-neg-quick` (values and code: one `neg.l`, no `negx.l`, no
  `subx.l`; the original's cells agree). Cost: `q3=-q1` is the
  original's code (39 cycles in the review against the port's 103; no
  perf loop measures it). Changed results:
  `prev-intended/perf-c-neg.txt` (44 entries: 16 CD sources in each
  mode, 4 matrix programs, the AB3 and model tests).
- **F, Quick -> Float.** qutofl ($D300) normalises the magnitude itself
  (`swap`, `lsl.l #8`, then bit by bit, the exponent from $50) and rounds
  half up to 24 bits; no mathffp call. Finding: the original's way is
  *not* plain round-half-up. Its SPAdd of the whole part and the fraction
  gives the larger operand where the exponents differ by 24 or more, so
  an exact half that is the fraction alone (its top bit at the rounding
  bit, no fraction bit in the mantissa) is cut: `$01000001` is 256.0, not
  256.0000153 (found by `tests/blitz2/expr-tsr-quick-to-float` against the
  ROM's mathffp; the 2025 recorded `quicktofloat` cases of
  `systest_mathstr` hold no such input). The routine tests that case where
  it would round up (`tst.b d0`; the mantissa shifted by 8 plus the bits
  of the whole part shows a fraction bit or not; d1/d2 saved on the stack
  there). Proof of bit identity: host test `libs_qutofl` (both ways as C
  models, the original's with SPFlt, SPDiv, SPAdd as above, for all 2^32
  inputs; the model of the original against the 2025 recorded cases, 95
  of them exact halves, 45 with an even mantissa); emulator:
  `expr-tsr-quick-to-float` compares the routine with the ROM's mathffp
  on the a1200 (Kickstart 3.1) and the a500 (1.3) for edges, every
  rounding case of the bit lengths 25 to 31 and 3000 pseudo random
  values; `libs_emulator` against the recorded cases. The interface of
  2026-11-15 stays (a6 the base, a0/a1 kept, no thunk; d1 changed).
  Measured: `bmath.q2f` (`f3=q1`) 1898.1 -> 317.1 cycles (the original
  1907.5), `bmath.absq` 2010.1 -> 652.5. The 48.16 -> Float conversion
  (`p5q48tof`, part of the review's option F) is unchanged (not in the
  decision). Changed results: `prev-intended/perf-f-qutofl.txt` (275
  entries: floatquicklib.obj and its 5 variants, `blitz2/acidlibs`, the
  executables that convert a Quick to a Float).

## Findings of the division by a run-time 0 after review 1 (2026-11-30)

The user's decision of 2026-11-30 (rounds/tree "division and Mod by a
run-time 0 after review 1", replacing D1/D7 of 2026-11-28 for the types
whose originals give a value; the analysis
`reports/review1/div-trap-lines.md`: five CD demos stopped in the port's
trap on every run).

- **What goes.** The divisor test before the routines (`divtrap`:
  tst.l / bne.s / divu.w in dodivl, dodivq, domodl, domodf, mixedop),
  its exceptions (`divnz`, `p5nonzero`, operate's `divconst` of
  5af706d85) and the SPDiv call of p5fmod for a divisor 0. ldivlib's
  longdiv and quickdiv, compilerlib's lqdiv and modlib's domodlong and
  domodfloat give their values again: a Long `/` the largest number with
  the dividend's sign (#200), a Long or Float `Mod` the dividend.
- **48.16 quotients.** Every `/` of Quick class is 48.16. Its routine is
  chosen by the wanted type again (as before task 4.7, Q4): q48div (a
  Long, a Float or none; also the operands of a comparison), q48divq (a
  Quick), q48divw (a Word), q48divb (a Byte); all four cut down now (the
  pass used only q48divw and q48divb since task 4.2), and a divisor 0
  gives the wanted type's largest value with the dividend's sign
  (`exprarith_q48_div0`; + for a dividend 0). p5wholediv's call for a
  fraction or 0 takes the same routine.
- **What still traps.** A Byte or Word `/` computed as such (DIVS.W:
  under a Byte or Word destination or without one; under a Long
  destination exprtyping's `wb_type` makes it a Long `/`, as the
  original's type so far), a Float `/` (SPDiv), a Byte, Word or Quick
  `Mod` (modlib, q16mod, the inline DIVU) and the 48.16 `Mod` (q48mod:
  DIVU.W by 0, read as a Quick `Mod`; before task 4.7 it gave the
  dividend - a reading of "Word/Quick Mod keep the CPU trap", named in
  the report).
- **The sign.** The decision names "$7FFFFFFF, the Quick maximum" for a
  Long or Quick `/`; the port keeps #200's sign (ldivlib's fix of kind F)
  and the 48.16 quotients take the dividend's sign as the decision says
  for them ("+-maximum"). So `Step -1/speed.w` with `speed=0`
  (AGA_FADE.BB2:47) is -32767.99998 and `For a.q=1 To 0` runs its body
  once at a=1 (the original: no time); the demo's first call happens
  before the display is created, so nothing is seen of it. LINE_TORUS's
  `100/i` is $7FFFFFFF, T-MAPPING's lines and GORNY3DLIB's give the
  original's values (measured in `expr-tsr-div0-value`).
- **Runtime error checking.** Unchanged: ldivlib's divchk, lqdivchk and
  q48divchk report "Division by Zero" (`expr-tsr-div0-checked` passes as
  before).
- **The model and the host tests.** `exprarith_q48` gives EXA_DIV0 and
  the Long value for a divisor 0, `exprarith_q48_div0` the wanted type's;
  a Long `/` and `Mod` by 0 no longer set EXA_TRAP. The TSR model
  (`tools/lib/exprmatrix/model.c`) gives the same values (a comparison's
  operands want no type); no cell of the matrix divides by a run-time 0,
  so the matrix does not change. libtest_q48 checks the four division
  routines' values for 0.
- **Tests.** `expr-tsr-div0-trap` keeps the trapping cases (the original
  traps in each: no deviation left), the new `expr-tsr-div0-value` the
  values (with the CD's shapes), `expr-tsr-div-const-notest` counts no
  divisor test anywhere and runs `c/0`; `expr-q48-paths` gets its
  `l/qz` checks back; `ldivlib-div0` and `ldivlib-div0-check-long` their
  port cells (as before b75b29694); the AB3 test `expr-tsr-ab3-div0`
  checks values (AmiBlitz3: $7FFFFFFF for a negative dividend,
  `docs/ab3/variant.md` row `tsr_div0`).

## Findings of package P1 and H(a): + and - chains in 32 bits (2026-11-30)

The user's decisions of 2026-11-30 (rounds/tree "review 2, Quick * and
chains; H", H(a), and "the Quick packages after the situation analysis":
(i) the chain wraps whatever its terms, (a) `-q` wraps like `0-q`, P1);
the analysis `reports/review2/quick-situations.md`, sections 3.1, 3.2 and
6.

- **The rule.** The result of a `+`/`-` chain of Quick class, and of a
  minus sign of Quick class, converted to a Quick wraps modulo 2^32 in
  16.16; a product or quotient as a term is the exact 48.16 value (cut
  down) taken as its low 32 bits; a product or quotient that is itself the
  result saturates (Q12). This replaces, for these roots, the saturation
  of "Optimizations" ("16.16 with an overflow test under a Quick
  destination", P5Y_SAT) and the sentence "Reordering whole and Quick
  terms ... not under a Quick destination (saturation is not modular)":
  under a Quick the chain is modular now.
- **The code.** `p5lowmark` takes the root `+`/`-` (ETY_Q48) under
  ETC_SAT, ETC_KEEP and, for a wanted Word or Byte, ETC_FLOOR (the Quick's
  swap after it), and puts the chain on P5Y_LOW: every `+`/`-` below it
  too, a minus sign of Quick class as `neg.l` of its operand's low 32 bits
  (`P5F_LOWNEG`, `p5lownegset`; this also covers option C's `-q` at the
  top, `p5negmark` goes), a whole term as `l << 16` modulo 2^32 (Q12), a
  16.16 term as it is, any other term of Quick class (a product, a
  quotient, a shift, a Mod) computed by its 48.16 code and taken as its
  low register, a constant beyond the Quick range as its 48.16 pair
  (`p5binapply`). It runs before `p5mixfloor`, so a chain under a Word or
  Byte destination is the original's `add.l` and `swap` instead of
  mixedop's floor. `P5Y_SAT`, `p5satmark` and `p5narrowq` go.
- **Constants.** A folded constant chain under a Quick (`r.q=40000+1.5`)
  wraps too (`p5encode`), so that the constant expression gives its
  variable form's value (spec "A constant expression gives the value of its
  variable form"; the matrix cells `dq-add-cl-cf-A` and its kin).
- **The model and the matrix.** The TSR model's conversion to a Quick
  wraps the root `+`/`-` or minus sign of Quick class (`hwrap`). The matrix
  regenerated: 21 files, the `dq`/`pq` cells whose sum or difference left
  the Quick range move from the `compiler-expr-1235-*` tests to the base
  tests (they agree with the original now). The host tests compare the
  wrapped value for a root `+`/`-` (test_exprarith) and encode a folded
  value beyond 32 bits as a sum only for a chain root (test_exprtyping).
- **Tests.** New `expr-tsr-chain-wrap` (values, the code of `q3=q1+q2`:
  one `add.l`, no `addx.l`, no `bvc.s`; the original's wrapped
  intermediate and product declared); `expr-tsr-neg-quick` unchanged.

## Findings of package P4: powers of two by shifts (2026-11-30)

The user's decision of 2026-11-30 ("the Quick packages after the
situation analysis", P4; `reports/review2/quick-situations.md`, A11 to
A13, B3). A code choice of "Optimizations that keep the value": no rule
and no spec requirement changes.

- **The code.** `p5fastmark` recognises a 16.16 operand (a Quick, not a
  constant) divided by a whole constant 2^k (k 1..15) or multiplied by the
  constant 2^-k read exactly as a Quick (k 1..16): `P5F_SHR`, `asr.l #k`
  (by 8 and the rest), whose floor is the quotient or product cut down
  (Q1). Multiplied by a whole constant 2^k (k 1..15): `P5F_SHL`, `lsl.l
  #k`, where only the low 32 bits are taken (a term of a P5Y_LOW chain,
  `P5F_LOWTERM` from `p5lowset`; the root under a wanted Word or Byte,
  where `p5pow2mul` keeps `p5mixfloor`'s mixmult away);
  `P5F_SHLSAT` at the top under a wanted Quick (`P5F_SATTOP`, k up to 8):
  `asl.l #k` and on V the saturation of a product (Q12) from the factor's
  sign kept in the constant's register (`add.l Dn,Dn` for k 1). Elsewhere
  (a Long destination, a comparison, a larger power) the product keeps
  P5F_WMUL's code. `p5node.flags` is a UWORD now (the flags beyond 128).
- **Not done.** A negative power of two (`q/-2`: the negation of
  -32768.0 needs 33 bits) keeps NDIV/NMULF; the whole dividend of the
  whole-division exception (`q.q=w/2`, A14), `l=q*2^k` (L4) and the
  comparisons (C6) keep their code.
- **The host test.** test_exprarith.cpp "the power-of-two shifts of p5fast
  equal q48div and q48mul (P4)": the 68000's asr/lsl/asl-with-V steps
  against exprarith_q48_down for 20,008 values and every k.
- **Tests.** New `expr-tsr-pow2` (values; the code of `q3=q1/2`: one
  `asr.l #1`, no DIVU, and of `q3=q1*2`: no MULU; the original's quotient
  towards zero, wrapped products and its quickdiv declared).
- **Measured** (the perf harness, a500, cycles per statement, before ->
  after): `q3=q1/2` 376 -> 44.5, `q3=q1/4` 378.5 -> 44.5, `q3=q1*0.5`
  212.5 -> 42.5, `q3=q1*0.25` 212.5 -> 46.5, `q3=q1*2` 268.5 -> 50.5,
  `q3=q1*4` 270.5 -> 60.5, `w3=q1/2` 380 -> 46.5, `w3=q1*2` 268.5 -> 48,
  `l3=q1/2` 390 -> 56.5, `q3=q1/2+q2` 400 -> 68.5, `q3=q1*2+q2` 261 ->
  67 (the report's estimates: 43, 45, 51, 60, 50, 68, 68).

## Findings of packages P3 and P2: the product of two Quicks (2026-11-30)

The user's decision of 2026-11-30 ("the Quick packages after the
situation analysis", P3+P2; `reports/review2/quick-situations.md`,
section 4, A6, A7, A17, B2). A code choice of "Optimizations that keep the
value": no rule changes.

- **The routines.** compilerlib `qmx` ($D615) and `qmw` ($D616), one
  assembler block: the four unsigned half products at their places, a
  negative factor corrected by subtracting the other factor from bits
  32..63, so nothing is negated and the cut down is free. qmx keeps bits
  48..63 in d4 and saturates when bits 47..63 differ (q48sat's values);
  qmw gives bits 16..47. The report's candidates kept d2/d3 in a0/a1; the
  routines save them on the stack instead (`movem.l`), so that the
  operator contract of mixmult holds (d0, d1 changed, every other register
  kept): about +36 cycles against the report's measured sequences.
- **Library file and tables.** compilerlib is a library file of the build
  (`libs/compilerlib/compilerlib.obj`, compared by `prev_results`) and is
  embedded in blitz2; its header's range grows to $D617. No resident and
  no token table names its routines (the compiler takes them by number,
  eval.c's `#define`s), so nothing else changes.
- **The code.** `p5fastmark` marks a 48.16 `*` of two 16.16 values (two
  Quicks, or a Quick and a constant with a fraction of 1 or more read as a
  Quick) `P5F_QMUL` where its result is taken as a Quick at the top
  (`P5F_SATTOP`: qmx) or as its low 32 bits (`P5F_LOWTERM`: a term of a
  P5Y_LOW chain, the root under a wanted Word or Byte: qmw); `p5bin` loads
  the two operands as Quicks and calls the routine like an operator's
  library routine; a root product of two 16.16 values under a wanted Word
  or Byte takes qmw instead of `p5mixfloor`'s qqmult. A product under a
  Long, in a comparison or below another `*`, `/` keeps its code.
- **Tests.** Host test test_exprarith.cpp "qmx and qmw equal the 48.16
  product (P3, P2)": the routines' steps (16-bit halves with the X flag)
  against exprarith_q48_down, 676 edge pairs and 600,000 pseudo random
  ones; libtest_q48 runs both routines against exprarith on the emulator
  (every pair of its edge list and its random rounds; the host test: 86,937 of the pairs saturate). New
  `expr-tsr-qmul` (values; the call instead of q48mulf).
- **Measured** (the perf harness, a500, cycles per statement, before ->
  after): `q3=q1*q2` 652 -> 464.5 (the report: about 437 with a0/a1 as
  scratch; the stack save costs the rest), `q3=q1*q2+q4` 646 -> 429.6
  (about 391), `q3=q1*1.5` 646.5 -> 458.6 (about 432), `w3=q1*q2` 498 ->
  406 (about 375); the perf loop `bmath.qmul` 650 -> 466.6 (budget 394,
  the original's 434.6: task 5.1).

## Findings of packages P5a and P5b: a two-term sum before a comparison or a power of two (2026-11-30)

The user's decision of 2026-11-30 ("the Quick packages after the
situation analysis", P5a+P5b; `reports/review2/quick-situations.md`, C2,
C3, A20, F9). Code choices of "Optimizations that keep the value": no
rule changes.

- **Before the operands are applied** (`p5sumpremark`, called by
  `p5binapply`): the left operand a `+`/`-` of two 16.16 values (two
  Quicks or a Quick and a Quick constant with a fraction, `p5sum2`).
- **P5a, a comparison** of such a sum (48.16, ETY_EXACT) with a value of
  the Quick range (a Quick, a Byte or Word, a constant of the range): the
  sum on the path `P5Y_SUMV`, `add.l`/`sub.l` and `svs` of the overflow
  into the next register; the comparison `P5Y_CMPV`: without an overflow
  the `cmp.l` of the two and the signed `scc`, with one the sign of the
  wrapped sum decides (the true sum, beyond the Quick range, has the other
  sign: `smi` for `>`/`>=`, `spl` for `<`/`<=`, false for `=`, true for
  `<>`). A difference compared with the constant 0: the `cmp.l` of the two
  values (`P5Y_CMPSUB`; the 0 is not loaded, `P5Y_CMP0` writes the `scc`):
  the signed condition of `cmp.l` is the exact comparison of the two
  values (F9). A sum on the right of the comparison keeps the pair code.
- **P5b, a power of two**: such a sum divided by a literal 2^k or
  multiplied by a literal 2^-k: the sum on P5Y_LOW, then (no code between:
  the literal's load is dropped) `P5F_SHR33`: `bvs.s` to `roxr.l #1`, X
  the carry of `add.l` (for `sub.l` the borrow, its bit the other one:
  `bchg #31`), the 33-bit sum halved exactly, then `asr.l` by the rest; no
  overflow: `asr.l #k`. The value is the 48.16 quotient cut down.
- **Tests.** New `expr-tsr-sum-compare` (the comparisons with and without
  an overflow, the difference with 0, the halved sums with an overflow and
  the cut down; no `addx.l`/`subx.l` of a pair in the code).
- **Measured** (the perf harness, a500, cycles per statement, before ->
  after): `If q1+q2>q4 Then c=1` 219 -> 147 (the report: about 131; the
  `svs`/`tst.b` of the overflow instead of a branch over a stub), `If
  q1-q2<0 Then c=1` 170.5 -> 61 (about 61), `q3=(q1+q2)/2` 1226.5 -> 86.7
  (about 80), `q3=(q1-q2)*0.5` 697 -> 86.7, `q3=(q1+q2)/4` 1227 -> 88.7.
- **The host test.** test_exprarith.cpp "the two-term sums of P5a and P5b
  equal the 48.16 values": the add.l/sub.l with V and C, the comparison by
  the sign, the cmp.l with 0 and the roxr.l/bchg/asr.l halving against the
  exact value and exprarith_q48_down (2,197 edge triples, 100,000 random).
