# Design

## Context

See proposal.md, "Why", for the defect and the user's decisions.

- **Today.** `p5q48tof(r)` (`programs/blitz2/src/eval.c`) converts the
  48.16 pair D(r) (low 32 bits, the 16.16 value) / D(r+1) (high 32 bits) to
  a Float in D(r): `savereg` and `movem`, `jsr getffpbase`, the magnitude
  (`neg.l`/`negx.l`, the sign on the stack), `SPFlt(high)`, `SPMul` by
  65536.0, `lsr.l #1` of the low part, `SPFlt`, `SPMul` by 2^-15, `SPAdd`,
  `SPNeg` for a negative value. Callers: `p5conv` (`df == ETF_Q48`, `to ==
  T_FLOAT`), the Float form of an untyped parameter (`.float` after the
  Quick and Long tests), `ETC_TOFLOAT`, `selq48case` (a 48.16 `Select` with
  a Float `Case`, `p5q48tof(0)`) and the Float `Select` (`p5q48tof(0)`).
  The prep pass marks `getffpbase` (`p5q48tof` in prep; `evalexit`'s
  "the call: p5fit's Float form").
- **`qutofl`** (`$D300`, `libs/acidlibs/floatquicklib.c`; type-system-rework
  review 2 option F, the user's condition of 2026-11-30 "bit-identical for
  all 2^32 Quick values"): normalises the 32-bit magnitude and rounds half
  up to 24 bits, except where no fraction bit lies inside the mantissa: then
  the whole part, cut (the original's `SPAdd` of the Float of the whole part
  and the Float of the fraction returns the larger operand where the
  exponents differ by 24 or more). `$01000001` is 256.0. Host test
  `libs_qutofl` holds both ways as C models for all 2^32 inputs.
- **The fold** (`p5encode`, `case T_FLOAT`): `exprarith_q_ffp(v.n, v.d)`,
  the exact value rounded once, up from the midpoint (`ffpround`). For a
  Quick-class value that is "nearest", which differs from `qutofl` in the
  band where `qutofl` drops the fraction.
- **Measured (a one-off count in the scratchpad, 2026-12-09: both rules
  as C over every positive Quick magnitude; not committed, task 1.1's host
  test covers the same):** of the
  2^31 positive Quick values 1,065,353,216 have the rounding bit set and
  1,398,016 of these are cut by `qutofl` where "nearest" rounds up (the
  first `$01000001`). Beyond the Quick range the two rules differ only for
  a whole part below 2^24 (from 2^24 on the rounding bit is a bit of the
  whole part and both round the same); a value with the fraction alone at or
  above the midpoint and no fraction bit in the mantissa is up to 0.99 of a
  unit of the last place below "nearest" (`8388608.75` -> 8388608.0).
- **compilerlib** (`libs/compilerlib/compilerlib.c`, library 64030,
  `$D600`-`$D61A`, header field `$d61b` one past the last token) is copied
  whole into every program that uses one of its routines (2550 bytes, 2570
  with runtime error checking; `docs/libs/bb2-readme.md`). D-052: "Eine
  Änderung an der compilerlib ist immer OK" - no question of its own, still
  named as an intended change.

## Goals / Non-Goals

**Goals:** one conversion of a 48.16 value to a Float, the same bits for the
variable form, the fold and a Quick variable of the same value; no lost bit;
faster code at the sites (D-056).

**Non-Goals:** `qutofl`'s bits (unchanged); the Float reading of constants
with a point; which operation is computed in 48.16 or Float (#1235); the
other conversions.

## Decisions

### D1 The rule (depends on Q1)

The routine and the model round by the rule of option A of Q1 (recommended,
the spec delta is written with it): the magnitude rounded half up to 24
bits, except that a fraction none of whose bits lies inside the mantissa is
dropped and the whole part rounded alone; the sign after. In the Quick range
these are `qutofl`'s bits (the user's "rounds once as `qutofl`"; see
"Contradictions" 1). If the user chooses another option, tasks 1.1, 3.1
and the delta are adapted (task 1.3).

### D2 Measure first (a decision point)

Task 2.1 builds the change in a scratch tree and counts what moves before
anything of the fix is committed (as constant-fold-pass-values task 7.1):
every result of the prev comparison, the executables that grow (compilerlib
copied whole, and programs that link compilerlib only now), the size of
compilerlib and of `blitz2-compiler`, a first perf run. The coordinator
takes the report to the user when the count or the growth is larger than
the proposal says (proposal, "Impact"), or when an option the user did not
see comes up (D7); otherwise the work goes on.

`Point: measuring before the fix costs a scratch build and a prev run that the fix repeats — L4 Certain / I1 Low / E3 Proven → Plan` (the brief asks for it; the decision of 2026-12-09 was given before the count was known).

### D3 The routine `q48tof` ($D61B)

compilerlib, `BLITZ_NULLSUB(q48tof, 0, 0)` at `$D61B` after `q16modns`
(the header range `$d600,$d61c`; `blitzlib numbers` checks the token free
in acidlibs, deflibs and the CD's set; the AB3 sets as for `$D617`-`$D61A`).
Assembler (`BLITZ_ASM_ROUTINE`, as `qutofl`), 68000 only. Contract: d0 the
low 32 bits, d1 the high 32 bits (the pair as the 48.16 routines take it),
the Float in d0, d1 changed, d2-d7 and a0-a6 kept (a scratch register saved
on the stack), the CCR no result; a6 not used (no mathffp). Steps: the sign
from d1, the 64-bit magnitude (`neg.l`/`negx.l`); a high part 0 takes
`qutofl`'s normalisation of the low part with the exponent from $50; a
high part not 0 is normalised from it (the exponent from $70, the top bits
of the low part shifted in); the rounding bit, the test whether a fraction
bit lies inside the mantissa (only where the rounding bit is a fraction
bit), half up with the carry into the next exponent; the sign bit.
No entry without the register save: the routine needs at most one scratch
register.

`Point: a separate routine in compilerlib grows every program that links compilerlib (copied whole), and programs that so far converted a 48.16 sum to a Float without another compilerlib routine now link all of it — L3 Likely / I1 Low / E2 Reasoned → Monitor` (size is not observable behaviour, D-044; the user chose the library routine; the count and the sizes are D2's report; a growth the user did not expect goes back to the user there, D7).

### D4 The call sites

`p5q48tof(r)` becomes: in prep `tokuse(q48tof)`; else `regat = r` and
`domylib(q48tof)` (`savereg`, `ritetod0`, the call, `ritefromd0`), regat
restored. `selq48case` and the Float `Select` keep their `p5q48tof(0)`.
`evalexit`'s prep line for the Float form of an untyped parameter marks
`q48tof` (and keeps `getffpbase` if the intrinsic's Float path needs it:
task 3.1 checks). In both evaluators and both modes (the AB3 compiler embeds
the same compilerlib). `P5_SPFLT`, `P5_SPMUL` lose their uses here only if
no other site uses them (the build's warnings tell).

`Point: a call site whose pending registers savereg does not cover the way the inline code did (selq48case's stack layout, regat 0 with d0/d1 live) — L1 Unlikely / I3 Observable / E2 Reasoned → Plan` (the model test and the 48.16 `Select` tests cover each site; task 3.1).

### D5 The model and the fold

`exprarith` gets `uint32_t exprarith_q48_ffp(int64_t v)` (v the 48.16
value in units of 2^-16, the 48-bit range): the rule of D1, a C
transcription of the routine. It is the oracle of `libtest_q48` (as the
other 48.16 routines) and the fold's conversion: `p5encode`'s `case
T_FLOAT` takes it for a value of Quick class (`p->t.cls != T_FLOAT`, the
48.16 value already cut by the fold); a Float-class value keeps
`exprarith_q_ffp`. The fold's other branches are untouched.

`Point: the fold of a Quick-class value moves from "nearest" to the rule of D1 in the band (1.4 million of 2^31 values in the Quick range): a folded constant there changes its last bit — L2 Possible / I3 Observable / E3 Proven (the one-off count) → Decide` - part of Q1 (option A includes it; the user's "the fold giving the same bits").

### D6 Tests

- Host: `libs_qutofl` (`libs/tests/host/test_qutofl.cpp`) links
  `exprarith.c` and checks `exprarith_q48_ffp` of every Quick value
  (sign-extended) against `new_qutofl` and the original's model
  `ref_qutofl`; for wide values against a reference of the rule written
  independently (the original's way extended: the Float of the whole part
  rounded half up from 64 bits, then the `SPAdd` model with the fraction)
  over edges (every bit length of the whole part, the midpoints, the band,
  -2^47, 2^47 - 2^-16) and pseudo random values. `test_exprarith`: the
  values of the spec's scenarios.
- `libs_emulator`: `libtest_q48` (`libtest compilerlib`) runs `q48tof`
  against `exprarith_q48_ffp` over its edge pairs and random pairs, with the
  check of the kept registers (d2-d7, a0-a6).
- Model test `tests/blitz2/expr-q48-to-float.test.bas`/`.test.toml`,
  `fixed = 1289`, the port's cell only (a `fixed` test has no deviations;
  the originals compute these lines in Float, #1235). Cases: the issue's
  lines (`q1/b3+f0` $AAAA003F, `q1/b3+q1/b3` $AAAA0040, `-(q1/b3)` $AAAA00BF,
  `q1/b3+q1` $AAAA8041, `qn/b3+f0` $AAAB00C0, `qa*qb+f0` $C0000032), 1/65536
  and -1/65536, the band against a Quick variable (`(q256+qe)+f0` and `t.q`),
  wide values against the model (`ql*wm+f0`, `(lx+qh)+f0`,
  `(lx+q3h)+f0`, a whole part beyond 2^24), a constant against its variable
  form (`1.0/3+f0`, the band's constant expression), each call site (a
  48.16 `Select` with a Float `Case`, a Float `Select` of a 48.16 value,
  `NPrint` of a 48.16 value beyond a Long with a fraction, `ETC_TOFLOAT`
  where task 3.1 finds its expression), with and without runtime error
  checking. Run before the fix (task 3.1): the cases the issue names fail.
  The probe `a1289-probe.test.*` and `a1289-wide.test.bas` of the analysis
  are the source of the cases, not committed as such.

`Point: the model test as a port-only fixed test, without the originals' cells — L1 Unlikely / I1 Low / E3 Proven (tests/README.md: "fixed must have none" of deviations) → Monitor`.

### D7 PREV_INTENDED and the size gate

The fix commit names its results in
`openspec/changes/q48-to-float/prev-intended/3.1.txt` (the list of task 2.1,
checked again). The prev run uses `-DPREV_NOTLARGER=ON` with `PREV_GROW`
for the executables that grow (compilerlib copied whole), so a growth not
in the list fails. A list that differs from task 2.1's report by more than
the sites the report names stops the task.

### D8 One commit for the routine and its use

The routine, its library test, the compiler's call sites, the fold and the
model test go into one fix commit (`blitz2: convert a 48.16 value to a
float through compilerlib's q48tof`, `Fixes #1289`), as perf-fastpaths
task 2.1 added compilerlib's entries and their use together: the routine
alone would change every compilerlib program once more for nothing. The
model (task 1.1) and the perf loop (task 4.1) are commits of their own.

`Point: the routine and its use in one commit — L2 Possible / I1 Low / E2 Reasoned → Plan`.

### D9 Overlaps with the open work

Files two open changes would edit:

- `programs/blitz2/src/eval.c`: `word-const-compare` (#1298: `p5binpre`,
  `p5encode` - the same function as D5, its constant before the FFP
  branch), #1300 (`p5constresult`), #1299, #1301 (`constemit`,
  `byteconst`), `compiler-function-optimizer` (`afunction`, label
  references). D5 touches `p5encode`'s `case T_FLOAT` only.
- `openspec/specs/compiler/expression-types/spec.md` (the delta's three
  ADDED requirements; `word-const-compare` adds one beside #978's):
  no conflict at sync, both ADDED.
- `docs/blitz2/expression-types.md`: `word-const-compare` adds a section
  after #978's; this change edits the section on the 48.16 conversions.
- `docs/blitz2/deviations.md`: `word-const-compare` adds a #1298 row; this
  change edits the compilerlib row (line of `f2l`, `f2q`, `q48sat`).
- `tests/perf/budgets.txt`: other perf work may move budgets.

`Point: the order of this change and word-const-compare in eval.c/p5encode and the docs — L2 Possible / I1 Low / E2 Reasoned → Monitor` (whoever merges second rebases, as the coordinator's D6 of word-const-compare; no rule depends on the order).

### D10 Speed

The new code calls one integer routine instead of five mathffp calls and the
`getffpbase` call. Task 4.1 adds a perf loop `bq48.fqdivbaddf`
(`f=q/b+f0`, a 48.16 quotient below a Float sum) and tightens the budgets
that drop (`bq48.wwmulhaddz` among them), with two runs.

`Point: a perf loop and budget moves for a conversion that is not a hot loop in the measured programs — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`.

## Contradictions (rule 2; named, not resolved)

1. **"rounds once as `qutofl`" vs. `qutofl`'s rule.** The recorded rule
   (2026-12-09, "#1289 fix A ...") says the routine "rounds once as
   `qutofl`". `qutofl` does not round once to the nearest Float: it keeps
   the original's two-step result, which drops a fraction that has no bit
   inside the mantissa (`$01000001` -> 256.0, `$4000007F` -> 16384.0,
   0.99 of a unit of the last place). "As `qutofl`" and "rounds once
   (nearest)" give different bits for 1,398,016 positive Quick values. Q1.
2. **"the fold giving the same bits" vs. the fold's rule.** The fold rounds
   a Quick-class value to the nearest (`exprarith_q_ffp`); with the bits of
   `qutofl` for the variable form, the fold must change in the band (option
   A), or the routine must round to the nearest and differ from `qutofl`
   (option B). The spec's "A constant expression is computed like its
   variable form" allows a small difference ("a direction, not an absolute
   limit"), which would allow option C below too. Q1.

## Open question for the user

**Q1. The rounding rule of a 48.16 value converted to a Float** (the user
asked for "the rule beyond the Quick range" in the spec; the band within
the Quick range belongs to it).

- **A (recommended): `qutofl`'s rule for every 48.16 value; the fold
  follows.** In the Quick range the bits of a Quick variable; beyond it the
  same rule (a fraction with no bit in the mantissa dropped; from a whole
  part of 2^24 on that is "nearest" anyway); the fold of a Quick-class value
  takes it too. Consequences: variable form, Quick variable and fold equal
  everywhere; `x.f=(lx+0.75)+f0` with `lx.l=8388608` is 8388608.0, as the
  original's Float sum `SPFlt(l)+0.75` gives; folded Quick-class constants
  in the band move by one bit (count in task 2.1).
- **B: "nearest" everywhere; the fold stays.** The routine rounds once to
  the nearest Float. Consequences: fold and variable form equal; a 48.16
  subtree differs from `t.q=...: f=t` by one bit in the band (1.4 million
  of 2^31 Quick values), against the recorded "a 48.16 value in the Quick
  range converts as the Quick".
- **C: `qutofl`'s rule in the Quick range, "nearest" beyond; the fold
  stays.** Consequences: the routine as A inside, as B outside; the fold
  differs from the variable form by one bit in the band inside the Quick
  range (allowed by "A constant expression is computed like its variable
  form", which the user called a direction); two rules in one routine.
- **D: change `qutofl` to "nearest" too, then B.** One rule and one
  rounding everywhere; changes `f.f=q` against the original and the user's
  condition of 2026-11-30 (bit-identical with the original for all 2^32
  values), and floatquicklib's results.

Rating of A: what can go wrong is that the user prefers the single rounding
of B or C beyond the Quick range (8388608.75 -> 8388608.0 looks wrong to a
reader), or does not want folded constants to move in the band.
`Point: Q1 option A, qutofl's rule for all 48.16 values and the fold — L2 Possible / I3 Observable / E3 Proven (the one-off count and model: the band and the values above) → Decide`.
No option has I5: each changes results only as named.

The spec delta and tasks are written with A; task 1.3 adapts them to
another answer.

**Answered 2026-12-09** (round `first-release`, entry "q48-to-float: the
rounding rule; no website row"): Q1 "A: überall wie qutofl, Faltung folgt
(Recommended)" - every 48.16 value converts to a Float by `qutofl`'s rule,
also beyond the Quick range, and the fold follows it; `qutofl` itself
unchanged. D1, D5, the spec delta and the tasks stand as written (task 1.3
not needed). Q2 (a website row for #1289): "Nein, wie #1297
(Recommended)" - no website row.

## Findings

- Task 1.1: `exprarith_q48_ffp` gives the bits of `new_qutofl` and
  `ref_qutofl` for every one of the 2^32 Quick values sign-extended, and the
  bits of an independent reference of the rule (the original's way
  extended: the Float of the whole part from up to 64 bits, the Float of
  the fraction, the `SPAdd` model) for the edges of every bit length of the
  magnitude and 4 million pseudo random values per thread (`libs_qutofl`).
- Task 2.1 (reports/measurement.md): 434 executables differ (403 larger:
  343 by the routine alone, 22 that now link all of compilerlib), the CD
  129 of 724, `ted_ab` 3, one library file; no folded constant moves in
  the sets. Not foreseen: expected outputs (`t10_sort`, the site example
  type-system #8 and its page text) and three cases of two model tests
  hold the bug's values and change with the fix.
- Open checks of the design, as the scratch build answers them: `$D61B`
  is free (the build's `blitzlib numbers` check passed with the header
  `$d600,$d61c`); `evalexit`'s Float form of an untyped parameter needs no
  `getffpbase` mark (every mathffp call of the p5 code calls `getffpbase`
  itself; the intrinsic's Float path is a library's; programs that needed
  ffplib only for the conversion leave it out, all tests pass); the fold's
  value reaches `p5encode` cut to 1/65536 for a Quick-class value (the
  issue's `1.0/3+f0` gives $AAAA003F through `exprarith_q48_ffp`).
- Task 3.1: before the fix the model test `expr-q48-to-float` failed in
  five of its six cases, as the issue's table says (the issue's lines,
  1/65536 and -1/65536 as 0.0, a whole part beyond 2^24 one unit low, the
  band constant `(256+1.0/65536)+f0` as $80000149 where its variable form
  gives $80000049, the 48.16 `Select` with a Float `Case` and the reverse
  not matching); the case `band` passed already (256 + 1/65536 loses its
  fraction in the old sequence too). A minus sign of Quick class under a
  Float destination is the place of `ETC_TOFLOAT` (`x.f=-(q1/b3)`); the
  other operations at the top under a Float destination are computed in
  Float. With the fix all pass, without and with runtime error checking.
  The prev run against 4e04692b2 (main after the rebase): 436 executables
  differ (the measurement's 434 and the two compiles of the new test),
  403 grow, the CD 129 of 724, `ted_ab` 3, one library file
  (`compilerlib.obj` 3348 -> 3504 bytes); `blitz2-compiler` 212664 ->
  212780. The original's `cos_term` of `expr-tsr-const-point`
  (`$C8000044`) still differs from the port's new `$C8000F44`: its
  declared deviation stays.
- Task 4.1: `bq48.fqdivbaddf` (`fr=q/bd+f0`, `bd` a Byte) 1545.5 and
  1545.6 cycles in two runs, budget 1564; no other loop of `tests/perf`
  converts a 48.16 value to a Float, so no budget moves (no loop is more
  than 5 % below its budget). The perf executables have no prev
  comparison; the commit changes only `bq48.bas` and `budgets.txt`.
- Task 5.1: `docs/blitz2/expression-tree.md` does not describe
  `p5q48tof`; `tests/README.md` lists compilerlib's tokens only for the
  routines `bcompilerlib` times (q48tof is not one of them): the new loop
  is named in the description of `bq48`. A documentation commit; its
  results check against a prev build of task 4.1 was not run (no source
  of a result changes).
