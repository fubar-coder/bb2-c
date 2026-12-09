# Design

## Context

See proposal.md, "Why". The measurement (`reports/measurement.md`, a copy of
the decisions repository's `tasks/1321-1325-measurement.md`; the prototype
diff `proto-all-modes.diff` is in `tasks/1321-1325-drafts.md` there) was
taken on main da9a12c81 with the port, blitz2 1.95 and 2.10.

**#1321, where the wrap comes from** (measurement, part A, file:line on
da9a12c81):

- `exprtyping.c:380` (`cv_node`, `ETN_CONST`): a whole literal's value is
  cut to 32 bits; its written value stays in `q` (`qset`). `:484` wraps a
  whole `+ - * / Mod` to its class (`cv_wrap`), `:397` the unary minus.
- `exprtyping.c:2366` (`cls_node`): a whole operation of two Longs is a
  Long. `:2150` (`cls_big`), `:2217`: only a literal (also under minus
  signs) beyond the Long range is a 48.16 constant beside a Quick; a sum is
  a `BIN` node and stays a Long (why `q<2147483648` is true and
  `q<2147483648+0` is not).
- `eval.c:5671` (`p5exactconst`): the 48.16 comparison is chosen from the
  constant's value, already wrapped for a calculation. `eval.c:8250`
  (`p5constresult`): a constant evaluation takes the Long as it is.
- The decimal/pattern tracking of `quickwrap` exists: `eval.c:3261`,
  `:3281` (`litpattern`), `:3362` (`fetchconst`), `:5393`, `:8881`
  (`p5pattern`); `libcall.c:581`, `:1647` (`evalconstpat`);
  `compile.c:1428`; `parse.c:1188`. `p5pattern` and `evalconstpat` call a
  calculation a pattern only when all its constants are `$`, `%` or
  pattern `#` constants; that is the rule the user chose ("Pattern only if
  all $/% (Recommended)").
- A `#` constant is a 32-bit value (`fetchconst`, `eval.c:3361`;
  `l->pc = evalconst2`, `compile.c:1427`): `#kd=2147483647+1` is
  -2147483648 when it is defined.

**#1325, every path that takes the value by its Float** (measurement, part
B, paths 1 to 9): `eval.c:5398` (`p5elemdone`: `num/den` from the FFP
number, the written value in `dnum/dden` and `q`); `eval.c:8234-8238`,
`:8255-8267` (`p5constresult`, converted with `exprarith_ffp_whole`;
`p5constwhole` at `:8213` already asks the written value); `eval.c:9133`
(`kfold`) -> `p5litconv` `:7976` -> `exprarith_lit_conv`
(`exprarith.c:651`, last branch); the same call's `EXA_OVF` (run-time
conversion when the Float does not fit); `eval.c:5949` (`p5encode`) and
`:8006-8024` (`p5constconv`); `eval.c:9078` (`p5caseq`); `eval.c:8940`
(`p5pointwhole`, the written value beside a Byte/Word/Long variable since
#1298); `eval.c:5652`, `:8294` (`p5exactconst`, `p5constapply`);
`exprtyping.c:389`.

**Impact measured** (measurement, part C): no CD result changes under any
option (P1, P2, P3, I1, I2: 0 of 724). The project's tests that change are
named in the proposal, "Impact".

Recorded material read for this design (decisions repository):
`decisions.md` D-042 to D-056 (D-042, D-043, D-044, D-047, D-048, D-050,
D-056 bear on it); `process.md`, `catalog.md`; round `first-release`,
`decisions.md`, the entries "q<2147483648+0: no silent wrap" (with its two
follow-ups), "#1325: a number with \".0\" is a whole number", "#1321/#1325
after the measurement" (with its follow-ups), "word-const-compare: a whole
value with a point is a whole value; #1302 no site row", "A whole value
with a point in comparisons; the Bit* fixes", "single-expression-emitter
5.4: constant Mod folding with shared code", "single-expression-emitter:
the same for p5libmul (lmullib)" (all read whole), "A fixed port bug in
deviations.md only where it differs, as kind T", "Port bugs on the
website: only the deviations a user meets" (headings); `tasks/1321-1325-measurement.md`,
`tasks/1321-1325-drafts.md`. Greps: `grep -n '^## '` of `decisions.md` and
of the round's `decisions.md`; `grep -rn '196608'` and `grep -n -i
'lmullib\|library-dependent'` over the decisions repository. No candidate of
`decision-candidates.md` names #1321 or #1325
(`grep -n '1321\|1325\|2147483648\|decimal\|Long range'` and the headings
of `decision-candidates.md`; `grep -n '1321\|1325\|1318'` of
`areas/compiler.md` and `tasks/decisions.md`: no hits). The candidate
"2026-12-07 The CD's acidlibs: supported, no full compatibility promised"
bears on Q7 (the library-dependent constant), which makes Q7 the user's
(process step 2).

Read for the revision with the answers (2026-12-09): the round's entries
"decimal-constant-intent: open questions, first part" (whole, with its
follow-ups) and "#1321/#1325 after the measurement" (whole, with its
follow-ups); `decisions.md` D-042, D-043, D-044, D-048; `process.md`,
`catalog.md`; the candidate "2026-12-09 Comparisons, bit operators and
arithmetic operators follow different rules" of `decision-candidates.md`
(not a rule: not used here); issues #1309 and #1321; the main spec's
requirements "A whole constant beyond the Long range beside a Quick is a
48.16 constant", "A whole literal that does not fit a Long is refused",
"A whole constant from 32768 to 65535 compared with a Word variable is the
word it stands for", "The whole-division exception under a Quick or Float
destination", "A whole division beside a Quick keeps its fraction",
"The conversion of a whole value to a Quick wraps", "Without a destination
a 48.16 value is a Quick, a Long or a Float"; the case `long_bit_pattern`
of `compiler-quick-cmp-whole-const` and the site entry
`quick-compare-beyond-long`. Greps: `grep -n '^## '` of the round's
`decisions.md`, of `decisions.md` and of `decision-candidates.md`;
`grep -n '1321\|1325\|1318\|2147483648\|decimal\|Long range\|1309'` of
`decision-candidates.md`; `grep -rn '1318\|1321\|1309'` of
`areas/compiler.md` and `tasks/decisions.md` (no hits).

Read for the revision with Q14's answer (2026-12-09): `decisions.md` D-057
(whole), D-042, D-043; the round's entry "#1321/#1325 after the
measurement" (its follow-ups on Q14, on `Case` and on a value outside the
unsigned range of the width); `process.md`, `catalog.md`; the candidate
"2026-12-09 Comparisons, bit operators and arithmetic operators follow
different rules" (its comparison part became D-057); the main spec's
requirements of #978, #1298 and #1302 (a Byte or Word compared with a
constant from 128 to 255 or 32768 to 65535, and their `Case`). Greps:
`grep -n '^## '` of `decisions.md` and the round's `decisions.md`;
`grep -n 'D-057\|1327\|Q14\|bit pattern\|Bitmuster'` of
`decision-candidates.md`; `grep -rn '1327\|D-057'` of `areas/`,
`tasks/decisions.md` and the round's `coordinator-decisions.md`.

## Goals / Non-Goals

**Goals:**

- #1325: the written whole value on every path the measurement lists
  where a whole value is taken; the Float paths unchanged.
- #1321: the rule of the spec delta, decided in the typing pass (`cls_node`,
  `cv_node`) by one predicate "decimal whole calculation beyond the Long
  range", reused by `p5constresult`, `p5exactconst` and the warning.
- `#1327`: a lone decimal literal beyond the Long range compared with a
  Byte, Word or Long by its written value (D9).
- A bug-orig test of #1321 and one of `#1327`, each REPRODUCED before its
  fix and FIXED after it; a fixed test of #1325; a warning test as `warn_constfrac`.
- Every other result byte-identical (prev comparison, lists per task).

**Non-Goals:**

- A wider store for `#` constants (Q1: the low 32 bits with `decwrap`).
- A lone whole literal outside a comparison (`r.l=2147483648`,
  `NPrint l+2147483648`: the Long of the bit pattern, as now).
- The warning and fold of a comparison that is always true or false
  (#1309, a change of its own right after this one; Q8), the general case
  of a whole value with a point in every operation, #1286, #1323, #1324.
- The website files (the coordinator's; drafted in `reports/site-draft.md`).

## Decisions

### D1. #1325 first, then #1321

#1325 is small (paths 2 to 5 of part B, prototype P3: one test source
changes), a port bug with no open question but Q11, and it touches
`p5constresult`, which #1321's whole-consumer path (low 32 bits and the
warning) extends: with the written value in place first, #1321's
`p5constresult` change sees one reading of a lone constant instead of two.
#1321 waited for the answers to Q1 to Q10 (given 2026-12-09). The two fixes are
independent in their tests; the prev lists are written per task against
the commit before it.

`Point: #1325 first changes nothing #1321 needs; a conflict in p5constresult is re-done in 3.2 — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor` (the planning agent's choice).

### D2. #1325: one test "the written whole value", in the typing pass's readers

A helper that returns the written whole value of a lone literal with a
point (`p5literal`, `dnum % dden == 0`, minus signs applied) is used by
`p5constresult` (value and the Long range check by the written value:
`#c=2147483646.0` taken, `#c=2147483648.0` "Numeric Over Flow" as now),
`p5litconv` (Long/Word/Byte wanted: the value, its low 16/8 bits; no
`EXA_OVF` run-time conversion for a value inside the Long range) and
`p5encode`'s lone-literal branch; `Case` follows through `kfold` (the Case
is evaluated again in the Select's type). The prototype P3 shows the
places (drafts, `M1321 == 13`); the implementation is one helper, not
three copies. Float destinations and the Float readings keep `num/den` from
the FFP number. Function heads of the changed functions
(`docs/development.md`, "Function comments").

### D3. #1325 is a port bug, `fixed = 1325`

The originals refuse every probe (260 x "Numeric Over Flow"), so the test
`tests/blitz2/const-point-whole-value.test.bas`/`.toml` (name may be
adapted) has the key `fixed = 1325` and port cells only (the original
cells would be a compile error of every case; how the configuration keeps
them out is the implementer's, as in the existing `fixed` tests of
`tests/blitz2`). A test with `fixed` cannot be committed before its fix
(it would be REGRESSED): it comes with the fix commit. The kind-B row of
the constant evaluation (`docs/blitz2/deviations.md`, the row of
`p5constresult, p5constwhole`, at line 165 on da9a12c81) gets the written
whole value (`#c=16777217.0` 16777217); no kind-F row, no website row
(the user's rules "A fixed port bug in deviations.md only where it
differs, as kind T" and "Port bugs on the website: only the deviations a
user meets").

### D4. #1321: one predicate over the constant subtree, walked in a loop

`exprtyping` gets a function that computes the exact value of a whole
constant calculation (`+ - * /`, `Mod`, the unary minus; 64-bit, overflow
checked; `/` rounded towards zero and `Mod` with the divisor's sign, as
the variable form's whole operations, Q4),
whether it is decimal (the rule of `p5pattern`/`evalconstpat`: a pattern
only when every constant is `$`, `%` or a pattern `#` constant) and
whether its value or a part of it is beyond the Long range or beyond
±(2^47-1). The prototype walked the tree by recursion and broke
`expr-limits` and `expr-stack` ("Expression too Complex" on chains of 1000
constants); the walk SHALL follow the left operands in a loop, as the file
does elsewhere, and keep the right operands' depth to what the pass
already allows. `cls_node` marks such a node as 48.16 (`CK_Q`, `CS_Q48`,
as `cls_big` for a literal) in the consumers of the spec delta, also in an
ordering comparison with a Byte, Word or Long (Q8) and in an equality or
`Case` with a value outside the unsigned range of the other operand's
width (Q16: never equal); in an equality or `Case` beside a Long a value
from 2147483648 to 4294967295 is the Long of its low 32 bits (D-057, Q14),
the value and code of today; under a Quick destination the node stays whole class, so the
conversion wraps modulo 65536 with `quickwrap` as today (Q2);
`p5constresult`, the whole destinations, typed parameters, `Dim` sizes,
the operands of shifts and bit operators and an operand beside a whole
variable under a whole destination keep the low 32 bits and call the
warning (Q1, Q4, Q8, Q9); `p5exactconst` takes the 48.16 comparison from
the exact value. A value or any intermediate beyond ±(2^47-1) is
"Numeric Over Flow" at the line, whatever the consumer (Q5). Where a rule
of whole division keeps a quotient's fraction (under a Quick or Float
destination, beside a Quick), the fraction is taken from the exact
operands.

`Point: the loop over the left operands misses a right-deep tree (a+(b+(c+...))) and recursion hits the limit there — L1 Unlikely / I2 Medium / E3 Proven (the prototype's artefacts are left-deep chains, measurement part C) → Monitor` (the planning agent's choice; the depth of right operands is bounded by the bracket limit the pass already checks).

### D5. #1321: the warning `decwrap` beside `quickwrap`

A new type warning, `decwrap`, "Decimal constant beyond the Long range
wraps" (Q10, answered): an entry after
`CONSTFRAC` in `shared/ab3job/warnlist.h`, `W_TYPELAST` moved, its text in
`parse.c`'s `typewarntext`, `ab3args.c` and its host test where the names
are listed, given once per expression from `p5typewarn` (or the
whole-consumer place) where the exact value at a whole consumer is beyond
the Long range; the rows of `docs/blitz2/expression-types.md`'s warning
table, `docs/ab3/usage.md`'s list if it lists them, the site pages that
list the warnings (coordinator). Tests as `constfrac`'s
(`tests/blitz2/compiler-cli`: `warn_decwrap`, `warn_decwrap_off` (the same
executable), `warn_decwrap_werr`; the editor shows none: `warn-types`),
and a check that the test fails with the warning's call removed (scratch
build).

### D6. #1321 is an original bug, `fixed-orig = 1321`

The originals wrap (measured, 1.95 and 2.10 agree in all 322 value
probes): a bug-orig test of the BASIC test model,
`tests/bug-orig/compiler/compiler-decimal-calc-beyond-long.test.bas`/`.toml`
(name may be adapted), matrix `port`, `orig195`, `orig210` as
`compiler-quick-cmp-whole-const`, the originals' values as declared
deviations of their cells (measurement, part A). Its cases are the
consumers whose value changes (beside a Quick, under a Float destination,
beside a Float, `NPrint`/`Str$`/an untyped parameter, `If E`, `CNIF E>0`,
a quotient and `Mod` (Q4), an ordering comparison beside a Byte, Word or
Long (Q8), an equality and the `Case` of a Long `Select` with a value
outside the unsigned range of the width (Q16, never equal)); the equality
and the `Case` beside a Long with a value from 2147483648 to 4294967295
(D-057, the bit pattern) as agreement cases; the whole consumers (also a typed
parameter, a `Dim` size, a shift and a bit operator, Q4/Q9), the Quick
destination (Q2) and the `$`/`%` controls as agreement cases; beyond
2^47 (Q5) as compile-error cases. It
is committed first with `BUG(orig) (#1321)` at the place of the fix and
comes out REPRODUCED; the fix commit adds `fixed-orig = 1321`. The
warning is tested by D5's tests, not by this test (the originals have no
warnings). A kind-F row #1321 in `docs/blitz2/deviations.md`; the #1318
row (line 167) loses "and a whole sum (`q<2147483648+0`)" (and, with D9,
"a constant beside a Long or a Word"). Proposed
severity 5 and topic "Compiler", as #1318 (no CD source has such a
calculation; measurement, decision point 10); the coordinator decides.

### D7. Overlaps with open changes

- `programs/blitz2/src/eval.c`: also edited by `compiler-function-optimizer`
  (`afunction`, the label references), in other functions. No order
  needed; the later merge rebases.
- `shared/ab3job/warnlist.h`, `programs/blitz2/src/parse.h` (`W_TYPELAST`),
  `shared/ab3job/ab3args.c`, spec `compiler/warnings`: also by the paused
  `ab3-mode-g5` (the warning `procend`, an ADDED requirement). The warning
  numbers are bits of a set in order: this change takes the next number,
  `procend` the one after when ab3-mode-g5 is taken up again (it is paused
  by the round's decision "AB3 out of build and tests until it is taken up
  again"). The spec deltas do not touch the same requirement.
- `docs/blitz2/deviations.md`: also by `ab3-mode-g5` (the #940 row), other
  rows.

`Point: the order with ab3-mode-g5 for the warning numbers — L1 Unlikely / I4 High / E3 Proven (ab3-mode-g5 paused by a recorded decision; its tasks 4.2/4.3 open) → Plan` (the planning agent's choice: this change first).

### D8. The texts the user said change with the fix

The spec scenario (delta MODIFIED), the #1318 row of `deviations.md`, the
case `long_bit_pattern` of `compiler-quick-cmp-whole-const` (`sum_right`
-1, `sum_right_greater` 0 with #1321's fix; `long_less` -1, `word_less` -1
with D9's fix; its header comment; the expected values change in the fix
commits, the originals' values become declared deviations of their cells,
the scenario of the test not), the website entry
`quick-compare-beyond-long` (drafted in `reports/site-draft.md`). The user:
"Nein, das wird eh geändert werden, sobald #132 behoben ist." and, for the
lone literal, the answer to Q8.

### D9. The lone decimal literal beside a Byte, Word or Long (`#1327`)

Scope added by the answer to Q8 (the user: "aber `If l<2147483648` sollte
exakt geprüft werden"; the split: "Ja, mach das"). A whole literal from
2147483648 up to 2^47-1 (also under minus signs, down to -(2^47-1)),
written in decimal, that is an operand of a comparison with a Byte, Word
or Long operand or the `Case` of a Byte, Word or Long `Select`, is a 48.16
constant of its written value, and the comparison is the 48.16 comparison
(as `cls_big` does beside a Quick since #1318, `exprtyping.c:2150`,
`:2217`); a `$`/`%` literal and a `#` constant stay the Long of their bit
pattern (the pattern tracking of `quickwrap`). A literal beyond 4294967295
there compiles (today "Numeric Over Flow"). Equality (`=`, `<>`) and
`Case` by D-057 (Q14, Q16): beside a Long a literal from 2147483648 to
4294967295 stays the Long of its bit pattern (`l=4294967295` true for
`l.l=-1`, today's value and code); a literal outside the unsigned range of
the other operand's width (beside a Long beyond 4294967295 or below
-2147483648, beside a Word or a Byte every such literal) is compared
exactly, so `=` and `Case` never match and `<>` always holds. The
existing rules of #978, #1298 and #1302 are not changed by it: they
already take a constant from 128 to 255 (Byte) or 32768 to 65535 (Word) as
the value it stands for and compare every other constant inside the Long
range exactly (`a=$FF90` 0, `Case 65536` under a Word not taken, `w=65536`
false); what changes for a Byte and a Word is only a decimal constant
beyond the Long range (`w=4294967295` was the Long -1, true for `w.w=-1`;
now false), which this change compared by its written value already before
D-057.

An issue of its own (Q15), opened by the coordinator before task 3.3, a
bug-orig test of its own
(`tests/bug-orig/compiler/compiler-whole-cmp-beyond-long.test.bas`, name
may be adapted; matrix as D6; the cases of the ADDED requirement and the
hex and `#` controls), committed REPRODUCED with `BUG(orig) (#1327)` in
`cls_big`, then the fix commit with `fixed-orig = 1327`. It follows
#1321's fix (both touch `cls_big`/`cls_node` and the case
`long_bit_pattern`): the later commit sees one reading of the node. Not
measured before: the bug-orig task counts the CD and test sources whose
results change (prev run with an empty list); a CD source among them is
reported before the fix, since the proposal's "no CD source" holds only
for #1321. The comparison is computed at run time (always true or false
for a Byte, Word or Long: the warning and the fold are #1309); its code
is the 48.16 comparison, more than the Long comparison of today, only in
sources with such a comparison (D-056: no hot path known; the count above
names them).

`Point: #1327 after #1321 in the same functions — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor` (the planning agent's choice).

## Risks / Trade-offs

- [A 48.16 constant beside a Long or Quick costs more code than the Long
  did] → only sources that wrapped before change; the prev lists name them
  and `PREV_NOTLARGER` is not used for #1321's task (code may grow); no CD
  source is affected (measured).
- [The rule reaches consumers the measurement did not probe (a typed
  parameter, `Dim` size, `Select`)] → answered by Q9; the bug-orig test
  gets a case per consumer.
- [The warning fires where the value is right by modular arithmetic
  (`r.l=l+(2147483647+1)`)] → the user chose it (Q8, option 1).
- [The lone literal beside a Byte, Word or Long changes sources nobody
  measured, also on the CD] → D9: counted in task 3.3 before the fix; a CD
  source stops the task with a report.
- [A literal and a calculation differ outside a comparison:
  `NPrint l+2147483648` is the bit pattern, `NPrint l+(2147483647+1)` the
  exact value] → named in "Not in scope" of the proposal; a follow-up is
  the user's to ask for.

## Migration Plan

None: a compiler change; no file format changes (Q1 keeps the 32-bit
store of `#` constants; resident files unchanged).

## Open Questions

Each with its options, the recommended one and its rating (catalog of the
decisions repository). Q1 to Q10 and Q13 were for the user; Q6 (as D4),
Q11 and Q12 (as D7) are the planning agent's choices, shown for the
record. Q1 to Q11, Q14 and Q16 are answered (each marked with its entry
and quote, 2026-12-09; Q14 and Q16 through D-057 and its follow-up); Q13
stays the coordinator's; Q15 is the planning agent's choice. Q17 to Q19
came up when D-057 was folded in and are open for the user. The spec
deltas follow the answers; where Q17 to Q19 bear on them they keep the
text as it was before D-057 and say so.

**Q1. A `#` constant (`#c=2147483647+1`).** It holds 32 bits
(`fetchconst`, `compile.c:1427`).
(a) The low 32 bits with `decwrap` at the definition; `q<#c` stays false
(as the spec says for `#k=2147483648`) — recommended: the recorded rule of
"#1321/#1325 after the measurement" lists `#c=` among the places that need
a whole value; asked only because the measurement listed it as decision
point 3 of its own.
(b) "Numeric Over Flow" at the definition (25 test sources change under I1;
the scenario "Whole arithmetic beyond the Long range" turns to an error).
(c) A wider store: the `#` constant keeps 48.16 (touches `compile.c`,
`fetchconst`, every consumer of `#` constants, resident files).
`Point: (a) the user wants #c to keep the intent — L2 Possible / I3 Observable / E3 Proven (fetchconst, measurement point 3) → Decide`. Option (c) is I4 (more than this change re-planned).

*Answered* 2026-12-09 (round `first-release`, entry "decimal-constant-intent: open questions, first part"): "Low 32 bits + warning (Recommended)". Option (a): a `#` constant from a decimal calculation beyond the Long range keeps the low 32 bits with `decwrap` at the definition.

**Q2. Under a Quick destination** (`q.q=2147483647+1`, `q2.q=100000*100000`).
(a) As every whole constant: wrap to the Quick (the whole number modulo
65536) with `quickwrap` (requirement "The conversion of a whole value to a
Quick wraps"); values as today (0, -7168), the matrix cells
`dq`/`pq-mul-cl-cl` unchanged — recommended.
(b) The 48.16 rules (requirements "The conversion to a Quick saturates",
"A + or - chain converted to a Quick wraps"): a sum wraps (0), a product
saturates ($7FFFFFFF), as the prototype P1; the matrix cells change.
`Point: (a) the user prefers the 48.16 reading also here — L2 Possible / I3 Observable / E3 Proven (P1 values, measurement C) → Decide`.

*Answered* 2026-12-09 (round `first-release`, entry "decimal-constant-intent: open questions, first part", Q2 follow-up, after today's values were shown: `q.q=65535` -1, `65535+1` 0, `2147483647+1` 0, `100000*100000` -7168, all with `quickwrap`): "Option 1, Wrap mit quickwrap". Option (a): a decimal value outside the Quick range under a Quick destination wraps modulo 65536 with `quickwrap`, as today, also `q.q=2147483647+1`; no `decwrap` there. The user first asked: "Sollte bei einem Quick nicht auch schon `q.q=65535+1` einen \"Numeric Over Flow\" auslösen? Oder einen Wrap? Und was passiert bei `q.q=65535`? Wird das effektiv zu `q.q=-1`?"

**Q3. Beside a Float** (`If f<2147483647+1`, `g.f=f*(65536*65536)`).
(a) The exact value as a Float operand: true and 2147483648, the
originals' values — recommended; read as covered by "Option 2, decimal
everywhere (Recommended)", listed because the prototype left it out.
(b) As now (false, 0).
`Point: (a) — L1 Unlikely / I3 Observable / E3 Proven (originals measured, part A "More consumers") → Plan`; shown for confirmation because the brief lists it open.

*Answered* by the planning agent's reading (Plan, above); the user's review did not contradict it (the coordinator's brief of 2026-12-09: "your reading stands"). Option (a).

**Q4. Quotients, `Mod`, shifts, bit operators over such a calculation**
(`(2147483647+1)/2` is -1073741824 today, `65536*65536/2` 0,
`(2147483647+1) LSR 1` 1073741824).
(a) `/` and `Mod` folded exactly as whole operations in 64 bits (within
±(2^47-1)), the result by the same rule (inside the Long range a whole
constant, beyond it 48.16); a shift's or bit operator's operand is a place
that needs a whole value: low 32 bits with `decwrap` — recommended (the
user's "no silent wrap"; a quotient cannot be 48.16, `7/2` would be 3.5,
so it needs the 64-bit whole fold).
(b) All four keep the low 32 bits, with `decwrap`; an issue for exact
quotients later (smaller change).
(c) Out of scope, silent as now (contradicts "Nein, 2147483648+0 sollte
nicht still umgebrochen werden.").
`Point: (a) the extra whole fold costs more than the user wants for this change — L2 Possible / I3 Observable / E2 Reasoned → Decide`.

*Answered* 2026-12-09 (round `first-release`, entry "decimal-constant-intent: open questions, first part"): "/ Mod exact, shift/bit wrap+warn (Recommended)". Option (a).

**Q5. Beyond 2^47.** The recorded rule (entry "q<2147483648+0: no silent
wrap", "48.16 upcast (Recommended)"): "Numeric Over Flow" only beyond 2^47.
(a) "Numeric Over Flow" when the value of a decimal calculation or of a
part of it leaves ±(2^47-1), in every consumer, also a whole one
(`l.l=65536*65536*65536`, 0 today, refused) — recommended (as a whole
literal beyond 2^47-1 is refused everywhere, requirement "A whole literal
that does not fit a Long is refused").
(b) Only where the value is taken as 48.16; a whole consumer keeps the low
32 bits with `decwrap`.
`Point: (a) a source that compiled no longer compiles — L2 Possible / I3 Observable / E2 Reasoned (no CD source: I1 refuses every such calculation and changes none of 724) → Decide`.

*Answered* 2026-12-09 (round `first-release`, entry "decimal-constant-intent: open questions, first part"): "Numeric Over Flow everywhere (Recommended)". Option (a): beyond ±(2^47-1), the value or any intermediate, in every consumer.

**Q6. The prototype's recursion.** D4: a loop over the left operands.
`Point: as D4 — L1 Unlikely / I2 Medium / E3 Proven → Monitor` (the planning agent's choice).

*Taken* as D4 (the planning agent's choice).

**Q7. "A library-dependent constant takes the port's rule"** (requirement
from the user's answers of 2026-12-07, round `first-release`, entries
"single-expression-emitter 5.4: constant Mod folding with shared code" —
"Die mitgelieferten acidlibs sind relevant." — and "single-expression-emitter:
the same for p5libmul (lmullib)"; scenario `196608*30000` as an
inline-assembler operand is 1603272704). A contradiction to name, not to
resolve: under the decision of 2026-12-09 a decimal product beyond the Long
range is no lmullib product any more outside a whole consumer
(`NPrint 196608*30000` 5.89824E+9 instead of 1603272704).
(a) Narrow the requirement to whole operations; the scenario keeps
1603272704 with `decwrap` (the delta as written) — recommended: the
2026-12-07 answers chose which library gives the value, not whether a
decimal product wraps; the later answer is for this case.
(b) Exempt library-dependent products from #1321 (they keep the lmullib
value everywhere).
`Point: (a) — L1 Unlikely / I2 Medium / E2 Reasoned → Decide` (step 2: the requirement rests on recorded answers of another case).

*Answered* 2026-12-09 (round `first-release`, entry "decimal-constant-intent: open questions, first part", follow-up Q7-Q10): "Narrow the old rule (Recommended)". Option (a): the 2026-12-07 rule holds where a whole value is needed (the inline-assembler operand keeps 1603272704, now with `decwrap`); `NPrint 196608*30000` prints 5.89824E+9.

**Q8. Beside a whole variable, and the lone literal.** P2 left a
calculation beside a whole variable a Long (`l<2147483647+1` false for
`l=1`, `NPrint l+(2147483647+1)` -2147483647).
(a) In a comparison and where no type is wanted: 48.16 (`l<2147483647+1`
true, `NPrint l+(2147483647+1)` 2147483649); under a whole destination
(`r.l=l+(2147483647+1)`): the operand keeps its low 32 bits with `decwrap`
(the same value and code as today) — recommended.
(b) Beside a whole variable always the low 32 bits with `decwrap`.
The lone literal `l<2147483648` stays false (out of scope, #1318's rule);
the user may want a follow-up question for it, since `l<2147483648+0`
would then be true and `l<2147483648` false.
`Point: (a) the inconsistency with the lone literal is not wanted — L2 Possible / I3 Observable / E2 Reasoned → Decide`.

*Answered* 2026-12-09 (round `first-release`, entry "decimal-constant-intent: open questions, first part", Q8 follow-up; first "Bitte genauer erläutern", then): "Ich bin für Option 1, aber `If l<2147483648` sollte exakt geprüft werden - mit Warnung, dass der Ausdruck immer `False` ist." Option (a) for the calculation. The lone literal is in scope now (D9): a lone decimal literal beyond the Long range beside a Byte, Word or Long is compared with its written value; a hex or binary one stays the bit pattern. The quote says "immer `False`"; compared exactly, `l<2147483648` is always true for a Long (the coordinator pointed it out to the user). The warning and the fold are #1309, a change of its own right after this one (the user on that split: "Ja, mach das"). The quote's last sentence ("Ich hänge immer noch der Idee nach, dass Vergleichsoperatoren anders zu behandeln sind als Bit-Operatoren, welche wiederum anders zu behandeln sind als arithmetische Operatoren.") is a candidate of `decision-candidates.md`, not a rule; this design does not rest on it.

**Q9. Consumers the decision does not name.**
(a) A typed `.l`/`.w`/`.b` parameter and an array or field size: whole
(low 32 bits, `decwrap`; a size beyond the Long range may instead be
"Numeric Over Flow"); `NPrint`, `Str$`, untyped parameters: 48.16 by
"Without a destination a 48.16 value is a Quick, a Long or a Float"
(`Str$(2147483647+1)` "2.147483E+9"); `If E`/`While E`: the 48.16 value
tested (`If 65536*65536` true; `CNIF 65536*65536` stays false with
`decwrap`, a whole consumer by the decision); a `Case` of a Long `Select`:
compared exactly (`Case 2147483647+1` matches no Long) — recommended.
(b) Every unnamed consumer as a whole one (low 32 bits, `decwrap`).
`Point: (a) `If 65536*65536` true against `CNIF 65536*65536` false is not wanted — L2 Possible / I3 Observable / E2 Reasoned → Decide`.

*Answered* 2026-12-09 (round `first-release`, entry "decimal-constant-intent: open questions, first part", follow-up Q7-Q10): "By the value's use (Recommended)". Option (a): a typed whole parameter and a `Dim` size need a whole value (low 32 bits, `decwrap`; no "Numeric Over Flow" for a size inside ±(2^47-1)); `NPrint`, `Str$` and untyped parameters get 48.16; `If 65536*65536` is true; a `Case` of a Long `Select` compares exactly.

*Changed by D-057* (2026-12-09, Q14 below): the `Case` of a Long `Select`
and an equality beside a Long take a value from 2147483648 to 4294967295
as the Long of its bit pattern (`Case 2147483647+1` matches
`l.l=-2147483648`, as today and in the originals); a value outside the
unsigned range of the width is compared exactly (Q16; `Case 65536*65536`
matches no Long). The same for Q8's answer: only the ordering comparisons
of a calculation beside a Byte, Word or Long compare the exact value in
the whole range.

**Q10. The warning's name and text.**
(a) `decwrap`, "Decimal constant beyond the Long range wraps" —
recommended (it names what the user cares about: the decimal intent).
(b) `constwrap`, "Whole constant wraps to 32 bits".
`Point: (a) — L2 Possible / I3 Observable / E1 Assumption (a naming choice; nothing to measure) → Decide`.

*Answered* 2026-12-09 (round `first-release`, entry "decimal-constant-intent: open questions, first part", follow-up Q7-Q10): "decwrap (Recommended)". Option (a): `decwrap`, "Decimal constant beyond the Long range wraps".

**Q11. #1325's side finding `w.w=16777217.0+0` (2; `l.l=16777217.0+0`
is 16777217; path 5, `p5constconv`).** The requirement "A Float-class
constant expression is computed with the written decimal values" already
prescribes the exact value cut to a whole number (16777217, so w is 1):
a port bug by the spec. Recommended: an issue of its own (rule 4: one
issue per bug; the coordinator opens it, D-048), fixed in this change as
task 2.3, a commit of its own (`fixed = N`).
`Point: the fold path is a separate bug in the same function — L2 Possible / I2 Medium / E3 Proven (measurement B, path 5) → Plan` (the planning agent's choice; the coordinator opens the issue).

*Answered* 2026-12-09: stays as planned (the coordinator's brief): an issue of its own, opened by the coordinator (task 1.3); its number is written as `#1326` until then.

**Q12. The order with ab3-mode-g5** (warning numbers): D7 → Plan.

**Q13. #1321's severity and topic** (the coordinator's, CLAUDE.md rule 4):
proposed 5 and "Compiler", as #1318; the same proposal for `#1327`.

**Q14. An equality or a `Case` with a lone decimal literal beside a Long**
(`r.l=(l=4294967295)`, `Select l : Case 4294967295` with `l.l=-1`; today
and in the originals -1 and the case taken, the constant being the Long
-1). The recorded rule of the Q8 follow-up says "a lone decimal literal
beyond the Long range beside Byte/Word/Long is compared exactly too (hex
stays the pattern)"; the user's quote names only `If l<2147483648`. An
answer for another case bears on it: for a Word the user chose the word a
decimal constant stands for in an equality ("Falls Word, würde ich das
genauso betrachten wie `If w=36864`, bzw. `If w=-28672`.", #1298, and the
`Case` of #1302), and #1309's text plans an "unsigned view" for `=`,
`<>`, `Case`. Process step 2: the user's.
(a) Exact also for `=`, `<>` and `Case` (always false/true, `Default`
taken), as the recorded rule is worded and as the recorded rule of Q9's answer
for a calculation ("By the value's use (Recommended)": "Case of a Long
Select compares exactly") — recommended: one
rule for the decimal intent, the same for a literal and a calculation;
a source that means the bit pattern writes `$FFFFFFFF`.
(b) For `=`, `<>` and `Case` from 2147483648 to 4294967295 the Long the
constant stands for (as #978/#1298/#1302 for a Byte and a Word), exact only
for the ordering comparisons and beyond 4294967295.
`Point: (a) a source that writes 4294967295 for -1 in an equality changes its result — L2 Possible / I3 Observable / E2 Reasoned (no measurement of the lone literal yet; D9's count gives it) → Decide`.

*Answered* 2026-12-09 (round `first-release`, entry "#1321/#1325 after the measurement", Q14 follow-ups): "Wir sollten das genauer spezifizieren: Es gibt auch einen Unterschied bei den Vergleichsoperatoren zwischen `=`/`<>` und `<`/`>`/`<=`/`=<`/`>=`/`=>`. Bei `=`/`<>` gilt das Bitmuster, bei den anderen der exakte Vergleich."; for `Case`: "Yes, Case like = (Recommended)"; made general: "Yes, with this wording" — `decisions.md` D-057: "Comparisons of a whole value (Byte, Word, Long) with a constant: `=`, `<>` and `Case` compare the bit pattern of the value's width (a constant from the unsigned range of that width is the value it stands for: `w=36864` is `w=$9000`, `l=4294967295` is `l=-1`); `<`, `>`, `<=`, `=<`, `>=`, `=>` compare the exact written value." Option (b), for a lone literal and a calculation alike (D-057 speaks of "a constant"): `l=4294967295` and `Case 4294967295` with `l.l=-1` are true and taken, as today; `l<2147483648` is true. The recommendation (a) is not taken; it also changes Q8's and Q9's answers for `=`, `<>` and `Case` (Q9 above).

**Q16. `=`, `<>` and `Case` with a value outside the unsigned range of the width** (`l=4294967296`, `l=2147483647*4`, `w=4294967295`, `Case 65536*65536` under a Long `Select`). D-057 names the constants of the width's unsigned range only.

*Answered* 2026-12-09 (round `first-release`, entry "#1321/#1325 after the measurement", last follow-up): "Bei \"einem Wert außerhalb des vorzeichenlosen Bereichs der Breite\": Warnung, ist immer false". Such a comparison is decided exactly: `=` and the `Case` never match, `<>` is always true (the quote names `=`; `<>` is its negation, pointed out to the user). The warning that it is always false or true is #1309's (a change of its own right after this one); this change gives the exact comparison, computed at run time until #1309 folds it. For a Byte and a Word nothing inside the Long range changes: the rules of #978, #1298 and #1302 already compare a constant outside 128..255 or 32768..65535 exactly (D9).

**Q17. A `$` or `%` constant in an ordering comparison under D-057** (`l<$80000000`, `l<$7FFFFFFF+$1` with `l.l=1`). D-057: "`<`, `>`, `<=`, `=<`, `>=`, `=>` compare the exact written value." The written value of `$80000000` may be read as 2147483648 or as the Long bit pattern -2147483648; the change keeps the earlier rule "hex stays the pattern" (recorded rule of the Q8 follow-up; the user earlier: "Bei Hex-Zahlen dagegen ist ein Wrap akzeptabel.") and the requirement "A whole literal that does not fit a Long is refused" (`$` constants are the Long of their bit pattern). Unclear whether D-057 fits the case: process step 2, the user's.
(a) A `$`/`%` constant is its bit pattern also in an ordering comparison: `l<$80000000` false, as today and in the originals — recommended (a `$` constant is a bit pattern everywhere else; no result changes).
(b) Its unsigned value: `l<$80000000` true, as `l<2147483648`; more sources change (every ordering comparison with a hex constant from `$80000000` up).
`Point: (a) the user meant "written value" for hex as well — L2 Possible / I3 Observable / E2 Reasoned (D-057's examples are decimal; the case was the decimal literal) → Decide`. The spec delta keeps (a), the text before D-057.

**Q18. `decwrap` for a calculation taken as a bit pattern in `=`, `<>` or `Case`** (`l=2147483647+1`, `Case 2147483647+1` beside a Long). Q1/Q8 gave the warning where a whole value is needed and the low 32 bits are kept; D-057 says such a constant "is the value it stands for", not that it wraps, and a lone literal (`l=4294967295`) gives no warning. Two recorded answers for nearby cases bear on it: process step 2, the user's.
(a) No warning: the constant is the Long it stands for (D-057), as the lone literal — recommended (the warnings spec delta lists no equality among the places of `decwrap`).
(b) `decwrap`, as every other place where a decimal calculation keeps its low 32 bits.
`Point: (a) the user wants every 32-bit cut of a decimal calculation shown — L2 Possible / I3 Observable (the compiler's messages) / E2 Reasoned → Decide`. The spec delta leaves it open in the requirement of #1321 and does not change the warnings delta until it is answered.

**Q19. A comparison of two constants in a constant evaluation** (`CNIF 2147483647+1=-2147483648`). The requirement "A constant evaluation keeps its values and errors" says a comparison there compares the exact value (false). D-057 speaks of "a whole value (Byte, Word, Long)" compared with a constant; read as a variable's width, it does not reach two constants, but by the variable-form rule a whole constant has its smallest type (-2147483648 a Long), which would make it the bit pattern (true). Unclear whether D-057 fits: process step 2, the user's.
(a) Exact (D-057 is about a Byte, Word or Long value, not two constants) — recommended (the delta as written; no CD source has such a comparison: measurement part C).
(b) As D-057 with the smaller-typed constant as the whole value.
`Point: (a) the user reads D-057 for constants too — L1 Unlikely / I3 Observable / E2 Reasoned → Plan`; shown as step 2 because the fit of D-057 is unclear.

**Q15. The lone literal as an issue of its own** (D9). Rule 4 ("one issue
per bug"): the lone literal beside a Byte, Word or Long is a behaviour of
its own (not a calculation, #1321's title; another reading in `cls_big`
than #1318's Quick case), so it gets an issue (`#1327`, opened by the
coordinator, D-048), a bug-orig test and a fix commit of its own (tasks
1.4, 3.3, 3.4).
`Point: the coordinator would rather amend #1321 than open an issue — L2 Possible / I2 Medium (tasks 3.3/3.4 merge into 3.1/3.2) / E2 Reasoned → Plan` (the planning agent's choice).
