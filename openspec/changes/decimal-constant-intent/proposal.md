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
a calculation is a bit pattern only when every number in it is `$` or `%`;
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
  (`+`, `-`, `*` and the minus sign; at least one number written in decimal
  or a `#` constant that is not a pattern) whose value or a part of it is
  beyond the Long range is a 48.16 constant of its exact value, in every
  consumer: beside a Quick, beside a Float, under a Quick or Float
  destination, where no type is wanted (`NPrint`, `Str$`), in a comparison
  with a constant (`CNIF 2147483647+1>0` true). Where a whole value is
  needed (a Long, Word or Byte destination or parameter, `#c=`, `CNIF E`,
  `Dc`, the `Dcb` count, an inline-assembler operand, `~E~`, an array
  index) it keeps its low 32 bits, as today and in the originals, and the
  compiler gives a new type warning (proposed: `decwrap`, "Decimal constant
  beyond the Long range wraps"; design Q10). A calculation of `$` and `%`
  numbers only (and pattern `#` constants) is a bit pattern and wraps as
  now, without a warning. "Numeric Over Flow" only beyond 2^47 (design
  Q5). A fixed original bug: kind F, `fixed-orig = 1321`.
- **Texts that change with the fix** (the user's follow-up above): the
  scenario "A lone Quick compared with a whole constant beyond the Long
  range" (`q<2147483648+0` stays false), the #1318 row of
  `docs/blitz2/deviations.md`, the #1318 entry of the website
  (`expressions/index.md`, anchor `quick-compare-beyond-long`), the case
  `long_bit_pattern` of `tests/bug-orig/compiler/compiler-quick-cmp-whole-const.test.bas`
  (`sum_right`, `sum_right_greater`).
- **Open before the fix of #1321** (design.md, "Open Questions"): a `#`
  constant (`#c=2147483647+1`), the Quick destination, beside a Float,
  quotients/`Mod`/shifts/bit operators over such a calculation, beyond
  2^47, beside a whole variable, the consumers the decision does not name,
  the warning's name, the conflict with "A library-dependent constant
  takes the port's rule", and a side finding of #1325
  (`w.w=16777217.0+0`). The spec deltas are written with the recommended
  options; the user's answers are folded in with `openspec-update-change`
  before task group 3.

### Not in scope

- A lone whole literal from 2147483648 to 4294967295 outside a Quick
  comparison (`l<2147483648`, `r.l=2147483648`): it stays the Long of its
  bit pattern (requirement "A whole literal that does not fit a Long is
  refused", #1248, #1318). Design Q8 asks whether that is to follow.
- A whole value with a point in every operation (`l+16777217.0`,
  `CNIF 16777217.0=16777217`): the general case left out by
  word-const-compare; a Float operation in a constant evaluation is #1286.
- Comparisons decided by the value range (#1309).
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
  the Long range keeps its exact value" (#1321) and "A whole number written
  with a point is its whole value where a whole value is taken" (#1325);
  MODIFIED "A constant expression is computed like its variable form" (the
  exception), "A whole constant beyond the Long range beside a Quick is a
  48.16 constant" (the scenario `q<2147483648+0`), "A constant is converted
  to its consumer when the program is compiled" (a whole number with a
  point by its written value), "A constant evaluation keeps its values and
  errors" (the scenarios of #1300, #1319 and "Whole arithmetic beyond the
  Long range"), "A library-dependent constant takes the port's rule"
  (design Q7).
- `compiler/warnings`: ADDED the warning of a decimal constant that wraps to
  32 bits; MODIFIED "Where the type warnings are shown" (its name in the
  list).

## Impact

- Code: `programs/blitz2/src/exprtyping.c` (`cv_node`, `cls_node`,
  `cls_big`; a walk over a whole constant calculation, without recursion
  on the left operands), `exprtyping.h`, `programs/blitz2/src/eval.c`
  (`p5elemdone`, `p5encode`, `p5litconv`, `p5constconv`, `p5constresult`,
  `p5constwhole`, `p5end`, `p5exactconst`, `p5typewarn`, `fetchconst`),
  `exprarith.c` (`exprarith_lit_conv`), `libcall.c` (`evalconstpat`),
  `compile.c` (the `#` constant's definition), `parse.c`/`parse.h` and
  `shared/ab3job/warnlist.h` (the new warning), `shared/ab3job/ab3args.c`
  and its host test if the names are listed there; the expression-matrix
  model `tools/lib/exprmatrix/model.c` and the generated matrix tests; the
  expression-type tables tool if it models the rule.
- Tests: a new test of #1325 (`fixed = 1325`); a new bug-orig test of
  #1321 (REPRODUCED, then `fixed-orig = 1321`); a warning test in
  `tests/blitz2/compiler-cli` as `warn_constfrac`; changed:
  `compiler-quick-cmp-whole-const` (`long_bit_pattern`),
  `compiler-expr-1235-df-*`/`-pf-*` (`100000 * 100000` under a Float: the
  originals' 1E10, the declared deviation goes), the matrix sources
  `print-a/b`, `if-a/b` and, by design Q2/Q9, `dq`/`pq`/`dw`/`db`/`pw`/
  `dl`/`pl` (warnings, code), `const-eval`, `const-eval-overflow`
  (`hash-round.bas`: `#c=2147483646.0` compiles), `lmullib-cross-swap`
  (a warning).
- Results that change (rule 3): no source of the CD (measured: 0 of 724
  under every option); the executables of the project's tests listed above
  and of any source with such a calculation outside a whole consumer;
  listed per fix task in `prev-intended/` and named in the commit message.
  No library file, `acidlibs`, `deflibs` or TED file changes.
- Runtime cost (D-056): none for whole consumers (the same code); a
  calculation that becomes a 48.16 constant beside a Quick or Float costs
  what the 48.16 or Float form of the operation costs, only in sources that
  wrapped before.
- Docs: `docs/blitz2/expression-types.md` (the rule, the warning table),
  `docs/blitz2/expression-tree.md`, `docs/blitz2/deviations.md` (a kind-F
  row #1321, the #1318 row, the kind-B row of the constant evaluation),
  the site pages that list the warnings (coordinator).
- Overlaps: `eval.c` with `compiler-function-optimizer` (`afunction`, other
  functions); `shared/ab3job/warnlist.h`, `parse.h` and the
  `compiler/warnings` spec with the paused `ab3-mode-g5` (the warning
  `procend`); `docs/blitz2/deviations.md` with `ab3-mode-g5` (the #940
  row). Design D7.
