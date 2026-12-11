# Design

## Context

The measurements, the code places and the conflicts C1-C7 are in
`reports/analysis.md` (a copy of `tasks/1328-analysis.md` of the decisions
repository, 2026-12-11, base e4e8ac363). In short:

- `fetchdec` (`libcall.c:446-505`) keeps the low 32 bits in `numval` and the
  digits for the 48.16 value; `fetchnum` (`:299-367`) refuses a whole
  literal from 2^32 unless the typing pass may take it (`:345-350`,
  `p5takesconst`), and beyond 2^47-1 always. `fetchnum3` (`:567-618`) sets
  `lit.q`/`lit.qset`/`lit.wide` from 2^31.
- The typing pass (`exprtyping.c:2573`) types the literal 48.16 only under
  the sibling mark `CS_Q48`: beside a Quick (#1250) and in a comparison or
  `Case` beside a Byte, Word or Long (#1327, `cls_big`, `cls_bigval`,
  `exprtyping_bigcase`). Everywhere else it is `CK_W` of its Long, and
  `p5end` (`eval.c:9308-9311`, `:9374`, `p5wideok` `:8884`) refuses a wide
  literal.
- The decimal calculation (#1321) has its state in `dc_node`/`dc_of`/
  `dc_big`/`dc_q48`/`dc_root`/`dc_walk` (`exprtyping.c:2292-2413`,
  `:2927-3070`); a lone literal is `DC_LIT` with its written value in
  `dval`, but `dc_big` wants an operator or a minus sign (`:2382`).
- Warnings: `p5typewarn` (`eval.c:9190-9257`): `decwrap` by `p5decimal`,
  `longwrap` for a Float-class constant under a Long (`:9234-9245`),
  `quickwrap` from `p5qval` (`:9247-9252`).

The recorded decisions this change rests on (round `issues-2026-12`, entry
"2026-12-11 #1328: the lone decimal literal beyond the Long range", recorded
answers of the user within the case #1328):

- Source of the entry: "the coordinator proposed: the lone literal follows
  the rule of the calculation `2147483647+1`, a 48.16 constant with its
  exact value".
- Point 3: "Ich stimme zu" — "under a whole use (Byte/Word/Long
  destination, typed parameter, Dim size, shift, bit operand) the lone
  decimal literal beyond the Long range keeps its low 32 bits and warns
  `decwrap`."
- Point 1: "Zu 1: (b)" — "a lone literal with a point or exponent whose
  value is whole and beyond the Long range (`r.l=1e10`) under a whole use
  keeps its low 32 bits and warns `decwrap` instead of `longwrap` [...]; a
  value that is not whole (`r.l=3000000000.5`) keeps `longwrap`. This
  changes the answer to Q23 of decimal-constant-intent for this case."
- Point 2: "Zu 2: OK" — "a Quick destination as for `q.q=2147483647+1`
  (wraps modulo 65536, `quickwrap`); no change under #1328."
- Point 4 and C1-C5: "Punkt 4, Option (b), C1-C5: OK" — "(4) a lone decimal
  literal beyond ±(2^47-1) is refused with "Numeric Over Flow" (option
  (b)); no mixed form"; "(C1) the main rule replaces #1248's "Numeric Over
  Flow" for whole uses of 4294967296..2^47-1 (`r.l=4294967296`) by the low
  32 bits with `decwrap` (spec, deviations, site entry, bug-orig tests
  follow)"; "(C2) a literal with a point that is not exactly a Float
  (`r.l=4294967297.0`) under a whole use takes the low 32 bits of its
  written value (1), as `4294967297.0*1`"; "(C3) rule (1) reaches the same
  whole uses as point 3 and the calculation `1e10*1` (`w.w=1e10`,
  `#c=1e10`, `Dc.l`, `MOVE.l #`, `LSR`)"; "(C4) `Data.l` with such a
  literal as `Dc.l`: the low 32 bits with `decwrap`"; "(C5) the new
  `decwrap` (`r.l=4294967295`, `Dc.l 3000000000`, `#k=2147483648`) and
  `quickwrap` (`q.q=4294967295`) on 2147483648..4294967295 written in
  decimal are confirmed."

Earlier answers this changes or reads (round `first-release`, entry
"#1321/#1325 after the measurement" and "decimal-constant-intent: task 3.6
for the values still wrong"): Q21 "Own change after this (Recommended)"
(this change); Q23 "decwrap only for 3.6's cases (Recommended)" ("a lone
`r.l=1e10` and non-whole Float calculations keep `longwrap`"), which rule
(1) changes for the lone whole literal with a point, as the user's entry
says; Q19 "Exact (Recommended)" (a comparison of two constants in a
constant evaluation, read by Q1 below); Q2 of 2026-12-09 "Option 1, Wrap mit
quickwrap" (a Quick destination). The round rule on the notation ("Ja,
genau so meine ich das", "In decision-candidates.md (und auch für diese
Runde)") is a candidate that held for the round `first-release`; this
change does not rest on it but on the answers above.

## Goals / Non-Goals

**Goals:**

- The lone whole literal written in decimal from 2147483648 up to 2^47-1
  behaves as its decimal calculation in every consumer that #1250 and
  #1327 do not already read.
- The lone whole literal with a point beyond the Long range takes the low
  32 bits of its written value with `decwrap` under the whole uses.
- One bug-orig test for #1328 (REPRODUCED, then `fixed-orig = 1328`).

**Non-Goals:** the proposal's "Not in scope".

## Decisions

### D1. The lone literal as a `DC_PART`

The main rule is the coordinator's proposal in the entry's source line,
taken by the user with C1 ("the main rule replaces #1248's [...]") and
confirmed for the whole uses by point 3 and C5; it has no quote of its own
for the consumers that do not need a whole value (`NPrint 2147483648`).
The change reads it as the analysis does (section 4.2): a `DC_LIT` beyond
the Long range is taken by `dc_big`, `dc_root`, the callers of `dc_q48`
(`:2597`, `:2680-2684`, `:2752`, `:2877`) and `dc_walk` as a `DC_PART` is,
so the consumers of #1321 decide its value and warning; the leaf case
(`:2573`) types it `CK_Q` under the mark. `fetchnum` stops refusing a
whole literal from 2^32 up to 2^47-1 (also for `Data`, D5); `numval` holds
its low 32 bits already. `p5end`'s refusals of a wide literal and
`p5wideok` go; `p5decimal(&root->t, ET_LONG)` then warns in a constant
evaluation too. Estimate of the analysis (a guess from reading): 150 to 250
changed lines in three files.

### D2. The whole literal with a point (rule (1), C2, C3)

`p5typewarn` (`:9234-9245`) gives `decwrap` instead of `longwrap` for a
lone constant with a point whose written value (`p5pointlit`) is whole and
beyond the Long range up to ±(2^47-1). The value: the low 32 bits of the
written value (C2) at every whole use, in `p5litconv` (`:7915-7970`),
`p5encode` (`:5880`) and `p5constresult` (`:8177-8236`; the range check by
the written value goes up to ±(2^47-1)), the same helper as #1325's written
whole value. A shift or bit operand (`1e10 LSR 1`, "Illegal Operator for
Type" today) is accepted as the calculation `(1e10*1) LSR 1`: the leaf is
classed as the whole constant of its written value where #1334's
`exprtyping_decpoint` reading does it for a calculation. A value that is
not whole keeps today's reading and `longwrap`. Beyond 2^47-1 the literal
keeps today's reading (Q2 (A), answered: "Q2: (A)").

### D3. The Quick destination (rule (2), C5)

`quickwrap` reads the written value (`p5qval`): `q.q=4294967295` is -1 as
before and warns now; `q.q=10000000000` compiles (-7168, `quickwrap`;
today `quickwrap` and then "Numeric Over Flow", C7).

### D4. Comparisons

Beside a Quick (#1250, #1318) and beside a Byte, Word or Long (#1327,
D-057) nothing changes. The other comparisons (beside a Float, two
constants, `CNIF 2147483648>0`) change under D1 as the calculation's do;
they are exact (Q1 (a), answered: "Option (a)"; the spec delta's scenario).

### D5. `Data`

`Data.l` with a whole literal beyond the Long range as `Dc.l` (C4): its low
32 bits with `decwrap` (`Data.l 4294967301` 5; "Numeric Over Flow" today
by the #1248 scenario). The value of a `Data` item includes its sign
(`fetchdata` reads the `-` itself): `Data.l -2147483648` is inside the Long
range and gives no warning, as `r.l=-2147483648`.
`Point: no decwrap for a Data value whose sign brings it into the Long range — L1 Unlikely / I3 Observable / E2 Reasoned → Plan` (the planning agent's choice).
`Data.b`, `Data.w` and `Data.q` refuse a whole value beyond their range
with "Bad Data" (`dodata`, `tokens1.c:719-745`; `Data.w 100000` as in the
original); that stays.
`Point: Data.b/.w/.q with such a literal stay "Bad Data" — L1 Unlikely / I3 Observable / E2 Reasoned → Plan` (the planning agent's choice).
`Data.f` with a whole literal and `Data.l` with a point (Q3 (a), "Q3: (a)
für beide"): `Data.f 3000000000` is the Float 3E+9 (the exact value, as
`f.f=3000000000`, no warning), `Data.l 1e10` is read as `Dc.l 1e10`
(1410065408 with `decwrap`; "Bad Data" today). `dodata` (`tokens1.c`)
takes both; `Data.b`, `Data.w` and `Data.q` stay as above.
`Point: Data.f and Data.l with a point as their destination — L1 Unlikely / I3 Observable / E2 Reasoned → Plan` (the user's answer Q3 (a)).

### D6. Tests

- A new bug-orig test `tests/bug-orig/compiler/compiler-lone-decimal-beyond-long.test.bas`
  and `.test.toml` (name may be adapted), form of
  `compiler-whole-cmp-beyond-long`: matrix `port`, `orig195`, `orig210`,
  libs `cd`, `clib`, the same `exclude`; a literal from 4294967296 in a
  child file (`[data]`, `basic-compile`), since the port refuses it before
  the fix. The cases: the scenarios of the spec deltas (where no whole
  value is needed, under a Quick destination, the whole uses with their
  warnings, `Data.l`, the literal with a point under the whole uses) and
  the controls (`$FFFFFFFF`, `-2147483648`, `2147483647`, beyond 2^47-1).
  The originals' values as deviations (`reports/analysis.md` section 3;
  the test records them). Committed REPRODUCED with a comment
  `BUG(orig) (#1328)` at the reader (`fetchnum`) and the leaf case.
  `Point: the literals from 2^32 in a child file — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`.
- The five tests of #1248 (`compiler-whole-literal-wrap*`, `fixed-orig =
  1248`) keep their programs and their key; their expectation changes in
  the fix commit (development.md: "The expected data that came from the
  originals changes in the fix commit as well, never the test scenario"):
  the value with `decwrap` instead of "Numeric Over Flow"; the original's
  cells differ by the warning (and by "Numeric Over Flow" where the
  original refuses). C1: "bug-orig tests follow".
  `Point: rework the #1248 tests rather than move their cases into #1328's test — L2 Possible / I2 Medium / E2 Reasoned → Plan` (the planning agent's choice).
- Reworked in the fix commit (analysis 4.4; the count of task 2.1 confirms
  the list): `tests/blitz2/literal-whole-overflow`,
  `literal-whole-bitpattern`, `const-eval-overflow`, `const-eval`,
  `literal-q48-const-whole`, `warn-types`, the `compiler-cli` cases
  `warn_decwrap`, `warn_longwrap`, `warn_quickwrap` (`r.l=1e10` moves from
  `longwrap` to `decwrap`). `literal-whole-beyond-48` stays.
  `tests/ab3/model/literal-whole-overflow` is not touched (round
  `first-release`, "AB3 out of build and tests until it is taken up
  again": "Out of build and tests"; by precedent).
- The host tests of `exprtyping` get the lone literal as a `DC_PART`.

### D7. Docs

`docs/blitz2/expression-types.md` (the paragraph at 250-300 that ends
"A lone literal beyond the Long range outside a comparison stays the Long
of its bit pattern (`NPrint 2147483648` -2147483648, #1328)", 385-392, the
rows `decwrap`, `longwrap`, `quickwrap` of the warning table at
1290-1294); `docs/blitz2/deviations.md`: a kind-F row #1328 (code places,
what the originals do, what the port does), the #1248 row (the `fetchdec`
row: the wrap now warns and stays within 2^47-1), the constant-evaluation
row (#1300: "Numeric Over Flow beyond the Long range" by the written value
now beyond 2^47-1).

### D8. Overlaps with open changes

Files that another open change edits too: `programs/blitz2/src/libcall.c`
(`acidlibs-on-demand`: the library loading, `:1088-1520`;
`console-break-option`: `makelsub3`), `programs/blitz2/src/eval.c`
(`compiler-function-optimizer`: `afunction`), `docs/blitz2/deviations.md`
(`ab3-mode-g5`: row #940, AB3 suspended). Other functions and rows than
this change's (`fetchnum`, `fetchnum3`, the `p5*` constant code, rows
#1248, #1300, #1328); no order between the changes.
`Point: no order needed between this change and the open changes that edit the same files — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor` (the planning agent's choice).

### D9. Commits

1. The bug-orig test (REPRODUCED) with the `BUG(orig) (#1328)` comments:
   `test: ...`, no `Fixes` line.
2. One fix commit for the whole literal and the whole literal with a point
   (both are #1328's case by the user's entry): code, the test turned
   `fixed-orig = 1328`, `Fixed (#1328)`, the reworked tests, the docs, the
   prev list `prev-intended/2.2.txt`, the changed results named, `Fixes
   #1328`. The words "fix(es/ed)", "close(s)", "resolve(s)" with `#1328` or
   `#1248` appear only in that line.
   `Point: one fix commit for rule (1) and the main rule — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor` (the planning agent's choice).

Before the code, task 2.1 counts the sources whose results change (as
task 3.3 of `decimal-constant-intent`): a prototype or the fix in a scratch
worktree and the prev run against main. A CD source among them stops the
task with a report (the analysis counted 0).
`Point: a CD source changes — L1 Unlikely / I3 Observable / E3 Proven (CD scan, reports/analysis.md "CD count: 0") → Plan` (the planning agent's choice).

Severity proposed for the overview (the coordinator decides): #1328 level 1
"Changes results" (`NPrint 2147483648` prints 2.147483E+9), topic
"Compiler"; #1248's row from level 4 "New compile error" to level 5 "Fix
without side effects" (a literal from 4294967296 compiles again, with the
originals' value and a warning; up to 2^47-1 the port accepts what 1.95 and
2.10 refuse from 5368709120, "Forms the original refused" on
`extensions.md`).

## Risks / Trade-offs

- [Results change for every source with such a literal outside the whole
  uses] → the CD count is 0 for every class; the prev run of task 2.1 names
  the test sources; `PREV_INTENDED` lists them.
- [New warnings on bit patterns written in decimal (`r.l=4294967295`,
  `#k=2147483648`)] → confirmed by the user (C5); `$FFFFFFFF` stays silent.
- [`decwrap` for `-2147483648`] → a value inside the Long range by its sign
  gives none (D5, the spec scenarios); the tests check it.
- [Speed, D-056] → compile-time only; the code of a lone literal is the
  code its calculation gets today (no hot path).
- [`openspec validate --strict`] → warns of five MODIFIED requirements over
  500 characters: they are copied whole from the main spec, where they are
  over 500 characters already; not split (a split needs the user's answer,
  as recorded in `bug-orig-basic-tests`).

## Answered Questions

Answered by the user on 2026-12-11, round `issues-2026-12`, entry
"2026-12-11 lone-decimal-literal-range: Q0-Q3" (with its follow-up for Q1).
No question is open.

### Q0. The main rule

The lone literal reads as the calculation for an unknown or Float
destination (`NPrint 2147483648` 2.147483E+9, `f.f=3000000000` 3E+9; D1).
The user: "Q0: OK".


### Q1. Comparisons that neither #1250 nor #1327 reads

Under D1 a lone literal beyond the Long range compared beside a Float or
with another constant is its exact value, as the calculation is (Q19 for a
constant evaluation, the calculation's rule beside a Float): `If g<2147483648`
with `g.f=1` true (today false, the Long -2147483648; measured for the
operand `g.f=h*2147483648`, -1.073741E+9; the comparison by reading),
`CNIF 2147483648>0` true (today 0, measured), `CNIF 4294967295=-1` false
(today true). The brief says "Comparisons are out of scope (already
covered)"; #1250 and #1327 cover only the comparisons beside a Quick and
beside a Byte, Word or Long.

- (a) Follow the calculation (the spec delta's scenario "Comparisons that
  no other requirement reads"). One rule for the literal and
  `2147483647+1`.
- (b) Keep today's Long of the bit pattern in these comparisons; the spec
  names them as an exception; `CNIF 2147483648>0` false while
  `CNIF 2147483647+1>0` is true.

Answer: (a). The user, first: "Uff ... bei `If g<2147483648` -> wahr; `CNIF 2147483648>0` -> falsch, da ich einen exakten Vergleich erwarten würde; `CNIF 4294967295=-1` -> falsch, aus dem gleichen Grund"; after the coordinator pointed out that `CNIF 2147483648>0` is exactly true: "Ah, ich hatte mich vertan: `CNIF 4294967295=-1` -> falsch - also exakter Vergleich. Option (a)".
`Point: Q1 (a), the other comparisons follow the calculation — L2 Possible / I3 Observable / E3 Proven (the user's answer) → Plan`.

### Q2. A whole literal with a point beyond 2^47-1 under a whole use

Rule (1) says "whole and beyond the Long range" without an upper limit; C2
and C3 say "as `4294967297.0*1`" and "the calculation `1e10*1`", and the
calculation with a point is a Float again from 2^47 (`(140737488355328.0*1)`
0 with `longwrap`, measured).

- (A) As the calculation: from 2^47 the Float's conversion with `longwrap`
  (`r.l=1e15` -1543503872, as today), "Numeric Over Flow" in a constant
  evaluation (`#c=1e15`, as today). The spec deltas take (A).
- (B) Rule (1) without a limit: the low 32 bits of the written value with
  `decwrap` up to the largest Float (`r.l=1e15` -1530494976, computed;
  `#c=1e15` accepted); the lone literal then differs from `1e15*1`, and the
  reading needs a 64-bit written value beside the 48.16 one.

Answer: (A). The user: "Q2: (A)". It keeps the lone literal equal to its calculation, and the limit ±(2^47-1) of point 4.
`Point: Q2 (A), the limit 2^47-1 for the literal with a point too — L2 Possible / I3 Observable / E3 Proven (the user's answer) → Plan`.

### Q3. `Data.f` with a whole literal, `Data.l` with a point

C4 names `Data.l` with a whole literal only.

- `Data.f 3000000000`: today the Float of the Long -1294967296 (by reading
  `fetchnum2`/`consttype2`, not measured), "Numeric Over Flow" from
  4294967296. (a) The exact value as a Float (3E+9), as `f.f=3000000000`
  under D1; (b) unchanged.
- `Data.l 1e10`: "Bad Data" today (measured). (a) As `Dc.l 1e10` (C3, C4):
  1410065408 with `decwrap`; (b) unchanged.

Answer: (a) for both. The user: "Q3: (a) für beide". Each `Data` width as its destination (D5). Task 2.1's compile-and-run probe of `Data.f 3000000000` stays as the evidence of today's value (E3); task 2.2 implements and tests both.
`Point: Q3 (a), Data.f and Data.l with a point as their destination — L2 Possible / I3 Observable / E3 Proven (the user's answer) → Plan`.

## Findings

### Task 2.1: the count before the code

The fix (D1-D5, as committed in task 2.2) as a prototype in the worktree,
prev build of main (4e1d0ee94), `ctest --preset all -R
'prev|corpus|compiler_|site_examples'` with an empty `PREV_INTENDED`
(2026-12-11):

- No CD source changes (`corpus_cd_prev` passed).
- Test sources whose results change: `compiler-whole-literal-wrap`,
  `-byte`, `-const`, `-data`, `-long` (#1248: they compile now, 12080 to
  12188 bytes); `tests/blitz2` `literal-whole-overflow` (compiles, 12060),
  `const-eval-overflow` (the children `hash-2e31.bas`, `hash-2e32.bas`,
  `hash-3e9.bas`, `hash-exp.bas` compile), `const-point-whole-value` (the
  children `asm.bas`, `hash-2e31.bas`, `hash-neg.bas` compile, in all three
  compiles), `expr-tsr-conv-whole` (16924 -> 16916 bytes), `warn-types`
  (21056 -> 21048); the `compiler-cli` cases `warn_longwrap`,
  `warn_decpattern`, `typewarn_r` (their warnings); the site example
  `page-language-types-1` (`r.l=1e10`, 8020 -> 8012 bytes, its output
  the same); the new test `compiler-lone-decimal-beyond-long`.
  `literal-whole-bitpattern`, `const-eval` and `literal-q48-const-whole`
  (named by D6) do not change; `const-point-whole-value`,
  `expr-tsr-conv-whole` and the site example are not named by D6.
- The probe of `Data.f 3000000000` (the bug-orig test, `compiler=port`
  before the fix): -1.294967E+9 (`$9A5F44DF`), the Float of the Long
  -1294967296, as the originals; `-3000000000` 1.294967E+9.

The bug-orig test checks the values; the warnings `decwrap` and
`quickwrap` cannot be asserted there: the test model compiles a `port`,
`orig195` or `orig210` cell through the editor path, which shows no type
warning (`tests/README.md`, "The warnings of a compile"). They are
checked by the `compiler-cli` cases of task 2.2.

### Task 2.2: the fix

- The five tests of #1248 (D6): after the fix the originals give the same
  values as the port (blitz2 1.95 also compiles `r.l=47244640255`, -1), and
  the warning `decwrap` cannot be observed in the test model's BB2 cells,
  so no deviation of the original is left. The user decided on
  2026-12-11 (round `issues-2026-12`): option (A), they move to
  `tests/bug-orig/regression/` as port regression tests without
  `fixed-orig`, their programs unchanged, their comments naming #1248 and
  #1328.
- `Data.l 2.0` (a whole value with a point inside the Long range) stays
  "Bad Data" while `Data.l 1e10` is taken (Q3): out of scope, filed as
  #1366 (to be fixed after #1328).
- The warnings `decwrap` and `quickwrap` of the lone literal are checked
  only by the `compiler-cli` cases (`warn_decwrap`, `warn_quickwrap`,
  `warn_longwrap`, `typewarn`), not by the bug-orig test (task 2.1).
- A constant `Case` of a Long `Select` that fits the Select's type is
  evaluated a second time in that type (`docase`, `selcasefits`); there
  `Case 4294967295` gave `decwrap` beside `decpattern`. The flag
  `evalcaseagain` (eval.h; set by `docase`, reset at the start of a
  compile) leaves `decwrap` out of that second evaluation.
- The originals' refusal window (correcting `reports/analysis.md`, section
  3, and the proposal's "from 5368709120"): blitz2 1.95 and 2.10 refuse a
  whole literal only where a shift of their reading overflows (every
  literal from 5368709120 to 9999999999, `10000000000`); others beyond
  wrap silently (`47244640255` is -1). The test comments and
  `docs/blitz2/deviations.md` say so.
- D7 names a constant-evaluation row of #1300 in
  `docs/blitz2/deviations.md`; there is none. The `p5constresult` row
  (kind B, #1325) and the #1300 paragraph of
  `docs/blitz2/expression-types.md` are changed instead.
- A whole literal from 2^32 stays "Numeric Over Flow" where the typing
  pass does not read it (`p5takesconst`, now the pass being active, also
  in the inline assembler) and in a tree with a string (`p5hasbig`);
  `Data.b`, `Data.w` and `Data.q` keep "Numeric Over Flow" for a whole
  literal from 2^32 and "Bad Data" otherwise.
- Further changed results beside D6's list: `const-point-whole-value`
  (three children compile), `expr-tsr-conv-whole` (`r2l.l=1e10`, the same
  value, 8 bytes less) and the site example `page-language-types-1`
  (`r.l=1e10`, 8020 -> 8012 bytes, the same output).
