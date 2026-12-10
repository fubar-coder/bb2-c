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
  pattern `#` constants (the rule of `quickwrap`, round `tree`,
  2026-11-29, Q14 and Q16 of type-system-rework). The user first chose
  that rule for #1321 too ("Pattern only if all $/% (Recommended)"); the
  round rule on the notation of 2026-12-10 replaces it for #1321: a
  calculation is decimal only when none of its numbers is `$` or `%`
  (D4, D11). `quickwrap` follows (Q20, answered 2026-12-10, option 1):
  `p5pattern`, `evalconstpat` and the pattern flag of a `#` constant
  (`setconstpattern` at `compile.c:1428`, read by `constpattern` in
  `fetchconst`, `eval.c:3362`) become "at least one `$`/`%` number or
  pattern `#` constant". The comment of `constpattern` in `parse.h`
  (around line 371-376: "a constant of a resident is decimal") is stale:
  `fetchconst` (`eval.c:3362`) counts a resident constant as a pattern by
  round `tree` Q16; it is corrected with the flag change (task 3.2).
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

Read for the revision with the answers to Q20 and Q21 (2026-12-10): the
two follow-ups on them at the end of the round's entry "#1321/#1325 after
the measurement"; `programs/blitz2/src/parse.h` around line 371-376
(`constpattern`), `eval.c:3350-3368` (`fetchconst`), `compile.c:1420-1430`
(`setconstpattern`); the main spec `compiler/warnings`, requirement "A
whole constant that wraps in a Quick warns", whole; the test
`tests/blitz2/compiler-cli/warn_quickwrap` (`.bas`, `.expect`).

Read for the revision with the answers of 2026-12-10 (Q17, Q18 and the
round rule on the notation): the round's entry "#1321/#1325 after the
measurement" (its follow-ups of 2026-12-09 on Q17 to Q19 and of
2026-12-10, whole); `decisions.md` D-042, D-043 and D-057 (with its
addition), whole; `process.md` and `catalog.md`, whole; the candidates
"2026-12-09 Comparisons, bit operators and arithmetic operators follow
different rules" and "2026-12-10 The notation of a whole constant decides
only its type" of `decision-candidates.md` (the second holds for the round
`first-release`: "In decision-candidates.md (und auch für diese Runde)";
quoted here as a rule of the round, not as a general rule); the count
`tasks/1321-hex-compare-count.md` (whole); the round `tree`'s entries
"type-system-rework: Q14, a `#` constant defined from `$`/`%` literals"
and "type-system-rework: Q16, `#` constants of residents and quickwrap"
(they bear on Q20); the main spec `compiler/warnings`, requirement "A
whole constant that wraps in a Quick warns", and `compiler/expression-types`,
the requirements of #978, #1298, #1302 and #1308. Greps: `grep -n '^## '`
of the round's `decisions.md`, of `decisions.md` and of
`decision-candidates.md`; `grep -rn 'decpattern\|notation\|Q17\|Q18\|1321'`
of `areas/`, `tasks/decisions.md` and the round's `coordinator-decisions.md`
(only D1 and D9 of this change); `grep -rln 'quickwrap'` of the decisions
repository and `grep -n 'quickwrap'` of the round `tree`'s `decisions.md`.

## Goals / Non-Goals

**Goals:**

- #1325: the written whole value on every path the measurement lists
  where a whole value is taken; the Float paths unchanged.
- #1321: the rule of the spec delta, decided in the typing pass (`cls_node`,
  `cv_node`) by one predicate "decimal whole calculation beyond the Long
  range", reused by `p5constresult`, `p5exactconst` and the warning.
- `#1327`: a lone decimal literal beyond the Long range compared with a
  Byte, Word or Long by its written value (D9).
- The round rule on the notation (D11): a calculation with a `$`/`%`
  number is a Long; the ordering comparisons by the constant's typed
  value (Q17, rule A), pinned by tests, no result changed by it.
- The warning `decpattern` (Q18, D10).
- Task 3.6 (D12): a decimal calculation with a point whose exact value is
  whole compared and taken as that whole value; the warnings follow.
- A bug-orig test of #1321 and one of `#1327`, each REPRODUCED before its
  fix and FIXED after it; a fixed test of #1325; warning tests as `warn_constfrac`.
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
whether it is decimal (the round rule on the notation, D11: decimal only
when no number in it is written with `$` or `%` and no `#` constant in it
is a pattern `#` constant, whose definition has at least one `$`/`%`
number or pattern `#` constant, also a mixed one (Q20, option 1); the same
"at least one" predicate replaces the "all patterns" one of
`p5pattern`/`evalconstpat` and sets the pattern flag of a `#` constant, so
`quickwrap`, `decwrap`, `decpattern` and #1321 read one classification) and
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
the value and code of today, with `decpattern` (Q18, D10) and no
`decwrap`; under a Quick destination the node stays whole class, so the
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
destination (Q2), the `$`/`%` controls and the mixed calculations (the
round rule on the notation, D11: `$7FFFFFFF+1`, `#tag+11` and
`$80080000+40` stay Longs; `w<($9000+12)` and `w<($9000-$10000)`, Q17) as
agreement cases; beyond 2^47 (Q5) as compile-error cases. It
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
  `shared/ab3job/ab3args.c` and `tools/tests/test_ab3args.cpp`, spec
  `compiler/warnings`: also by the paused `ab3-mode-g5` (the warning
  `procend`, an ADDED requirement). The warning numbers are bits of a set
  in order: this change takes the next two numbers, `decwrap` (task 3.2)
  and then `decpattern` (task 3.5), each after `CONSTFRAC` and the one
  before it, `W_TYPELAST` moved each time; `procend` takes the number
  after `decpattern` when ab3-mode-g5 is taken up again (it is paused by
  the round's decision "AB3 out of build and tests until it is taken up
  again"). The spec deltas do not touch the same requirement (ab3-mode-g5's
  `compiler/warnings` delta only adds "A numeric Function ended with End
  Statement warns"; it does not modify "Where the type warnings are
  shown").
- `docs/blitz2/deviations.md`: also by `ab3-mode-g5` (the #940 row), other
  rows.

`Point: the order with ab3-mode-g5 for the warning numbers — L1 Unlikely / I4 High / E3 Proven (ab3-mode-g5 paused by a recorded decision; its tasks 4.2/4.3 open) → Plan` (the planning agent's choice: this change first, with both of its warnings, `decwrap` then `decpattern`; revised 2026-12-10 for the second warning).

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

The `$`/`%` controls of the bug-orig test include the ordering
comparisons of Q17's rule A (`a>$90` with a Byte, `w<$9000` with a Word,
`l<$80000000` with a Long): agreement cases, as today.

`Point: #1327 after #1321 in the same functions — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor` (the planning agent's choice).

### D10. The warning `decpattern` (Q18), a task of its own after #1327

A new type warning, `decpattern`, "Decimal constant compared as a bit
pattern" (Q18, the third variant; the name "decpattern (Recommended)"):
given where `=`, `<>` or a `Case` of a Byte, Word or Long takes a decimal
constant as the bit pattern of the width by D-057 (128..255 beside a Byte,
32768..65535 beside a Word, 2147483648..4294967295 beside a Long). The
places that take a constant so exist: `P5F_SIGNEXT` (#978) and
`P5F_SIGNEXTW` (#1298) in `p5encode`, `ELF_SIGNEXT` in `libcall.c`,
`selcasefits`/`p5casebits` for the `Case` (#1302), and the Long equality
and `Case` that keep the low 32 bits of a constant from 2147483648 to
4294967295 (a lone literal today; a calculation after task 3.2; the lone
literal's path after 3.4). The warning is given there when the constant
is decimal by the predicate of D4/D11. Registered as `decwrap` (D5): an
entry after `DECWRAP` in `warnlist.h`, `W_TYPELAST`, the text in
`typewarntext`, `ab3args.c` and its host test; the warning table of
`docs/blitz2/expression-types.md`; tests `warn_decpattern`,
`warn_decpattern_off` (the same executable), `warn_decpattern_werr`, the
editor case `warn-types` (shows none); a check that the test fails with the
warning's call removed. The executables do not change (prev list empty).

It newly warns on existing code: every `w=36864`, `a=200`, `Case 200`
under a Byte `Select` and `l=4294967295` of a source, also where the
author meant the bit pattern. Task 3.5 counts the CD lines it hits before
it is implemented and reports the count to the coordinator; nothing in
the recorded answers makes the count a gate, so the task goes on unless
the coordinator stops it.

Choices of the planning agent within the answer (each a Plan or Monitor
choice, to be recorded by the coordinator):

- A task and commit of its own after 3.4 (task 3.5), not part of #1321's
  fix: it covers the Byte and Word cases of #978/#1298/#1302 too, which
  are not #1321's, and it needs the predicate of 3.2 and the literal path
  of 3.4. `Point: decpattern as a task of its own after 3.4 — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`.
- A whole value written with a point (`w=36864.0`) and a `#` constant
  defined from decimal numbers only (`#k=36864 : w=#k`) count as decimal
  constants (the user's "a decimal constant (literal or calculation)",
  read through the round rule: the notation decides; a `#` constant takes
  the notation of its definition, as for `decwrap`). `Point: decpattern also for a whole value with a point and a decimal # constant — L1 Unlikely / I3 Observable / E2 Reasoned → Plan`.
- A `#` constant of a resident gives no `decpattern` (a resident stores
  only the 32-bit value, not its notation; no warning without a known
  notation). `Point: no decpattern for a resident # constant — L1 Unlikely / I3 Observable / E3 Proven (round tree, Q16: the resident format stores the value only) → Plan`.

### D11. The round rule on the notation; Q17's rule A

The round rule (candidate "2026-12-10 The notation of a whole constant
decides only its type", holding for the round `first-release`) sets:
decimal constants by their value (Byte/Word/Long, beyond the Long range
48.16, exact); `$`/`%` up to $7FFFFFFF positive, $80000000..$FFFFFFFF the
negative Long of the bit pattern; a calculation with a `$`/`%` number a
Long that wraps; a decimal calculation beyond the Long range 48.16. With
Q17's rule A the ordering comparisons compare the constant's typed value,
signed. For `$`/`%` constants and for the mixed calculations this is the
behaviour of today and of the originals: no code changes for them except
the #1321 predicate (D4), which no longer calls a mixed calculation
decimal. The spec delta states the rule as an ADDED requirement ("The
notation of a whole constant decides only its type") so that its cases
are pinned: `NPrint $FFFFFFFF` -1, `a>$90` always false, `w<$9000` always
true, `w<($9000+12)` (36876) always true, `w<($9000-$10000)` the Long
-28672, `l<$80000000` always false, against `l<2147483648` always true
(#1327). Tests: the mixed and pattern calculations in 3.1's bug-orig test
as agreement cases, the lone `$`/`%` ordering controls in 3.3's.

Impact (the count `tasks/1321-hex-compare-count.md`, decisions
repository): ordering comparisons with a `$`/`%` constant: 3 in 1 of 724
CD sources (`FAST21.BB2`), 8 in 2 of 74 corpus tests, all with the
constant inside the operand's signed range, so rule A, B or C give the same
result there; mixed calculations: 17 literal-mix in 6 CD sources (9 are
`$80080000+N` GadTools tags, 1 `$80000000+2000` in an assembler operand),
313 to 566 mixed through `#` constants (22 to 45 sources; by how
`#TAG_USER` resolves), 101 of the known values $80000000 or above. Under
the replaced answer those 101 would have been decimal values beyond the
Long range where the `$` number is read by its written value (48.16, or
the low 32 bits with `decwrap` at their typed parameters); under the round rule they stay Longs without a warning.

What the rule did not settle was answered on 2026-12-10: a `#` constant
from a mixed definition counts as a pattern, and `quickwrap`'s pattern
tracking follows the one classification (Q20, option 1; the requirement
"A whole constant that wraps in a Quick warns" of `compiler/warnings` is
MODIFIED: `#M=$7FFF+1` and `$7FFF+1` are patterns, `fl.q=#M` gives no
`quickwrap`; no value changes); the lone decimal literal beyond the Long
range outside a comparison is #1328, a change of its own right after this
one (Q21).

### D12. Task 3.6: a decimal calculation with a point whose exact value is whole is that whole value

The user's decision of 2026-12-10 (round `first-release`, entry
"decimal-constant-intent: task 3.6 for the values still wrong", after the
follow-up commits b1e2621cf and 199329cef named the values still wrong):
"Ja, als Aufgabe 3.6 planen lassen. Wie würdest du denn die falschen Werte
beheben? Mit der Verwendung von Quick 48.16 statt Float? Die kleineren
Lücken kannst du gleich mit erledigen lassen." The entry records the
approach explained to the user (the coordinator's proposal): "a constant
subtree of decimal numbers whose exact value is whole is classed as a
whole constant, 48.16 beyond the Long range, not Float". It rests on the
follow-ups of the same day ("`36863.5+0.5` ist doch `36864.0`? Also müsste
sich das doch identisch verhalten?"; on "Dann müsste doch decpattern für
alle Konstanten mit Nenner 1 greifen?": "Ja, genau so meine ich das"), on
the entry "#1325: a number with \".0\" is a whole number" of 2026-12-09
("Zu #1325: Ich habe aber auch gesagt, dass eine Zahl mit \".0\" auch als
Ganzzahl betrachtet werden kann.") and on D-057.

The rule (spec deltas): a decimal calculation with a point (literals with
a point or an exponent, decimal whole literals and decimal `#` constants,
no `$`/`%` number, no `Pi`; `+ - * /`, `Mod` and minus signs: the
predicate `exprtyping_decpoint`) whose exact value after the fold (`p5qdec`)
has the denominator 1 and lies from -(2^47-1) to 2^47-1 is the whole
constant of that value:

- beside a Byte, Word or Long value in a comparison and as the `Case` of a
  Byte, Word or Long `Select` (MODIFIED "A constant with a point is read by
  its operands"): D-057 applies as to the lone literal of that value. `=`,
  `<>` and `Case` take the bit pattern of the width (128..255 beside a
  Byte, 32768..65535 beside a Word, 2147483648..4294967295 beside a Long)
  with `decpattern`. A value outside the unsigned range of the width is
  compared exactly (Q16, #1327's rule), and the ordering comparisons are
  exact. The same holds for a lone literal with a point from 2147483648
  up (`l=4294967294.0`), which the main requirement leaves a Float
  comparison today ("whole and fits a Long").
- where a whole value is needed and the value is beyond the Long range (a
  Byte, Word or Long destination or typed parameter, an operand of a shift
  or a bit operator): the low 32 bits of the exact value (of these the low
  16 or 8 bits under a Word or Byte) with `decwrap`, as #1321's whole
  calculations (ADDED "A decimal calculation with a point whose exact value
  is whole keeps its low 32 bits where a whole value is needed"). Inside
  the Long range these places take the exact value already (#1325,
  `#1326`).
- the smaller gaps: a Quick-class calculation with a point beyond the Long
  range that is not whole (`s.l=4294967295.5+0.25`) under a Byte, Word or
  Long destination keeps the value it has today and gives `decwrap`
  (requirement "A decimal constant that wraps to 32 bits warns").

The lone literal of the same value stays the reference for every other
place: arithmetic beside a variable, a Quick or Float destination, a Float
operand, no wanted type, the constant evaluation (`#c=`, `CNIF`, `Dcb`,
`MOVE.l #`, `~E~`) and a value beyond ±(2^47-1) keep today's reading of
the calculation. Whether the user's approach reaches them is open (Q22).
A lone literal with a point or an exponent beyond the Long range outside
a comparison (`r.l=1e10`, `longwrap` by the main spec) is #1328's case and
open as Q23.

The cases the coordinator named for 3.6, with one correction:
`4294967294.5+0.5` is 4294967295, the bit pattern of -1, not of -2. So
`l=4294967294.5+0.5` is false for `l.l=-2` under every rule, also after
3.6. The finding above ("`l=4294967294.5+0.5` 0 ... for `l.l=-2`") is
right, but it is no wrong value. The task tests `l=4294967293.5+0.5`
with `l.l=-2` and `l=4294967294.5+0.5` with `l.l=-1` (both true after the
fix).

The exception that task 3.5's implementation added, "no `decpattern`
beside a Byte or Word for a constant of Float class" (`p5decpat1`; the
finding of the follow-up above; `docs/blitz2/expression-types.md`, the
`decpattern` row), goes: after 3.6 that comparison is no longer in Float.
The delta spec's `decpattern` requirement does not state that exception.
The `decwrap` requirement does ("of Quick class", "one of Float class
gives `longwrap`"), and the delta changes it.

Code places, from the findings of 3.2 to 3.5 (the implementer confirms
them):

- `p5pointwhole`/`p5cmpwhole` (`eval.c`, #1298) make a lone literal with a
  point beside a Byte, Word or Long variable the whole literal before the
  tree is classed. 3.6 does the same for a calculation that
  `exprtyping_decpoint` accepts and whose `p5qdec` value is whole, and lets
  through a value beyond the Long range up to ±(2^47-1), so that
  `cls_bigval`, `cls_bigcmp` and `cls_bigexact` (`exprtyping.c`, #1327) and
  the Long equality decide it as for a whole literal.
- The `Case`: `selcasefits` (`tokens1.c`) reads `p5qdec` already for a
  Byte or Word `Select`. A Long `Select` goes through `exprtyping_bigcase`
  and `p5caseq`.
- `p5decpat1` loses its Float-class exclusion. `p5decwhole` and
  `p5decpoint` read such calculations already.
- The whole consumers beyond the Long range: the decimal-calculation state
  of `dc_of`, `dc_q48` and `dc_root`, and `cls_node`/`cv_node`
  (`exprtyping.c`), for a calculation with a point whose value is whole,
  so that `p5constresult`, `p5constconv`, `p5encode` and `p5binpre`
  (`eval.c`) take the low 32 bits and `p5typewarn`/`p5decimal`
  (`exprtyping_decimal`) give `decwrap`. For one that is not whole and of
  Quick class, only the warning.

Choices of the planning agent (Plan and Monitor; the coordinator records
them):

- Rule 4 asks for an issue and a bug-orig test. The fix changes results
  that the originals give: `w=36864.0+0` is a Float comparison there (0
  for `w.w=-28672`, expected from their Float path; measured by the task).
  So it is an original bug of the kind of #1298, whose fix covered only
  the lone literal. The plan: the coordinator opens one issue (task 1.8;
  `#1334` stands for its number until the coordinator writes it in) for a decimal calculation with a
  point whose exact value is whole and that is not read as that value. A
  new bug-orig test comes out REPRODUCED first, then `fixed-orig`. The
  coordinator's brief said to extend `const-point-whole-value` or the
  #1321 test "as fits". Those tests are FIXED, so a new case in them
  cannot come out REPRODUCED before the fix. The Long cases with a
  literal from 8388608 up are refused by the originals ("Numeric Over
  Flow"), so they go into a child file of the test, as in 3.3.
  `Point: one new issue and a bug-orig test of its own for 3.6, not cases in the FIXED tests — L2 Possible / I2 Medium / E2 Reasoned → Plan`.
- The non-whole gap (`s.l=4294967295.5+0.25`) only adds a warning and
  can be split from the fix, so it gets a commit of its own after it, as
  the follow-up commit 199329cef, without a `Fixes` line (CLAUDE.md,
  "Git": one topic per commit).
  `Point: the warning for a non-whole calculation in a commit of its own — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`.
- The correction of `l=4294967294.5+0.5` above.
  `Point: test l=4294967293.5+0.5 with l=-2 and l=4294967294.5+0.5 with l=-1 — L1 Unlikely / I1 Low / E3 Proven (the sum) → Monitor`.
- Before the fix, the task counts the sources whose results change (as
  3.3): a scratch build and the prev run against main. A CD source stops
  the task with a report, as the brief says.
  `Point: a CD source changes with 3.6 — L1 Unlikely / I3 Observable / E1 Assumption (not counted) → Plan` (the count is the task's first step; a hit goes to the user).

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
- [`decpattern` newly warns on existing code that writes the word or byte
  in decimal (`w=36864`, `Case 200`)] → the user chose the warning (Q18);
  task 3.5 counts the CD lines first and reports them; it can be disabled
  as every type warning; the executable does not change.
- [The one classification (Q20) drops `quickwrap` for a mixed constant
  from 32768 to 65535 under a Quick (`fl.q=$7FFF+1`, `fl.q=#M`), where a
  decimal intent may have been meant] → the user chose it ("Hmmm, also
  ich tendiere zu Option 1."); the value is the same; `decwrap` and
  `decpattern` follow the same rule; task 3.2 changes `warn_quickwrap`.
- [A literal and a calculation differ outside a comparison:
  `NPrint l+2147483648` is the bit pattern, `NPrint l+(2147483647+1)` the
  exact value] → named in "Not in scope" of the proposal; #1328, a change
  of its own right after this one (Q21).
- [Task 3.6 makes a calculation with a point and the lone literal of the
  same value differ where the whole reading does not reach (`l/(2.0*1)`
  against `l/2.0` would differ if 3.6 read the calculation as whole in
  arithmetic)] → D12 keeps the lone literal's reading outside comparisons
  and whole consumers; Q22 asks the user whether the reach is wider.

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
came up when D-057 was folded in; they are answered (Q19 2026-12-09, Q17
and Q18 2026-12-10, with the round rule on the notation). Q20 and Q21
came up when the round rule was folded in; they are answered (2026-12-10:
Q20 option 1, Q21 a change of its own, #1328). Q22 and Q23 came up when
task 3.6 was planned (D12); they are open, for the user. The spec deltas follow the
answers. The earlier answers that later ones
changed are listed at the end ("Changed earlier answers").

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

*Answered* 2026-12-10 (round `first-release`, entry "#1321/#1325 after the measurement", follow-ups of 2026-12-09 and 2026-12-10). History: first "Q17: Option 2 ... wir sollten aber auf z.B. `w < ($9000 + 12)` prüfen. Bleibt das dann bei einem Unsigned-Vergleich?" (2026-12-09); then "Ahhh ... fuck, ich habe mich in die Irre führen lassen. Ich hatte deie Antworten so gelesen, dass `w<$9000` als Unsigned-Vergleich implementiert ist, weil $9000 als Bit-Muster gilt und deshalb für w>=$9000 das Ergebnis `false` liefern würde." (option 2 rested on a misreading; open again); then "B, aber vorher die CD-Programme zählen. Bitte prüfe auch, wie oft z.B. so etwas wie `$8000 + 12` vorkommt - also eine Kombination aus Hex- und Dezimal-Zahl, bzw. `$8000 | 12` oder `$8000 OR 12`." (B leaning; the count `tasks/1321-hex-compare-count.md`: B changes no CD result); then "Ich verstehe deine Beispiele nicht. $FFFFFFFF ist ganz klar eine ganzzahlige Konstante. Diese passt offensichtlich in ein Long. Warum sollte NPrint diese dann als ... Quick 48.16 oder Float ausgeben? Bei `NPrint 2147483647+1` erwarte ich in der Tat das exakte Ergebnis. Die Hex-Repräsentation sollte also schon anders behandelt werden als die dezimale Darstellung, aber nur Einfluss haben auf den Typen." and, on the coordinator's restatement (rule A with the typing view), "Ja, genau so meine ich das". Rule A (for a Long the results of option (a), `l<$80000000` false; for a Byte and a Word the constant is its positive value, `w<$9000` true, not the word's bit pattern): the comparisons by D-057, the ordering comparisons by the constant's typed value, signed; no unsigned comparison. `b>$90` always false, `w<$9000` always true, `w<($9000+12)` (36876) always true, `w<($9000-$10000)` is `w<-28672`, `l<$80000000` always false (as today), `l<2147483648` always true (#1327). The spec delta states it in the ADDED requirement "The notation of a whole constant decides only its type" (D11); the cases `w<($9000+12)` and `w<($9000-$10000)` the user asked for are scenarios and test cases (tasks 3.1, 3.3).

**Q18. `decwrap` for a calculation taken as a bit pattern in `=`, `<>` or `Case`** (`l=2147483647+1`, `Case 2147483647+1` beside a Long). Q1/Q8 gave the warning where a whole value is needed and the low 32 bits are kept; D-057 says such a constant "is the value it stands for", not that it wraps, and a lone literal (`l=4294967295`) gives no warning. Two recorded answers for nearby cases bear on it: process step 2, the user's.
(a) No warning: the constant is the Long it stands for (D-057), as the lone literal — recommended (the warnings spec delta lists no equality among the places of `decwrap`).
(b) `decwrap`, as every other place where a decimal calculation keeps its low 32 bits.
`Point: (a) the user wants every 32-bit cut of a decimal calculation shown — L2 Possible / I3 Observable (the compiler's messages) / E2 Reasoned → Decide`. The spec delta leaves it open in the requirement of #1321 and does not change the warnings delta until it is answered.

*Answered* 2026-12-09/2026-12-10 (round `first-release`, entry "#1321/#1325 after the measurement"): first "Ich bin eigentlich für decwrap (Option 2) - nicht, weil wir an Genauigkeit verlieren, sondern weil l und die geschriebene Konstante unterschiedlich angezeigt werden. Was pricht denn für Option 1?"; then, on a third variant: "Q18: Ja, guter Vorschlag, dritte Variante"; the name: "decpattern (Recommended)". The third variant: a decimal constant (literal or calculation) that `=`, `<>` or a `Case` reads as a bit pattern gives a warning of its own, `decpattern`, "Decimal constant compared as a bit pattern" (`w=36864`, `l=4294967295`, `l=2147483647+1`); a `$`/`%` constant gives none (`w=$9000`, `#tag+11`). Neither (a) nor (b): `decwrap` is not given there. D10, the warnings delta, task 3.5.

**Q19. A comparison of two constants in a constant evaluation** (`CNIF 2147483647+1=-2147483648`). The requirement "A constant evaluation keeps its values and errors" says a comparison there compares the exact value (false). D-057 speaks of "a whole value (Byte, Word, Long)" compared with a constant; read as a variable's width, it does not reach two constants, but by the variable-form rule a whole constant has its smallest type (-2147483648 a Long), which would make it the bit pattern (true). Unclear whether D-057 fits: process step 2, the user's.
(a) Exact (D-057 is about a Byte, Word or Long value, not two constants) — recommended (the delta as written; no CD source has such a comparison: measurement part C).
(b) As D-057 with the smaller-typed constant as the whole value.
`Point: (a) the user reads D-057 for constants too — L1 Unlikely / I3 Observable / E2 Reasoned → Plan`; shown as step 2 because the fit of D-057 is unclear.

*Answered* 2026-12-09 (round `first-release`, entry "#1321/#1325 after the measurement", follow-up on Q17-Q19): "Exact (Recommended)". Option (a): `CNIF 2147483647+1=-2147483648` is false; the delta as written.

**Q15. The lone literal as an issue of its own** (D9). Rule 4 ("one issue
per bug"): the lone literal beside a Byte, Word or Long is a behaviour of
its own (not a calculation, #1321's title; another reading in `cls_big`
than #1318's Quick case), so it gets an issue (`#1327`, opened by the
coordinator, D-048), a bug-orig test and a fix commit of its own (tasks
1.4, 3.3, 3.4).
`Point: the coordinator would rather amend #1321 than open an issue — L2 Possible / I2 Medium (tasks 3.3/3.4 merge into 3.1/3.2) / E2 Reasoned → Plan` (the planning agent's choice).

**Q20. A `#` constant from a mixed definition, and `quickwrap`, under the
round rule on the notation.** The round rule: "A calculation with at least
one `$`/`%` number is a Long and wraps" (its example `#tag+11`, with
`#tag=$80080000`, settles a pattern `#` constant inside a calculation). It
does not settle (a) a `#` constant whose definition mixes `$`/`%` and
decimal numbers (`#x=$8000+12`, `#GA_Dummy=#TAG_USER+$30000` with the
decimal `#TAG_USER=(1LSL31)` of the CD's `TAGITEM.BB2`): is it a `$`/`%`
number in a later calculation (`q<#x*100000`)?; (b) whether `quickwrap`
follows the rule: the main spec `compiler/warnings` ("A `#` constant whose
value comes only from `$` and `%` constants (and such `#` constants) SHALL
count as a pattern, any other `#` constant as decimal"; scenario
`#M=$7FFF+1 : fl=#M` gives `quickwrap`) rests on the round `tree`'s answer
to Q14 of type-system-rework (2026-11-29, "Zu Frage 14: Ich tendiere zu
(b)", a `#` constant from `$`/`%` literals only counts as a pattern),
given for `quickwrap`. The round's record of 2026-12-10 says "The warnings
(`decwrap`, `decpattern`, `quickwrap`) are triggered by the notation",
which points to one classification but does not say how a mixed one counts
for `quickwrap`. A recorded answer for another case bears on it, and the
fit of the round rule is unclear: process step 2, the user's.
(a) One classification, by the round rule: a calculation, or a `#`
constant whose definition has at least one `$`/`%` number, is `$`/`%`
class everywhere: a Long for #1321, no `decwrap`/`decpattern`, and a
pattern for `quickwrap` (`#M=$7FFF+1 : fl.q=#M` and `fl.q=$7FFF+1` no
longer warn; values from 32768 to 65535 of a mixed calculation under a
Quick lose the warning; the main spec scenario "`#` constants" changes;
`p5pattern`/`evalconstpat` become "any `$`/`%`") — recommended: one
predicate in the code and in the texts, and the record's "triggered by the
notation".
(b) #1321, `decwrap` and `decpattern` by the round rule (a mixed `#`
constant `$`/`%` class); `quickwrap` unchanged (mixed = decimal there):
two predicates in the code; no warning changes.
(c) A `#` constant from a mixed definition counts as decimal everywhere
(the Q14 rule of round `tree` for every warning and for #1321), a mixed
calculation written out is a Long: `q<#x*100000` 48.16 but
`q<($8000+12)*100000` a Long.
No executable changes under (a) or (b) (warnings only, and #1321 decides
only beyond the Long range); (c) changes the value of a calculation with
a mixed `#` constant beyond the Long range (not counted; the count of
`tasks/1321-hex-compare-count.md` resolves `#` constants by their
`quickwrap` kind).
`Point: (a) the user keeps quickwrap's earlier rule for mixed definitions — L2 Possible / I3 Observable (the compiler's messages) / E2 Reasoned (no count of mixed # definitions; quickwrap's thresholds measured in the main spec) → Decide`. A short count would raise the evidence: the `#` constants of the CD whose definition mixes `$`/`%` and decimal numbers, and the places where they reach a Quick with a value from 32768 to 65535 (the text count's `an.py` can give it). Task 3.2 waits for the answer; the spec deltas name Q20 where it bears.

*Answered* 2026-12-10 (round `first-release`, entry "#1321/#1325 after the measurement", follow-ups on Q20). The user first asked: "Sind Konstanten nicht effektiv immer Ganzzahlig - also maximal ein Long?" (answered: a `#` constant holds a whole Long, so Q20 decides only which warnings are given, not a value); after the coordinator's explanation of the pattern flag of a `#` constant (`setconstpattern`/`constpattern`, `compile.c:1428`, `eval.c:3362`; a mixed definition sets it false today): "Hmmm, also ich tendiere zu Option 1." — the user's leaning, recorded by the coordinator as the answer. Option (a): a `#` constant whose definition has at least one `$`/`%` number (or pattern `#` constant), also a mixed one, counts as a pattern, and this one classification also governs `quickwrap` (`fl.q=#M` with `#M=$7FFF+1` no longer warns, nor `fl.q=$7FFF+1`); values unchanged. Folded in: the spec delta `compiler/warnings` MODIFIES "A whole constant that wraps in a Quick warns" (its scenario "`#` constants" changes, a scenario "A mixed calculation is a pattern" is added) and names the rule in `decwrap` and `decpattern`; `compiler/expression-types` states it in "The notation of a whole constant decides only its type" and #1321's requirement, with the scenario "A `#` constant from a mixed definition"; D4, task 3.1 (a mixed `#` constant case) and task 3.2 (the flag by "at least one", the `parse.h` comment, `warn_quickwrap`). It replaces round `tree` Q14 for mixed definitions ("Changed earlier answers").

**Q21. A lone decimal literal beyond the Long range outside a comparison,
under the round rule.** The round rule: "A decimal constant takes the type
of its value (Byte, Word, Long; beyond the Long range a 48.16 constant
with its exact value)". This change keeps such a literal outside a
comparison as the Long of its bit pattern ("Not in scope" of the proposal,
the planning agent's scope; requirement "A whole literal that does not fit
a Long is refused", #1248: `r.l=4294967295` -1, `r.l=4294967296` "Numeric
Over Flow"). The two contradict each other for `NPrint 2147483648`
(-2147483648 today; 2147483648 by the round rule), `NPrint l+2147483648`,
`#k=2147483648` and `r.l=4294967295` (today silent; by the round rule and
Q1/Q9 the low 32 bits with `decwrap`). Named, not resolved (rule 2).
(a) Out of this change: a change or issue of its own right after it
(#1248's requirement, the count of `r.l=4294967295`-like lines, which
would newly warn with `decwrap`, and the `#` constant definitions) —
recommended: it changes another requirement and newly warns on common
code, and this change's tests and prev lists do not cover it.
(b) Into this change: the lone literal outside a comparison by the rules of
#1321 (48.16 where no whole value is needed, the low 32 bits with
`decwrap` where it is; whether a literal beyond 4294967295 at a whole
consumer keeps the low 32 bits or stays "Numeric Over Flow" would be a
question of its own); new tasks, a count before the fix,
requirement #1248 modified.
`Point: (a) the user wants the round rule applied in this change — L2 Possible / I3 Observable (until the follow-up `NPrint 2147483648` prints -2147483648 against the round rule) / E2 Reasoned → Decide`. Not counted yet: the CD lines with a lone decimal literal from 2147483648 up outside a comparison (a text count as `tasks/1321-hex-compare-count.md`) would raise the evidence.

*Answered* 2026-12-10 (round `first-release`, entry "#1321/#1325 after the measurement", follow-up on Q21): "Own change after this (Recommended)". Option (a): not in this change; issue #1328, a change of its own right after this one (counted on the CD first). The contradiction named above stays in the code until #1328 is done; it is no longer open for this change (proposal, "Not in scope"; the requirement "The notation of a whole constant decides only its type" names #1328).

**Q22. How far task 3.6's whole reading reaches.** *Answered 2026-12-10: "Comparisons and whole uses (Recommended)" — option (a).* The recorded approach
(entry "decimal-constant-intent: task 3.6 for the values still wrong") is
"a constant subtree of decimal numbers whose exact value is whole is
classed as a whole constant, 48.16 beyond the Long range, not Float". The
coordinator's brief adds "then all whole-constant rules apply" and
"'Numeric Over Flow' beyond ±(2^47-1)". All the cases named for 3.6 are
comparisons, `Case`, whole destinations and a shift. Taken word for word,
the approach also reaches places where the main spec reads a constant
with a point as never whole. Requirement "A constant with a point is read
by its operands": "Everywhere else (arithmetic, assignments, a Quick or
Float operand, a constant that is not whole) a constant with a point SHALL
never be whole". Its scenario: `x.l=w+36864.0` keeps the constant's value.
The proposal's "Not in scope" also has "A whole value with a point in
every operation (`l+16777217.0`, ...): the general case left out by
word-const-compare". A recorded answer for another case bears on this:
"A whole value with a point in comparisons; the Bit* fixes" (2026-12-09,
round `first-release`, scope word-const-compare, the lone literal): on
"reach: comparisons only, or every operation with a whole operand",
"Option 1, ABER: `>`, bzw, `<` ist ja nicht sinnvoll bei z.B. einem
Vergleich Word vs `36864.0`?"; recorded rule "only comparisons (beside a
Byte, Word or Long value); the general case is noted as an issue of its
own". The question is the user's (process step 2: an answer for another
case, and unclear whether the new entry covers these places).
(a) The reach of D12: comparisons beside a Byte, Word or Long, the `Case`
of such a `Select`, and the whole consumers beyond the Long range (Byte,
Word or Long destinations and typed parameters, shift and bit operands).
Everywhere else the calculation is read as the lone literal of its value
(`X.0`): arithmetic beside a variable (`NPrint l/(2.0*1)` with `l.l=3`
prints 1.5, as `NPrint l/2.0`), a Quick destination (`q.q=100000.0*1`
saturates, as `q.q=100000.0`, requirement "A constant with a point under a
Quick destination saturates beyond the Quick range"), no wanted type, the
constant evaluation (requirement "A constant evaluation keeps its values
and errors", unchanged), and a value beyond ±(2^47-1) (a Float reading, no
new "Numeric Over Flow": `w=1e15*1` compiles, as `w=1e15`). Recommended:
it follows the user's "identisch verhalten" (the calculation behaves as
the literal of its value) and the recorded reach for the literal.
(b) Every whole-constant rule wherever the calculation stands, as the
brief's wording: `NPrint l/(2.0*1)` prints 1 (a whole division, while
`NPrint l/2.0` prints 1.5), `q.q=100000.0*1` wraps to -31072
(requirement "The conversion of a whole value to a Quick wraps") while
`q.q=100000.0` saturates, `NPrint 1e15*1` and `w=1e15*1` are refused with
"Numeric Over Flow" while `NPrint 1e15` prints. The main requirement's
"Everywhere else" sentence and more scenarios change, and more results
change (not counted).
`Point: (a) the user wants the whole reading everywhere (b) — L2 Possible / I3 Observable (NPrint l/(2.0*1) 1.5 under (a), 1 under (b); q.q=100000.0*1 saturated or wrapped) / E2 Reasoned (from the main spec's requirements; not measured) → Decide`.
A short measurement would raise the evidence: the two lines
`NPrint l/(2.0*1)` and `q.q=100000.0*1` on today's build. The spec
deltas are written with (a)'s reach, which leaves those places as the
main spec states them. Under (b) the change is updated before 3.6
starts.

**Q23. `longwrap` or `decwrap` for a constant with a point written in
decimal.** *Answered 2026-12-10: "decwrap only for 3.6's cases (Recommended)" — option (a).* The coordinator's brief for 3.6: "`decwrap` instead of
`longwrap` where the value is written in decimal (`s.l=4294967296.0*1`,
the existing `warn_longwrap` case `r=1e5*1e5`), `longwrap` only for a
value that is a Float at run time — if the specs (`compiler/warnings`
longwrap requirement) say otherwise, write it as an open question for the
user instead." The main spec says otherwise. Requirement "A Float
conversion that wraps warns": "A conversion of a Float to a Long that the
compiler can tell at compile time wraps beyond the Long range SHALL give
the warning `longwrap` ...; a conversion known only at run time SHALL NOT
warn". Its scenario `r.l=1e10` gives `longwrap`, and `1e10` is written in
decimal. So `longwrap` is a warning for constants. "Only for a value that
is a Float at run time" contradicts the requirement's own last sentence
(rule 2: named, not resolved). The cases: `tests/blitz2/compiler-cli/warn_longwrap.bas`
lines 15 to 18 (`r.l=1e10`, `r=1e5*1e5`, `r=-3e9`, `wlw_pl{1e10}`), and a
calculation with a point beyond the Long range that is not whole and of
Float class (`s.l=4294967296.5*1`).
(a) `decwrap` for a calculation with a point whose exact value is whole
(D12: `r=1e5*1e5`, `s.l=4294967296.0*1`, `t.l=(4294967295.5+0.5) LSR 1`)
and for the non-whole Quick-class gap (`s.l=4294967295.5+0.25`). A lone
literal with a point or an exponent (`r.l=1e10`, `r=-3e9`, `wlw_pl{1e10}`)
keeps `longwrap`: it is #1328's case (a lone decimal literal beyond the
Long range outside a comparison, Q21: "Own change after this
(Recommended)"). A non-whole calculation of Float class keeps `longwrap`:
it is a Float conversion. The main requirement stays as it is.
Recommended: it changes only what D12 reclasses, and #1328 decides the
lone literal.
(b) `decwrap` for every constant written in decimal, also the lone
`r.l=1e10` and the non-whole Float-class calculation. The main
requirement is MODIFIED (its scenario `r.l=1e10` changes), and `longwrap`
is left with constants that contain `Pi`. That reaches #1328's case before #1328.
`Point: (a) the user wants decwrap for every decimally written constant (b) — L2 Possible / I3 Observable (the compiler's messages: r.l=1e10 longwrap or decwrap) / E3 Proven (main spec, requirement "A Float conversion that wraps warns", scenario r.l=1e10; warn_longwrap.expect lines 15-18) → Decide`.
Task 3.6 plans (a) for the cases both options share (`r=1e5*1e5`,
`s.l=4294967296.0*1`). Under (b) the change is updated before 3.6 starts.

## Changed earlier answers

Later answers that replace earlier ones for the same case (no
contradiction; process step 1):

- "Pattern only if all $/% (Recommended)" (2026-12-09, entry "#1321/#1325
  after the measurement"; mixed decimal and `$`/`%`: a calculation is a
  bit pattern only when every number in it is `$` or `%`) — replaced by
  the round rule on the notation (2026-12-10, "Ja, genau so meine ich
  das"; "In decision-candidates.md (und auch für diese Runde)"): a
  calculation with at least one `$`/`%` number is a Long and wraps (option
  (b), `#tag+11`). Changed: the spec scenario "A mixed calculation is
  decimal" (`q<$7FFFFFFF+1` true) is now "A mixed calculation is a Long"
  (false, as today and in the originals); D4's predicate; task 3.1's mixed
  case (from a changed cell to an agreement case).
- Q17 "Option 2" (2026-12-09, a `$`/`%` constant in an ordering comparison
  its unsigned value, `l<$80000000` true) — rested on a misreading (the
  user, 2026-12-10); then "B" as a leaning, before the count — replaced by
  rule A ("Ja, genau so meine ich das"): the typed value, signed;
  `l<$80000000` stays false.
- Q18: the options (a) no warning and (b) `decwrap` — replaced by the third
  variant, `decpattern` ("Q18: Ja, guter Vorschlag, dritte Variante",
  "decpattern (Recommended)").
- Round `tree`, entry "type-system-rework: Q14, a `#` constant defined
  from `$`/`%` literals" (2026-11-29, scope the warning `quickwrap`): "Zu
  Frage 14: Ich tendiere zu (b)" — a `#` constant counts as a pattern only
  when its value comes only from `$`/`%` literals (and pattern `#`
  constants), so a mixed one (`#M=$7FFF+1`) is decimal — replaced for
  mixed definitions by Q20 (2026-12-10, "Hmmm, also ich tendiere zu
  Option 1."): a `#` constant whose definition has at least one `$`/`%`
  number is a pattern, for `quickwrap` too. Changed: the main spec
  requirement "A whole constant that wraps in a Quick warns" (MODIFIED;
  scenario "`#` constants": `fl=#M` no longer warns), `warn_quickwrap`
  (`fl=$7FFF+1`, `fl=#wqw_m`), the comment of `constpattern` in
  `parse.h`, task 3.2. A `#` constant from `$`/`%` only stays a pattern;
  the future part of that entry (`#` constants like C's `#define`) is
  untouched. Q16 of round `tree` (resident constants are patterns) stays.
- The main spec's "of `$` or `%` patterns only" for a written-out
  calculation under `quickwrap` (requirement "A whole constant that wraps
  in a Quick warns", change type-system-rework; `fl=$7FFF+1` warns) —
  changed by the same answer (Q20, one classification): a mixed
  calculation is a pattern there too (`fl.q=$7FFF+1` no longer warns). A
  spec text, not a quoted answer of the user; listed because the earlier
  "Pattern only if all $/% (Recommended)" for #1321 said "as `quickwrap`".
- Q9's "Case of a Long Select compares exactly" and Q8's exact equality —
  changed by D-057 (2026-12-09; listed at Q9 and Q14 above).

## Findings of the implementation

Task 2.1/2.2 (#1325):

- Before the fix the new test fails on the port in every case of the
  literal rows but the Float controls, with the measurement's values
  (`#c1` 16777218, `#c4` 100000000, `l.l=2147483647.0` -2147483648,
  `w.w=100000001.0` -7936, `Case 16777217.0` taken for 16777218, not
  16777217, ...); `#c=2147483646.0`, `#c=2147483647.0`, `Dcb.l
  1,2147483647.0`, `MOVE.l #2147483647.0,d0` and `~2147483647.0~` stop
  the compile with "Numeric Over Flow"; with runtime error checking and
  overflow checking `l.l=`, `w.w=`, `b.b=` of a literal stop with
  "OverFlow Error". Not in the measurement: `#c=-2147483649.0` was taken
  as -2147483648 (its Float is -2^31); by the written value it is beyond
  the Long range and now "Numeric Over Flow", as the requirement says.
- One helper, `p5pointlit` (`eval.c`), read by `p5constresult`,
  `p5litconv`, `p5encode` (a Byte, Word or Long E, not the operand of a
  bit operator: the spec's list of places does not name it) and the
  `Case` constant `p5caseq` (`selcasefits` now takes `Case
  2147483647.0` of a Long `Select` as the Long constant). The warning
  `longwrap` reads it too: `m.l=2147483647.0` no longer warns "Float
  beyond the Long range wraps" (it does not wrap). `p5exactconst` and
  `p5constapply` are unchanged: beside a whole variable `p5pointwhole`
  (#1298) has made the literal whole before, beside a Quick the 48.16
  value is the written one already, so the type they choose from
  `p5qval` gives the same comparison.
- A `#` constant defined with a point (`#p1=16777217.0`) is now the Long
  16777217 and behaves as the whole constant: under a Word or Byte with
  overflow checking the run-time conversion stops with "OverFlow Error",
  as `w.w=16777217` does, while the lone literal `w.w=16777217.0` is
  folded to its low bits without a conversion (task 2.2's "no run-time
  `EXA_OVF` conversion"). The test pins both.

Task 2.3 (#1326):

- Before the fix the test `const-point-fold-word` fails in every Word and
  Byte case (`w.w=16777217.0+0` 2, `w.w=100000001.0+0` -7936,
  `b.b=33554435.0-0` 4, ...; with overflow checking "OverFlow Error").
  `p5constconv` now takes a Float-class fold whose exact value
  (`p5qdec`) is whole and fits a Long as that value's low bits under a
  Word or Byte (`p5encode`); a fold whose exact value is not whole keeps
  the Float's run-time conversion (not in the issue). The Long
  destination was right already.

Task 3.1 (#1321, the bug-orig test):

- `compiler-decimal-calc-beyond-long` has three deviation tables: the
  originals' (`compiler=orig195`, `compiler=orig210`, the same values) and
  the port's before the fix (`compiler=port`). The port differs from the
  originals under a Float destination, beside a Float and in
  `r.l=q*(2147483647+1)` (measurement part A): there the originals
  compute in Float (the expected value) and the port took the wrapped
  Long, so the port's cells cannot be judged by the originals'
  deviations. The `compiler=port` table goes with the fix (task 3.2).
- The CD's lmullib gives 1603272705 for `196608*30000` (#199) in the
  originals' cells (`MOVE.l #196608*30000`, `NPrint 196608*30000`):
  declared in their tables; the port folds it in C (1603272704).
- The expected Floats of the checks are written as products of Floats
  (`32768.0*65536.0`): the originals refuse a literal with a point from
  8388608 on ("Numeric Over Flow"), and a whole literal beyond the Long
  range is refused there too (#1248).
- `ctest --preset bug-orig -R decimal_calc_beyond_long`: 15 cases
  REPRODUCED; `ctest --preset originals -R decimal_calc_beyond_long`:
  passed (the originals' cells show their deviations).

Task 3.2 (#1321, the fix):

- The walk (`dc_of`, `exprtyping.c`) keeps the state of a subtree as a
  calculation of whole constants in its nodes (`dst`, `dval`, like
  `isc`): none, with a pattern, a decimal literal, a decimal calculation
  inside the Long range, with a part beyond it, with a part beyond
  ±(2^47-1). It goes down the left operands in a loop and recurses on the
  right ones only; `expr-limits` and `expr-stack` pass.
- The values: `cv_node` carries the exact value of a decimal literal and
  of a decimal calculation beside the wrapped one (`struct cv`, `x`,
  `xk`); an operation of decimal whole constants computes with the exact
  values (`dc_op`), so its low bits are the Long arithmetic's but for `/`
  and `Mod`, and a comparison, a Quick-class or Float-class operation
  takes the exact value. The value of a whole-class subtree for its
  consumer stays the low 32 bits (`cls_val` drops the exact value). A lone
  literal keeps its Long (`xk` 1 is not read by a comparison: #1328).
- The classes: the operator above such a calculation (not itself a
  calculation of whole constants) tells it `CS_Q48` where it is 48.16
  (`dc_q48`), the root by `dc_root` (no wanted type, a Float, a Case by the
  `Select`'s width, `evalcasew` set by `docase`); the calculation is then
  `CK_Q` and `decq`, and `cv_node` gives its exact whole value (not the
  48.16 operations', which would keep a quotient's fraction). The
  whole-division exceptions C1 and C3 keep their fraction, now of the
  exact operands (`f.f=65536*65536/2` 2147483648). Under a Quick
  destination an operand beside a whole value stays whole (its low 32
  bits do not change the value modulo 65536), without `decwrap`.
- `p5exactconst` takes the 48.16 pair for a Quick-class constant beyond
  the Long range beside a Byte, Word or Long too.
- `decwrap` and "Numeric Over Flow" come from `exprtyping_decimal`
  (`p5decimal`, called by `p5typewarn` and for an operand of the inline
  assembler in `p5end`). An operand of the inline assembler is evaluated
  in `asmfixer` at the end of a pass, and with "Make Smallest Code" not in
  the first pass, where the type warnings are reported: `asmfixer` now
  reports them the first time it runs (`typewarnasmstart`) at the
  operand's line, so `MOVE.l #196608*30000,d0` warns (printed after the
  warnings of the lines). This also lets `constfrac` of such an operand
  show; no test has one.
- The one classification of Q20: `evalconstpat` is "at least one pattern"
  (`litpat`), `p5pattern` likewise; the tree's constants carry the
  notation (`exprtyping_node.pattern`, from `p5cpattern`).
- In the editor path (the port's cells of the BASIC test model) the type
  warnings are not shown, so `compile.warnings` of `const-eval` cannot
  show `decwrap`; it is tested by `compiler-cli` `warn_decwrap` (the
  `#` constant, `CNIF`, the inline assembler among its places).
- `const-eval` `#m3=196608*30000/1000` is 5898240 now (the exact
  quotient; before 1603272, the quotient of the wrapped product), not
  named in the task: a value the rule changes in a test the task names.
- The matrix model (`tools/lib/exprmatrix/model.c`) follows the same rule
  (`dc_of`, `dc_q48`, `tsr_rootsib`, the exact values in `struct tv`); the
  regenerated tests move `df`/`pf` `100000 * 100000` from the #1235
  deviations to the agreement cells (1E10, the originals' value) and
  `print` `100000 * 100000` from the base cells to the #1235 cells
  (1E+10, the originals 1410065408); `dw`, `db`, `dl`, `pw`, `pl`, `dq`,
  `pq` keep their values. The AB3 copies under `tests/ab3/model/exprmatrix`
  are written by the same generator and committed with it (not run, AB3
  suspended).

Task 3.3 (#1327, the bug-orig test):

- `compiler-whole-cmp-beyond-long` has the three deviation tables
  `compiler=orig195`, `compiler=orig210` and `compiler=port`: the port
  compares as the originals (the Long of the low 32 bits) but refuses a
  literal beyond 4294967295 ("Numeric Over Flow"), so those cases are a
  child (`compiler-whole-cmp-beyond-long.test/beyond-2e32.bas`, started by
  the case `beyond_2e32` with `!RunProgram`): the port does not compile
  it (`data.beyond-2e32.bas`, the case finds no program), the originals
  print 0, -1, 0, 1 (the literal wraps to 0). The `compiler=port` table
  goes with the fix (task 3.4).
- Measured on the port before the fix, as the originals: `w=4294967295`
  -1 and `w<>4294967295` 0 for `w.w=-1`, `a=4294967295` -1 for `a.b=-1`,
  `Case 4294967295` of a Word `Select` taken for `w=-1`,
  `l=-2147483649` -1 for `l.l=2147483647`. The agreement cases
  (`long_pattern`, `controls`) pass in every cell.
- `ctest --preset bug-orig -R whole_cmp_beyond_long`: 7 cases REPRODUCED;
  `ctest --preset originals -R whole_cmp_beyond_long`: passed.
- The count before the fix (a scratch build with the fix of task 3.4,
  prev = a5b6e4d70, `ctest --preset all -R
  'prev|corpus|compiler_|site_examples'`, 1198 tests): no CD source
  changes (`corpus_cd_prev` passed), and of the project's tests only
  `compiler-quick-cmp-whole-const` (the case `long_bit_pattern`, 31332 ->
  31380 bytes) and the new test with its child (17968 -> 18532 bytes; the
  child compiles); no source of `tests/blitz2` has such a comparison.

Task 3.4 (#1327, the fix):

- `cls_bigval` reads a decimal whole literal beyond the Long range (also
  under minus signs, the parity of each run of them) by its written value
  (`q`); `cls_bigcmp` makes it 48.16 (`CK_Q`, the literal told
  `CS_Q48`) as an operand of a comparison whose other operand is a Byte,
  Word or Long value that is no constant: always in an ordering
  comparison, in `=` and `<>` where it is outside the unsigned range of
  the other operand's width (`cls_bigexact`). A constant on the other side
  keeps today's reading (two constants: #1328's and Q19's case, not
  changed here). The `Case` of a Byte, Word or Long `Select`:
  `exprtyping_bigcase` classes such a literal root 48.16 and gives
  `p5end` its written value for `p5caseq`, so `selcasefits` does not take
  it back into the `Select`'s type and the exact comparison never matches.
  The reader's refusal of a literal from 2^32 (`p5wideok`) lets it through
  because it is classed Quick with its written value, as beside a Quick
  (#1250). `p5exactconst` needed no change: the classed literal is
  `ET_QUICK` and beyond the Long range, so it gives the 48.16 pair (the
  rule #1321 added).
- A literal from -2147483648 to 2147483647 written under a minus sign
  (`-2147483648`) is inside the Long range and keeps its reading.
- Sizes: `blitz2-compiler` 217,640 -> 218,176 bytes;
  `compiler-quick-cmp-whole-const` 31332 -> 31380 bytes,
  `compiler-whole-cmp-beyond-long` 17968 -> 18532 bytes (the 48.16
  comparisons need more code than the Long ones).
- Seen on the way, not changed (3.2's code): `dc_node` negates the value
  of an `ETN_NEG` without looking at `even` (a run of an even number of
  minus signs), where `cv_node` and `cls_bigval` do.

Task 3.5 (`decpattern`):

- The count before the code (`reports/decpattern-count.md`, a text count
  with the parser of `tasks/1321-hex-compare-count.md`): 1 place in 1 CD
  source (`C2P_EXAMPLE.BB2:95`, `Case 128` of `Select #numcols`, a Byte
  constant) and 1 in the corpus tests (`t14_select.bas:14`, `Case 200`
  of a Byte `Select`); no `=` or `<>` of either.
- `p5typewarn` gives it once per expression (`p5decpattern`): an `=` or
  `<>` with a decimal constant (`p5decwhole`: `p5pointlit`, else
  `exprtyping_decwhole`: a decimal literal or `#` constant, also under
  minus signs, or a decimal calculation by `dc_of`) beside one Byte value
  (128..255, the condition of `P5F_SIGNEXT`), one Word value
  (32768..65535, `P5F_SIGNEXTW`) or a Long-class value with a whole-class
  constant from 2147483648 to 4294967295; the `Case` of a Byte, Word or
  Long `Select` on its first evaluation (`casew`, the one `selcasefits`
  decides on). The places of the task are read there rather than in
  `p5encode`/`p5binpre`, which run more than once for an expression (prep
  and code). `ELF_SIGNEXT` of `libcall.c` belongs to the build's code of
  an expression the pass does not type (an expression with a string):
  no type warning is given for such an expression, `decpattern` neither.
- A whole value with a point in a calculation (`w=36863.5+0.5`) gives no
  `decpattern` (the decimal predicate of 3.2 reads whole numbers only).
- `warn_decwrap.expect` gains the line of `r=(l=2147483647+1)` (line 41,
  `decpattern`): the case was there as "no `decwrap` in an equality".
- The warning test fails with the warning's call removed (scratch build:
  `warn_decpattern`, `warn_decpattern_werr` and `warn_decwrap` fail,
  `warn_decpattern_off` passes as it should).

Follow-up: the minus signs of a decimal calculation (`dc_node`):

- `dc_node` negated the exact value under every `ETN_NEG`, also under a
  run of an even number of minus signs (`even`), where `cv_node` and
  `cls_bigval` keep it. Measured before the fix (`q.q=1`, `l.l=1`):
  `NPrint --(2147483647+1)` -2147483648 (expected 2.147483E+9),
  `q<--(2147483647+1)` 0 and `l<--(2147483647+1)` 0 (expected -1),
  `l=--(2147483647+1)` no `decwrap`; right already: `l<-(-(2147483647+1))`
  -1 (two nodes, each one minus sign), `f.f=---(65536*65536)`
  -4294967296 and `f.f=--(65536*65536)` 4294967296 (the negated value is
  beyond the Long range too, so the class is the same and `cv_node` gives
  the value), `#c=--(2147483647+1)` -2147483648 (the low 32 bits of
  either sign). `dc_node` now keeps the value of an even run. Tests: the
  case `minus_runs` of `compiler-decimal-calc-beyond-long` (the
  originals' values as deviations: they wrap, -2147483648 and 0),
  `warn_decwrap` (`l=--(2147483647+1)`, line 42). The matrix model builds
  one node per minus sign and has no such run.

Follow-up: a decimal calculation with a point whose exact value is whole
(the user's decision of 2026-12-10, round first-release, the last
follow-up of "#1321/#1325 after the measurement": "`36863.5+0.5` ist
doch `36864.0`? Also müsste sich das doch identisch verhalten?" and, on
"Dann müsste doch decpattern für alle Konstanten mit Nenner 1 greifen?",
"Ja, genau so meine ich das"):

- Measured before the change (`w.w=-28672`, `l.l=-2`, `a.b=-56`):
  `w=36863.5+0.5`, `w=36864.0`, `w=36864` all -1 (the word it stands
  for), `w<>36863.5+0.5` 0, `a=199.5+0.5` -1, `Case 36863.5+0.5` of a Word
  `Select` taken; `decpattern` only for `w=36864.0`, `w=36864` and
  `w=40000-3136`, not for `w=36863.5+0.5`, `a=199.5+0.5` or the `Case`.
  `s.l=4294967295.5+0.5` 0 and `s.l=2147483647.5+0.5` -2147483648
  without any warning (Quick class, its low 32 bits), `s.l=4294967295+1`
  0 with `decwrap`; `s.l=4294967296.0*1` 0 with `longwrap` (Float class).
- `p5decwhole` (`eval.c`) also takes a decimal calculation with a point
  (`exprtyping_decpoint`: literals with a point or decimal whole
  literals and `#` constants, no `$`/`%`, no Pi, the operators + - * /
  Mod and minus signs) by its exact value reduced (`p5qdec`, the value
  the comparison's code takes) when its denominator is 1. `p5decpat1`
  gives no `decpattern` beside a Byte or Word for a constant of Float
  class: that comparison is in Float, exact, not the bit pattern.
  `decwrap` (`p5typewarn`): such a calculation of Quick class beyond the
  Long range under a Byte, Word or Long destination, as
  `s.l=4294967295+1`; one of Float class keeps `longwrap`.
- Values not changed, seen on the way (they differ from `w=36864.0`, so
  the user's rule makes them wrong; not fixed here, they need the
  classing of a constant of Float class or 48.16 in a comparison):
  a calculation with a point of Float class whose exact value is whole
  is compared in Float, not as the word: `w=36864.0+0`, `w=73728.0/2`,
  `w=36864.0*1` 0 for `w.w=-28672` (`w=73728.0/2.0`, `w=73728.0*0.5`,
  `w=36863.5+0.5` -1: Quick class); the `Case` of a Word `Select`
  takes them as the word (`selcasefits` reads `p5qdec`). Beside a Long,
  a whole value with a point from 2147483648 to 4294967295 is compared
  exactly, not as its bit pattern: `l=4294967294.0`,
  `l=4294967294.5+0.5` 0 and their `Case` not taken for `l.l=-2`, where
  `l=4294967294` is -1 (the requirement "A constant with a point is read
  by its operands" makes a whole constant only where it fits a Long).
  None of them gives `decpattern` (the warning names what the code
  does). Under a Long destination a Quick-class constant beyond the Long
  range that is not whole (`s.l=4294967295.5+0.25` -1) wraps without a
  warning.
- These values, the gaps and the exception of `p5decpat1` are task 3.6's
  (D12, the user's decision of 2026-12-10).

Task 3.6 (#1334, the bug-orig test):

- The count before the fix (a scratch build with the fix of step 2, prev
  = 4515bae2b, `ctest --preset all -R 'prev|corpus|compiler_|site_examples'`,
  1210 tests): no CD source changes (`corpus_cd_prev` passed); of the
  project's tests only `compiler-byte-const-compare` (its comparisons of a
  Byte with `143.5+0.5`, `72*2.0`, `144.0+0`: 19896 -> 19868 bytes) and the
  new test with its two children; `compiler_cli` changes by the warnings
  only (`warn_longwrap` line 16, `r=1e5*1e5`: `decwrap` for `longwrap`).
- `compiler-point-calc-whole-cmp` has the deviation tables
  `compiler=orig195`, `compiler=orig210` and `compiler=port`. Its children:
  `beyond-2e23.bas` (the cases with literals from 8388608 up, which the
  originals refuse, "Numeric Over Flow") and `and-float.bas` (a calculation
  of Float class beyond the Long range as an `AND` operand,
  `(4294967297.0*1) AND 255`: refused by the port before the fix and by
  the originals, "Illegal Operator for Type"; 1 after the fix, the
  requirement's "an operand of a shift or a bit operator").
- Measured on the port before the fix: `w=36864.0+0`, `w=73728.0/2`,
  `w=36864.0*1` 0 and `w<>36864.0+0` -1 for `w.w=-28672`; beside a Long
  `l=4294967294.0`, `l=4294967293.5+0.5` 0 and `l<>4294967294.0` -1 for
  `l.l=-2`, `m=4294967294.5+0.5` 0 for `m.l=-1`, `Case 4294967294.0` and
  `Case 4294967293.5+0.5` of a Long `Select` not taken;
  `s2.l=4294967297.0*1`, `w.w=4294967297.0*1` and the `.l` parameter 0
  (the Float 4294967296). As expected already on the port: `a=199.0+1` and
  `a=400.0/2` -1 for `a.b=-56` (Quick class), `r.l=1e5*1e5` 1410065408
  (the Float's conversion, with `longwrap`), `l=16777217.0+0` 0 for
  16777216 and -1 for 16777217, `s.l=4294967296.0*1` 0,
  `t.l=(4294967295.5+0.5) LSR 1` 0, `(4294967296.5+0.5) AND 255` 1, and
  the agreement cases (`w<36864.0*1` -1, `Case 36864.0+0` of a Word
  `Select` taken, `w=73728.0+0` 0 for `w.w=8192`, `l=4294967296.0*1` 0,
  `l<4294967296.0*1` -1).
- The originals (1.95 and 2.10 agree): the Word cases as the port, the
  Byte cases 0 (compared as Floats), `r.l=1e5*1e5` 2147483647 (saturated);
  they refuse both children.
- `ctest --preset bug-orig -R point_calc_whole_cmp`: 6 cases REPRODUCED;
  `ctest --preset originals -R point_calc_whole_cmp`: passed.

Task 3.6 (#1334, the fix):

- `p5calcwhole` (`eval.c`, called by `p5end` after `p5cmpwhole`) classes
  the tree once when it holds a literal with a point (`p5haspoint`) and
  marks each place of D12 (`p5pwwalk`, `p5pwmark`): an operand of a
  comparison beside one Byte, Word or Long variable, the `Case` root of a
  Byte, Word or Long `Select` (`casew`), and beyond the Long range the
  root under a wanted Byte, Word or Long and an operand of a shift, a bit
  operator or `NOT` (not in a constant evaluation, `cfetchmode`). A mark
  (`pw`, value `pwv` in `exprtyping_node`) is a constant subtree, not a
  lone literal, that `exprtyping_decpoint` accepts and whose `p5qdec`
  value is whole and up to 2^47-1. A tree the classes refuse (a Float
  operand of `AND`) has no classes, so `p5pwmark` classes the operand on
  its own, as a bit operand is reached; `(4294967297.0*1) AND 255` then
  compiles (1).
- `exprtyping.c` takes a marked node as a decimal calculation of whole
  constants of its value: `dc_node` gives it `DC_IN` or `DC_PART` with
  `pwv`, so `dc_q48`, `dc_root`, `dc_walk` (`decwrap`) and
  `exprtyping_decwhole` (`decpattern`) decide it as #1321's calculations;
  `cls_node` (a wrapper of `cls_node1`) classes it whole of the width of
  its low 32 bits, as a whole literal, or 48.16 where its consumer tells
  it so (`CS_Q48`); `cv_node` gives its value without reading its operands
  (`cv_walk` does not go below it); `has_qcls` does not look below it, so
  a comparison with it is no comparison of the fractional world.
- The lone literal: `p5pointwhole` takes one up to 2^47-1 (`p5pointk`,
  `p5wholelit`: beyond the Long range the reader's form of a whole
  literal, the Long of its low 32 bits with `qset`), so #1327's
  `cls_bigcmp`/`cls_bigexact` decide `l=4294967294.0`; the `Case` root of
  a Byte, Word or Long `Select` beyond the Long range likewise, after
  `p5caseq` is read (its exact value: `selcasefits` does not take it, the
  first evaluation's class compares it).
- `p5decpat1` lost the exception for a constant of Float class.
- The warnings: `decpattern` for `w=36864.0+0`, `w=73728.0/2`,
  `w=36864.0*1`, `l=4294967294.0`, `l=4294967293.5+0.5`, `Case
  4294967294.0`; `decwrap` for `r=1e5*1e5` (was `longwrap`),
  `l=4294967296.0*1`, `t=(4294967295.5+0.5) LSR 1`, `w=4294967297.0*1`;
  `r.l=1e10`, `r=-3e9`, `wlw_pl{1e10}` and `s2.l=4294967296.5*1` keep
  `longwrap`. The warning tests fail with the warning's call removed
  (scratch build: `warn_decpattern`, `warn_decpattern_werr`,
  `warn_decwrap`, `warn_decwrap_werr`, `warn_longwrap`); the bug-orig
  test fails with the call of `p5calcwhole` removed (scratch build: the
  cases `word`, `beyond_2e23`, `and_float`).
- Host test: `test_exprtyping` "a decimal calculation with a point marked
  whole" (the classes, values and `exprtyping_decimal` of marked nodes),
  also with `-DHOST_SANITIZE=ON` (no report of `exprtyping`; the
  sanitizer reports seen are of `test_exprarith.cpp:1468`,
  `exprtype_tables/tsv.c:148` and `prevcmp/prevcmp.c:114`, not touched).
- Sizes: `blitz2-compiler` 219,560 -> 220,960 bytes.

Task 3.6 (the warning for a calculation that is not whole):

- `p5typewarn` gives `decwrap` for a decimal calculation with a point of
  Quick class (`exprtyping_decpoint`) under a Byte, Word or Long
  destination whose value (`p5qdec`) rounded down is beyond the Long
  range: `s.l=4294967295.5+0.25` (its value -1 as before; before: no
  warning). It replaces the test of 199329cef for a whole value
  (`p5decpoint`), which `p5calcwhole` covers now up to 2^47-1; one of
  Float class keeps `longwrap` (`s2.l=4294967296.5*1`). `warn_decwrap`:
  line 46 warns. No result changes (`prev-intended/3.6-nonwhole.txt` is
  empty).
