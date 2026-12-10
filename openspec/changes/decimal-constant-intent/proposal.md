# Proposal

## Why

Two issues about what a decimal number written in a source means when the
compiler computes with it:

- **#1321 (an original bug).** A constant calculation of whole numbers is
  folded as a Long and wraps modulo 2^32, in the port and in blitz2 1.95
  and 2.10 alike (`reports/measurement.md`, part A):

  ```
  q.q=1
  If q<2147483648+0 Then ...   ; false: 2147483648+0 is the Long -2147483648
  f.f=2147483647+1             ; -2147483648 (1.95/2.10: 2147483648)
  #c=2147483647+1              ; -2147483648, silently
  l.l=65536*65536              ; 0, silently
  ```

  After #1318 a lone literal beside a Quick keeps its written value
  (`If q<2147483648` is true for `q.q=1`), a calculation does not.

- **#1325 (a port bug).** A whole number written with a point that the
  24-bit Float cannot hold takes the Float's value where it is taken as a
  whole number: `#c=16777217.0` is 16777218, `l.l=16777217.0` is 16777218,
  `Case 16777217.0` of a Long `Select` matches 16777218,
  `l.l=2147483647.0` is -2147483648 without overflow checking (measurement,
  part B, paths 1 to 9). The originals refuse every such literal ("Numeric
  Over Flow"), so the behaviour exists only in the port.

The user's decisions (round `first-release`, decisions file of the round,
all 2026-12-09):

- Entry "q<2147483648+0: no silent wrap": "Nein, 2147483648+0 sollte nicht
  still umgebrochen werden. Entweder muss der Compiler ein \"Numeric Over
  Flow\" ausgeben oder ein Upcast nach 48.16 oder (wenn es nicht anders
  geht) Float machen." Follow-up: "Wichtig hierbei ist: Die Dezimalzahl
  drückt eine Intention aus ud 2147483648 ist eben **nicht** -2147483648.
  Mit anderen Worten: Ich tendiere zu Option 2 für Dezimalzahlen. Bei
  Hex-Zahlen dagegen ist ein Wrap akzeptabel. Der Einfachheit halber wäre
  ich aber auch mit Option 1 zufrieden." and, for the result, "48.16 upcast
  (Recommended)" (recorded rule: "Numeric Over Flow" only beyond 2^47).
  Second follow-up, on the texts that say `q<2147483648+0` stays the Long
  sum: "Nein, das wird eh geändert werden, sobald #132 behoben ist." (read
  as #1321: the texts change with this fix).
- Entry "#1321/#1325 after the measurement": scope of #1321 "Option 2,
  decimal everywhere (Recommended)"; where a whole value is needed "Low 32
  bits + warning (Recommended)"; a mixed calculation "Pattern only if all
  $/% (Recommended)"; #1325 "Ok, dann Option 1" (after the question "Ich
  tendiere eigentlich eher zu Option 2. Was sind denn die Vor- und
  Nachteile beider Optionen? Ich befürchte nämlich, dass Option 1 zu weit
  greift."); the form "One OpenSpec change (Recommended)", reviewed by the
  user before the fixes.
- Entry "decimal-constant-intent: open questions, first part" (the answers
  to design.md's open questions, with its follow-ups): Q1 "Low 32 bits +
  warning (Recommended)"; Q4 "/ Mod exact, shift/bit wrap+warn
  (Recommended)"; Q5 "Numeric Over Flow everywhere (Recommended)"; Q2,
  after today's values were shown, "Option 1, Wrap mit quickwrap"; Q7
  "Narrow the old rule (Recommended)"; Q9 "By the value's use
  (Recommended)"; Q10 "decwrap (Recommended)"; Q8, after an explanation:
  "Ich bin für Option 1, aber `If l<2147483648` sollte exakt geprüft werden
  - mit Warnung, dass der Ausdruck immer `False` ist." and, on the split
  proposed by the coordinator (the exact comparison of a lone decimal
  literal in this change, the always-true/false warning and fold as #1309
  right after it), "Ja, mach das".
- Entry "#1321/#1325 after the measurement", follow-ups of 2026-12-10
  (after the count `tasks/1321-hex-compare-count.md`): on the notation,
  "Die Hex-Repräsentation sollte also schon anders behandelt werden als
  die dezimale Darstellung, aber nur Einfluss haben auf den Typen." and,
  on the coordinator's restatement, "Ja, genau so meine ich das"; asked
  whether it becomes general: "In decision-candidates.md (und auch für
  diese Runde)" — a candidate of `decision-candidates.md` ("2026-12-10 The
  notation of a whole constant decides only its type") that holds as a
  rule of the round `first-release`, not a general rule. Its wording, shown
  to the user: "The notation of a whole constant decides only its type. A
  decimal constant takes the type of its value (Byte, Word, Long; beyond
  the Long range a 48.16 constant with its exact value). A `$`/`%`
  constant up to $7FFFFFFF is its positive value; from $80000000 to
  $FFFFFFFF it is the Long of its bit pattern (`$FFFFFFFF` is -1). A
  calculation with at least one `$`/`%` number is a Long and wraps; a
  decimal calculation beyond the Long range is 48.16." With it Q17 is
  rule A (comparisons by D-057, the ordering comparisons by the constant's
  typed value; `b>$90` always false) and Q18 the warning `decpattern`
  ("decpattern (Recommended)"); Q19 "Exact (Recommended)" (2026-12-09).
  The round rule REPLACES the earlier answer "Pattern only if all $/%
  (Recommended)" for a mixed calculation (design, "Changed earlier
  answers").
- Entry "#1321/#1325 after the measurement", follow-ups of 2026-12-10 on
  design Q20 and Q21: Q21 (a lone decimal literal beyond the Long range
  outside a comparison) "Own change after this (Recommended)": #1328, a
  change of its own right after this one; Q20 (a `#` constant from a mixed
  definition, and `quickwrap`), after the coordinator's explanation that a
  `#` constant holds a whole Long and keeps a pattern flag
  (`setconstpattern`/`constpattern`): "Hmmm, also ich tendiere zu Option
  1." — the user's leaning, recorded as the answer: such a `#` constant
  counts as a pattern, and this one classification also governs
  `quickwrap`. It replaces the round `tree`'s Q14 rule ("only from `$`/`%`")
  for mixed definitions (design, "Changed earlier answers").
- Entry "#1325: a number with \".0\" is a whole number": "Zu #1325: Ich
  habe aber auch gesagt, dass eine Zahl mit \".0\" auch als Ganzzahl
  betrachtet werden kann." It refers to the entry "word-const-compare: a
  whole value with a point is a whole value": "Es wird als Bruch mit
  Nenner 1 gespeichert. Dies ist effektiv eine Ganzzahl."

The recorded rules of the coordinator for those answers (not the user's
words): every decimal constant calculation beyond the Long range keeps its
exact value (48.16), hex and binary keep the wrap, and the requirement "A
constant expression is computed like its variable form" gets this
exception; `l.l=`, `w.w=`, `b.b=`, `#c=`, `CNIF`, `Dcb`, `MOVE.l #`, the
array index keep the low 32 bits with a compile warning (as `quickwrap`);
a calculation is a bit pattern only when every number in it is `$` or `%`
(replaced 2026-12-10 by the round rule on the notation: a calculation with
at least one `$`/`%` number is a Long and wraps);
for #1325 a whole number written with a point is the written whole value
everywhere it is taken as whole (constant evaluation, `Case`,
`l.l=`/`w.w=`/`b.b=`, the range check), Float destinations stay Float.

## What Changes

- **#1325 first (task group 2).** A constant with a point whose written
  value is whole is that whole value wherever a whole value is taken from
  it: a constant evaluation (`#c=`, `CNIF`, `Dcb`, `MOVE.l #`, `~E~`), the
  `Case` of a Byte, Word or Long `Select`, a Long, Word or Byte destination
  or parameter, and the Long range check of a constant evaluation
  (`#c=2147483646.0` and `#c=2147483647.0` are accepted, 2147483646 and
  2147483647; `#c=2147483648.0` stays "Numeric Over Flow"). A Float
  destination, `NPrint` and every Float operation keep the Float of the
  literal. `l.l=2147483647.0` is 2147483647 (today -2147483648 without
  overflow checking). A fix of a port bug: test key `fixed = 1325`, the
  kind-B row of the constant evaluation in `docs/blitz2/deviations.md`
  amended, no website row (the user's rule for port bugs: "Port bugs on
  the website: only the deviations a user meets").
- **#1321 (task group 3).** A calculation of whole decimal constants
  (`+`, `-`, `*`, `/`, `Mod` and the minus sign; every number written in
  decimal or a decimal `#` constant, none written with `$` or `%`; the
  round rule on the notation) whose value
  or a part of it is beyond the Long range is computed exactly (`/` and
  `Mod` folded in 64 bits: `(2147483647+1)/2` is 1073741824); a result
  beyond the Long range is a 48.16 constant of its exact value where no
  whole value is needed: beside a Quick or a Float, in an ordering
  comparison (`<`, `>`, `<=`, `=<`, `>=`, `=>`) also beside a Byte, Word or
  Long (`l<2147483647+1` true), under a Float destination, where no
  type is wanted (`NPrint`, `Str$`, untyped parameters:
  `NPrint 196608*30000` 5.89824E+9), as an `If`/`While` condition
  (`If 65536*65536` true), in a comparison of a constant evaluation
  (`CNIF 2147483647+1>0` true). Under a Quick destination it wraps modulo
  65536 with `quickwrap`, as today (`q.q=2147483647+1` 0,
  `q.q=100000*100000` -7168). In `=`, `<>` and `Case` beside a Byte, Word
  or Long D-057 holds: beside a Long a value from 2147483648 to 4294967295
  is the Long of its bit pattern (`l=2147483647+1` true for
  `l.l=-2147483648`, `Case 2147483647+1` taken, as today and in the
  originals; such a reading as a bit pattern gives the new warning
  `decpattern`, Q18, below, not `decwrap`); a value outside the unsigned range of the width is compared
  exactly (`l=65536*65536` false for every Long, `Case 65536*65536` never
  taken, `<>` always true; design Q16). Where a whole value is needed (a Long, Word
  or Byte destination or typed parameter, `#c=` at its definition,
  `CNIF E`, `Dc`, the `Dcb` count, an inline-assembler operand, `~E~`, an
  array index, a `Dim` size, an operand of a shift or bit operator, an
  operand beside a whole variable under a whole destination) it keeps its
  low 32 bits, as today and in the originals, and the compiler gives the
  new type warning `decwrap`, "Decimal constant beyond the Long range
  wraps". A calculation with at least one `$` or `%` number (or a `#`
  constant whose definition has one, also a mixed definition such as
  `#x=$8000+12`, design Q20), also a mixed one
  (`$7FFFFFFF+1`, `#tag+11` with `#tag=$80080000`), is a Long and wraps
  as now, without a warning (the round rule on the notation; it replaces
  the earlier "Pattern only if all $/% (Recommended)", by which a mixed
  calculation was decimal).
  "Numeric Over Flow" when the value or any part of it is beyond
  ±(2^47-1), in every consumer. A fixed original bug: kind F,
  `fixed-orig = 1321`.
- **One classification of a pattern for every warning (design Q20, with
  #1321's fix).** A constant with at least one `$` or `%` number or
  pattern `#` constant in it is a pattern, and a `#` constant whose
  definition has one (also a mixed definition) is a pattern `#` constant;
  the pattern flag of a `#` constant (`setconstpattern`, `compile.c:1428`;
  `evalconstpat`) is set by "at least one", no longer by "all". This one
  classification governs #1321, `decwrap`, `decpattern` and `quickwrap`:
  `fl.q=#M` with `#M=$7FFF+1` and `fl.q=$7FFF+1` no longer give
  `quickwrap` (32768 is a 16-bit pattern), `fl.q=$FFFF+1` still does; the
  values do not change (requirement "A whole constant that wraps in a
  Quick warns" of `compiler/warnings`, MODIFIED). The user: "Hmmm, also
  ich tendiere zu Option 1."
- **A lone decimal literal beyond the Long range compared with a Byte, Word
  or Long (task group 3, an issue of its own, `#1327`, opened by the
  coordinator).** In an ordering comparison it is compared with its
  written value: `If l<2147483648` is true for every Long,
  `If w<2147483648` for every Word, `If l<4294967296` compiles (today
  "Numeric Over Flow") and is true. In `=`, `<>` and `Case` D-057 holds:
  beside a Long a literal from 2147483648 to 4294967295 stays the Long of
  its bit pattern (`l=4294967295` true for `l.l=-1`, as today); a literal
  outside the unsigned range of the width is compared exactly
  (`l=4294967296` compiles and is false, `w=4294967295` false for
  `w.w=-1`; design Q16). A `$`/`%` literal (`l<$80000000`) and a `#` constant stay the Long of their
  bit pattern. This changes #1318's rule that only a literal beside a Quick
  keeps its value. A fixed original bug: kind F, `fixed-orig` of the new
  issue (design D9).
- **The notation decides only the type; the ordering comparisons by the
  typed value (Q17, rule A; the round rule on the notation).** A `$`/`%`
  constant up to $7FFFFFFF is its positive value, from $80000000 to
  $FFFFFFFF the negative Long of its bit pattern (`NPrint $FFFFFFFF` -1);
  a calculation with a `$`/`%` number is a Long and wraps; an ordering
  comparison compares the constant's typed value, signed: `b>$90` is
  always false for a Byte, `w<$9000` always true for a Word,
  `w<($9000+12)` (36876) always true, `w<($9000-$10000)` is `w<-28672`,
  `l<$80000000` (`l<-2147483648`) always false, while `l<2147483648`
  (decimal) is always true (#1327). No unsigned comparison is added. For
  `$`/`%` constants this is the behaviour of today and of the originals:
  no result changes (the count `tasks/1321-hex-compare-count.md` of the
  decisions repository: 3 ordering comparisons with a `$`/`%` constant in
  1 of 724 CD sources and 8 in 2 of the 74 corpus tests, all with the
  constant inside the operand's signed range). The spec delta states it as
  an ADDED requirement with scenarios, so the tests pin it (tasks 3.1,
  3.3).
- **The warning `decpattern` (Q18, task 3.5).** A decimal constant (a
  literal, a calculation, a whole value with a point, a decimal `#`
  constant) that `=`, `<>` or a `Case` reads as the bit pattern of the
  other operand's width by D-057 (the unsigned range of the width: 128 to
  255 beside a Byte, 32768 to 65535 beside a Word, 2147483648 to
  4294967295 beside a Long) gives the new type warning `decpattern`,
  "Decimal constant compared as a bit pattern": `w=36864`,
  `l=4294967295`, `l=2147483647+1`, `Case 200` of a Byte `Select`; not
  `w=$9000`, not `#tag+11`, not an ordering comparison, not a constant
  outside the unsigned range (compared exactly; #1309's warning). It
  newly warns on existing code (the Byte and Word cases of #978, #1298 and
  #1302 among them); task 3.5 counts the CD lines it hits before it is
  implemented. The executables do not change.
- **Task 3.6: a decimal calculation with a point whose exact value is
  whole** (design D12; the user, 2026-12-10, round `first-release`: "Ja,
  als Aufgabe 3.6 planen lassen. Wie würdest du denn die falschen Werte
  beheben? Mit der Verwendung von Quick 48.16 statt Float? Die kleineren
  Lücken kannst du gleich mit erledigen lassen."). Beside a Byte, Word or
  Long in a comparison and as a `Case`, such a calculation is the whole
  constant of its value, as the lone literal `36864.0` is (D-057, with
  `decpattern`). With `w.w=-28672`, `w=36864.0+0`, `w=73728.0/2` and
  `w=36864.0*1` are true (today false: compared as Floats). A whole value
  with a point from 2147483648 to 4294967295 beside a Long is the Long of
  its bit pattern: with `l.l=-2`, `l=4294967294.0` and
  `l=4294967293.5+0.5` are true (today false). Under a Byte, Word or Long
  destination or as a shift or bit operand, such a calculation beyond the
  Long range keeps the low 32 bits of its exact value, with `decwrap`
  (`s.l=4294967297.0*1` 1, `r.l=1e5*1e5` 1410065408; today the Float's
  conversion with `longwrap`). A Quick-class calculation beyond the Long
  range that is not whole (`s.l=4294967295.5+0.25`) gives `decwrap` under
  such a destination. An original bug (the issue `#1334`, task 1.8). Open
  for the user: how far the whole reading reaches beyond comparisons and
  whole consumers (design Q22), and `longwrap` or `decwrap` for a lone
  literal with a point (`r.l=1e10`; design Q23). The plan follows the
  recommended option (a) of both until they are answered.
- **Texts that change with the fixes** (the user's follow-up above, and
  the answer to Q8): the scenario "A lone Quick compared with a whole
  constant beyond the Long range" (`q<2147483648+0` and `l<2147483648`
  stay false), the #1318 row of `docs/blitz2/deviations.md`, the #1318
  entry of the website (`expressions/index.md`, anchor
  `quick-compare-beyond-long`: "a calculation of whole numbers such as
  `2147483648+0` are Longs" and "A whole number compared with a Long or
  Word variable stays that Long too"), the case `long_bit_pattern` of
  `tests/bug-orig/compiler/compiler-quick-cmp-whole-const.test.bas`
  (`sum_right`, `sum_right_greater` with #1321; `long_less`, `word_less`
  with `#1327`).
- **The open questions are answered** (design.md, "Open Questions", each
  with its quote), Q14 and Q16 by the general rule D-057 ("Comparisons of
  a whole value (Byte, Word, Long) with a constant: `=`, `<>` and `Case`
  compare the bit pattern of the value's width (a constant from the
  unsigned range of that width is the value it stands for: `w=36864` is
  `w=$9000`, `l=4294967295` is `l=-1`); `<`, `>`, `<=`, `=<`, `>=`, `=>`
  compare the exact written value.") and its follow-up ("Bei \"einem Wert
  außerhalb des vorzeichenlosen Bereichs der Breite\": Warnung, ist immer
  false"); D-057 changes the earlier answers Q8 and Q9 for `=`, `<>` and
  `Case` (design Q9, Q14). Q17 to Q19, from folding in D-057, are
  answered (2026-12-09 and 2026-12-10, above): Q17 rule A, Q18
  `decpattern`, Q19 exact. Q20 and Q21, from folding in the round rule,
  are answered (2026-12-10, above): Q20 option 1 (a `#` constant from a
  mixed definition is a pattern, one classification also for
  `quickwrap`), Q21 a change of its own (#1328). The side finding of #1325
  (`w.w=16777217.0+0`) is an issue of its own (`#1326`, task 2.3).

### Not in scope

- A lone whole literal from 2147483648 to 4294967295 outside a comparison
  (`r.l=2147483648`, `NPrint l+2147483648`): it stays the Long of its bit
  pattern (requirement "A whole literal that does not fit a Long is
  refused", #1248), while `NPrint l+(2147483647+1)` takes the exact value
  (design Q8). The round rule on the notation makes every decimal constant
  beyond the Long range a 48.16 constant; the lone literal outside a
  comparison is brought to it by #1328, a change of its own right after
  this one (design Q21, the user: "Own change after this (Recommended)").
  Until then this change leaves the lone literal at its bit pattern.
- A whole value with a point in every operation (`l+16777217.0`,
  `CNIF 16777217.0=16777217`): the general case left out by
  word-const-compare; a Float operation in a constant evaluation is #1286.
  For a calculation with a point whose exact value is whole (task 3.6)
  the same holds by design Q22 (a), open for the user: arithmetic beside
  a variable (`NPrint l/(2.0*1)`), a Quick or Float destination, no wanted
  type, the constant evaluation and a value beyond ±(2^47-1) keep the
  reading of the lone literal of that value.
- A lone literal with a point or an exponent beyond the Long range outside
  a comparison (`r.l=1e10`, `longwrap`): #1328's case (design Q23 (a),
  open for the user).
- The warning and the fold of a comparison whose result follows from the
  value range (#1309), also for `If l<2147483648` and
  `If l<2147483647+1`, which this change makes always true, and for `=`,
  `<>` and `Case` with a value outside the unsigned range of the width
  (`l=4294967296`, always false; the user: "Warnung, ist immer false"): the user's
  "mit Warnung, dass der Ausdruck immer `False` ist" is that issue's, a
  change of its own right after this one ("Ja, mach das"). Until then such
  a comparison is computed at run time.
- A Quick-class fold beyond 2^47/d (#1324), a Float-class `Case` beyond
  2^31 (#1323).
- AB3 mode (suspended: "AB3 out of build and tests until it is taken up
  again"); the code is shared, so blitz2-ab3 follows when it is built.
- The website files themselves: the coordinator's (the change drafts the
  #1321 entry and the changed #1318 text in `reports/site-draft.md`).

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: ADDED "A decimal constant calculation beyond
  the Long range keeps its exact value" (#1321), "The notation of a whole
  constant decides only its type" (the round rule, Q17), "A lone decimal whole
  constant beyond the Long range compared with a Byte, Word or Long is
  compared with its written value" (`#1327`), "A whole number written
  with a point is its whole value where a whole value is taken" (#1325)
  and "A decimal calculation with a point whose exact value is whole keeps
  its low 32 bits where a whole value is needed" (task 3.6);
  MODIFIED "A constant with a point is read by its operands" (task 3.6:
  a whole-valued calculation with a point and a value up to ±(2^47-1) in a
  comparison), "A constant expression is computed like its variable form" (the
  exception), "A whole constant beyond the Long range beside a Quick is a
  48.16 constant" (the scenario `q<2147483648+0`, `l<2147483648`), "A whole
  literal that does not fit a Long is refused" (the exception of the
  comparison), "A constant is converted
  to its consumer when the program is compiled" (a whole number with a
  point by its written value), "A constant evaluation keeps its values and
  errors" (the scenarios of #1300, #1319 and "Whole arithmetic beyond the
  Long range"), "A library-dependent constant takes the port's rule"
  (only where a whole value is needed, Q7).
- `compiler/warnings`: ADDED the warning of a decimal constant that wraps to
  32 bits (`decwrap`; with task 3.6 also for a calculation with a point
  whose exact value is whole, and a Quick-class one that is not whole) and the warning of a decimal constant compared as a
  bit pattern (`decpattern`); MODIFIED "Where the type warnings are shown"
  (their names in the list) and "A whole constant that wraps in a Quick
  warns" (`quickwrap`: a mixed constant and a `#` constant from a mixed
  definition count as a pattern, design Q20).

## Impact

- Code: `programs/blitz2/src/exprtyping.c` (`cv_node`, `cls_node`,
  `cls_big`, the latter also for the lone literal beside a Byte, Word or
  Long; a walk over a whole constant calculation, without recursion
  on the left operands), `exprtyping.h`, `programs/blitz2/src/eval.c`
  (`p5elemdone`, `p5encode`, `p5litconv`, `p5constconv`, `p5constresult`,
  `p5constwhole`, `p5end`, `p5exactconst`, `p5typewarn`, `fetchconst`,
  `p5pattern`),
  `exprarith.c` (`exprarith_lit_conv`), `libcall.c` (`evalconstpat`),
  `compile.c` (the `#` constant's definition and its pattern flag,
  Q20), `parse.c`/`parse.h` (also the comment of `constpattern`) and
  `shared/ab3job/warnlist.h` (the new warnings `decwrap` and
  `decpattern`); for `decpattern` the places where an equality or a `Case`
  takes a constant as the bit pattern of the width (`eval.c`:
  `P5F_SIGNEXT`/`P5F_SIGNEXTW` in `p5encode`, `selcasefits`/`p5casebits`
  of #1302, the Long equality; `libcall.c`: `ELF_SIGNEXT`);
  `shared/ab3job/ab3args.c`
  and its host test if the names are listed there; the expression-matrix
  model `tools/lib/exprmatrix/model.c` and the generated matrix tests; the
  expression-type tables tool if it models the rule.
- Tests: a new test of #1325 (`fixed = 1325`); a test of `#1326`
  (`fixed = 1326`); a new bug-orig test of #1321 (REPRODUCED, then
  `fixed-orig = 1321`) and one of `#1327` (likewise); a warning test in
  `tests/blitz2/compiler-cli` as `warn_constfrac`; changed:
  the warning tests of `decpattern` in `tests/blitz2/compiler-cli`
  (task 3.5); task 3.6: a new bug-orig test (REPRODUCED, then
  `fixed-orig` of `#1334`), changed `warn_decpattern`, `warn_decwrap` and
  `warn_longwrap` (`r=1e5*1e5` gives `decwrap`); changed:
  `compiler-quick-cmp-whole-const` (`long_bit_pattern`: `sum_right`,
  `sum_right_greater`, `long_less`, `word_less`, with the originals' values
  as declared deviations of their cells),
  `compiler-expr-1235-df-*`/`-pf-*` (`100000 * 100000` under a Float: the
  originals' 1E10, the declared deviation goes), the matrix sources
  `print-a/b`, `if-a/b` and `dw`/`db`/`pw`/`dl`/`pl` (warnings, code; `dq`
  and `pq` keep their values, Q2), `const-eval`, `const-eval-overflow`
  (`hash-round.bas`: `#c=2147483646.0` compiles), `lmullib-cross-swap`
  (a warning); `tests/blitz2/compiler-cli` `warn_quickwrap` (`fl=$7FFF+1`
  and `fl=#wqw_m` with `#wqw_m=$7FFF+1` lose `quickwrap`, design Q20;
  the AB3 copy `tests/ab3/model/warn-quickwrap` follows when AB3 is built
  again).
- Results that change (rule 3): no source of the CD for #1321 (measured: 0
  of 724 under every option); the lone literal beside a Byte, Word or Long
  (`#1327`) was not measured: its bug-orig task counts the CD and test
  sources it changes before the fix (design D9); an equality or `Case`
  beside a Long with a value from 2147483648 to 4294967295 keeps its
  result and code (D-057); a calculation with a `$`/`%` number keeps its
  value and code (the round rule on the notation; under the replaced
  answer "Pattern only if all $/%" the mixed calculations would have been
  decimal: by the count `tasks/1321-hex-compare-count.md` 17 literal-mix
  calculations in 6 CD sources and 313 to 566 calculations mixed through
  `#` constants in 22 to 45 CD sources, 101 of them with a known value of
  $80000000 or more, mostly tags such as `#tag+11` and `$80080000+40`;
  under the round rule none of them changes or warns); the ordering
  comparisons with a `$`/`%` constant keep their results (Q17, rule A; the
  same count: none changes); the one classification of a pattern (Q20)
  changes only which warnings are given, no executable; `decpattern` changes no executable, it newly
  warns (task 3.5 counts the CD lines); the executables of the project's tests listed above
  and of any source with such a calculation outside a whole consumer;
  listed per fix task in `prev-intended/` and named in the commit message.
  No library file, `acidlibs`, `deflibs` or TED file changes.
- Runtime cost (D-056): none for whole consumers (the same code); a
  calculation that becomes a 48.16 constant beside a Quick, Float, Byte,
  Word or Long costs what the 48.16 or Float form of the operation costs,
  only in sources that wrapped before; a comparison of a Byte, Word or Long
  with a decimal constant beyond the Long range is a 48.16 comparison until
  #1309 folds it.
- Docs: `docs/blitz2/expression-types.md` (the rules, the warning table),
  `docs/blitz2/expression-tree.md`, `docs/blitz2/deviations.md` (kind-F
  rows #1321 and `#1327`, the #1318 row, the kind-B row of the constant
  evaluation),
  the site pages that list the warnings (coordinator).
- Overlaps: `eval.c` with `compiler-function-optimizer` (`afunction`, other
  functions); `shared/ab3job/warnlist.h`, `parse.h`, `shared/ab3job/ab3args.c`
  and the `compiler/warnings` spec with the paused `ab3-mode-g5` (the
  warning `procend`, numbered after `decwrap` and `decpattern`);
  `docs/blitz2/deviations.md` with `ab3-mode-g5` (the #940 row). Design D7.
