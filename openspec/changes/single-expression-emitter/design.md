# Design

## Context

Motivation and the user's decision: proposal.md, "Why". The facts are the
analysis (decisions repository, `tasks/single-emitter-analysis.md`, measured
on 7f497488e; its data in `tasks/single-emitter-data/`). Main has moved to
4d0fef703 since (#1267: `stackcheck()` at every level of the pass's walks,
`exprtyping_isconst`, `p5point`, `p5shpoint` loop over the left operands);
the facts below were read again on 4d0fef703.

How an expression is compiled today (`docs/blitz2/expression-tree.md`, step
4a; `docs/blitz2/expression-types.md`, "Where the rules are in the code"):

- The build reads the expression, types it in reading order (`exprtype.c`,
  the errors and their order), uses the libraries at the original's moment
  (`tokuse`, `convprep`, `opprep`) and records the code as actions (`operate`,
  `doop`, `mixedop`, `cmplq`, `cmpconst`, `ownleft`, `negemit`, `notemit`,
  `cutact`, `rawcut`, `constemit`, ...). Two constant operands are folded
  when the code is written (`constfold`: in C from `foldnote`'s notes, else
  by running the generated code with `callregs`); "Division by Zero" of two
  constants is found by running the operands' code while the expression is
  built (`divzerobuild`).
- The typing pass (`p5begin` ... `p5end`, `eval.c` 5560-9080;
  `exprtyping.c`) records a tree beside it and, at the end of each
  evaluation, decides every operation's code (`exprtyping_type`). Where its
  decision equals the build's (`p5same`, `eval.c` 6416, called at 9002) the
  build's code stays; otherwise the pass rewrites the actions (`p5apply`,
  `p5bin`, `p5constapply`; it calls the build's `doop` and conversions
  through `p5doop`, `eval.c` 6905). Its own constants are folded exactly
  (`p5qval`: a rational from the digits; `cls_val` in `exprtyping.c`); a
  constant it cannot write keeps the build's code (`P5F_KEEP`, 8376).
- The pass refuses (`p5end`, 8943; `p5begin`, 5757): a tree deeper than
  `P5DEPTH` 64, more than `P5MARKS` 48 nested evaluations, an evaluation
  outside a unit, the inline assembler's operands (`constmode`, set only by
  `asmfixer`, `asmlibs.c` 344), `asked > T_FLOAT` (an address or a string
  asked for), `unk && asked`, a tree with a string (`p5hasstr`).
- Constant evaluations (`evalconst2`, `libcall.c` 1681: `#` constants, `CNIF`,
  `Data`, sizes, `SizeOf` operands; `cfetchmode`) build a unit in which the
  pass runs, write its code into a buffer of 1,024 bytes (`constpcat`,
  `main.c` 475) and run it; a library routine is allowed there only from a
  `LIBF_CONSTOK` library ("Illegal Constant Expression", `asmlibs.c` 1053;
  "Can't use this Library!" is only the comment at blitz2.s:5846).
  Correction of the analysis: it called `#const` and `CNIF` "constant mode
  (`constmode`)"; they are `cfetchmode`, where the pass already types, and
  `constmode` is the inline assembler's fixer. Both run generated code.

What the analysis measured (V1 = `p5same` off plus a scratch `&var` fix):
596 prev comparisons differ; values equal everywhere except the Quick
literals (W1: 3 tests); the pass's code is the same or better in most
sites and worse in W1-W5 (the table of the analysis, "Where the pass's path
is worse"); the compiler saving per step (proposal.md, "Impact").

The user's decisions that bound the design: D-003 (functional compatibility:
outputs, results, errors, runtime-error messages and line info, `?` label
addresses, `Data` are kept; identical executables are not a goal); D-032
(the hot path weighs; a hot-path loss outweighs a gain elsewhere); the round
entry of 2026-12-06 rule (1) (all slices before 2.10-c1; forms at least as
good as today's; literals folded at compile time, no superfluous library
calls); CLAUDE.md rule 3 (every changed result named per commit).

## Goals / Non-Goals

**Goals:**
- One emitter for numeric expressions: the pass's. The build reads, types
  for the errors, records the tree and the code of the leaves; it records
  no operator code.
- No measured form slower or larger than before (the benchmark program and
  the size gate as tests, before the first emitter change).
- Every value, error (message, line, order), runtime-error message and line
  info, `Data` value as before.

**Non-Goals:**
- Strings (D1).
- A change of a type rule (`compiler/expression-types` stays as it is
  except the added requirements).
- The `&var` typing (#1271, before this change), the stale type word of a
  printed string comparison (its own analysis and issue).
- A new optimisation beyond the forms named here (each later one is a
  change of its own, measured by the same gate).

## Decisions

Each decision gives the planning agent's rating (D-011, `catalog.md`);
"precedent" means step 1 of `process.md` answered it.

### D1. Strings stay on the build's path; a string comparison becomes a leaf

The pass has no string code, so for strings there is no second emitter to
remove; writing one would add code against the saving and change the string
code that the corpus covers. A string comparison inside a numeric expression
(`(a$=b$)+1`, `If a$<b$ AND x`) today sends the whole expression to the build
(`p5hasstr`); in slice 4 it becomes a leaf of the pass whose code is the
build's string comparison (a Word boolean), so that the numeric operators
around it are the pass's. That leaf is written after the analysis of the
stale type word (round entry rule (3)), whose cause lies in the same code
(a printed string comparison).
`Point: strings stay; the comparison leaf after the stale-type-word analysis — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`

### D2. A constant is written as its consumer's value (W1, W2 and the run-time conversions of both emitters)

At the exit of an evaluation (`p5exit`, `p5constapply`) and at an operand
whose conversion is a constant's, a folded constant is converted when it is
compiled, from the value the run-time conversion takes: a constant read by
its digits (Quick, 48.16, whole) from `p5qval`; a constant read as a Float
from its FFP value (cut towards zero for a Long, the saturation of `f2q` for a Quick);
a negated constant negated in that reading. This removes W1 (`q=0.9`: today's
`move.l #58982`, no `f2q` and no 2.5 KB of compilerlib), W2 (`f=0.5`), and
two run-time conversions both emitters write today (`l=1.9`: 195 cycles,
`f=-2.5`: 115; `bse.table`). The values are prescribed by
`compiler/expression-types` ("Only the Float reading of a constant takes its
FFP value", "A constant with a point under a Quick destination saturates")
and pinned by `bug_orig_compiler_quick_literal_exact`,
`bug_orig_compiler_quick_literal_wrap`, `blitz2_literal_q48_const` and the
new requirement's scenarios; the host test of the fold runs the literal
cases of the expression matrix against the run-time conversion's model.
`Point: a folded conversion differs from the run-time one for some literal — L1 Unlikely / I3 Observable / E2 Reasoned → Plan`

### D3. W3, W4, W5 in the pass

- W3: `p5bin`'s whole `Mod` takes `modpow2right`'s divisors and writes
  `p5modpow2` (`andi`), as `operate` does (`eval.c` 1700). In AB3 mode a
  `Mod` of two whole operands keeps AmiBlitz3's modlib
  (`compiler/fast-paths`, "Mod by a constant power of two": precedent).
- W4: the pass keeps `ELF_NARROW` (set by `p5idxnarrow` after `p5apply`,
  which clears it at `eval.c` 8552) and the Word operation (`BNF_WORDS`) of a
  later index; prescribed by
  `compiler/expression-types`, "The index code of a plain later index does
  not grow" (precedent; V1 violates it).
- W5: the library conversion of a left operand (`SPFlt` of a Long under a
  Float operation) is written at the end of the left operand, where
  `cutact`/`contcode` wrote it, not at the operation, so that no register
  is saved around it.
`Point: W5's placement needs a register the right operand uses — L2 Possible / I2 Medium / E2 Reasoned → Plan`

### D4. Constant folding without running code (slice 3)

- Whole and Quick operations: the pass's fold (`exprfold.c`, `exprarith.c`,
  `cls_val`) as today.
- Float operations: computed by calling mathffp.library (`SPAdd`, `SPSub`,
  `SPMul`, `SPDiv`, `SPNeg`, `SPFlt`, `SPFix`, `SPCmp`) through `MathBase`
  from C: the library the run code calls today, so every value is the
  same by construction. The fold reaches it through a small table of
  functions, so that the host tests of `exprfold.c` run with a C model of
  FFP (`tools/lib/exprmatrix/model.c`'s `ffp_*`, moved to `tools/lib` or
  shared). Rejected: an FFP implementation in the compiler (values equal to
  mathffp only as far as tests sample them; more code).
- An operation whose value depends on the library loaded (a Long or Quick
  `*` of lmullib, a Long or Float `Mod` of modlib; the port's, the CD's or
  AmiBlitz3's) is folded by the port's rule in C (`exprarith`: the product
  modulo 2^32, the floor Mod, a Float Mod by SPFix of both first), by the
  user's decisions of 2026-12-07 (round entries "single-expression-emitter
  5.4: constant Mod folding with shared code" and "...: the same for
  p5libmul (lmullib)"): the port's acidlibs are the reference; a build with
  the CD's acidlibs is supported without a promise of full compatibility;
  a folded constant Mod gives the original's result except where the port
  fixes the original modlib (#1197, #1198). Task 4.2 had called the loaded
  library's routine (`p5libmul`) and left a Long or Float Mod to the
  library at run time; task 5.4 replaced both.
- The checks a constant evaluation raises today stay where they are raised:
  the library use of a routine the code would call is still made in
  `cfetchmode` ("Illegal Constant Expression" for a library without
  `LIBF_CONSTOK`), "Overflow", "Division by Zero" and the type errors in
  reading order. A test of each, passing on main, comes first (task 4.1).
- "Division by Zero" of two constants (`divzerobuild`) is decided when the
  operator is built, from the value of the pass's subtree (its nodes exist
  while the expression is built), at the same moment as today: the first
  of two errors stays the first (`compiler/expression-limits`, "The first of
  two errors is reported").
- `evalconst2` and `asmfixer` take the root's folded value; no code is
  written or run. The constant code buffer (`constpcat`, 1,024 bytes) goes
  if nothing else uses it; `foldnotes` (1,024 bytes of the a4 area) goes
  with `foldnote`.
`Point: Float and library-dependent folds by calling the same routines — L1 Unlikely / I3 Observable / E2 Reasoned → Plan`
`Point: an error of a constant evaluation lost or moved — L1 Unlikely / I3 Observable / E2 Reasoned → Plan` (the inventory and its tests of task 4.1 come first; without them L2, Decide)

### D5. Trees of any length: the walks loop along the left operands (slice 4)

`compiler/expression-limits` prescribes that a chain of one precedence uses
no stack in proportion to its length (precedent); raising `P5DEPTH` with
the stack check would refuse the 1000-term sum. The right nesting is bounded
by the precedence stack (64 pending operators: "Precedence Stack Overflow");
the left spine is bounded only by the line. So every walk of the pass
(`exprtyping_classify`, `exprtyping_type`, `p5today` if it stays, `p5apply`,
`p5bin`, `p5lowmark`, `p5mixfloor`, `p5typewarn`, `p5hasstr`, ...) descends
the left spine in a loop (a parent link set while the tree is built, or the
link inverted during the walk: no memory in proportion to the length),
recurses only into right operands, and keeps `stackcheck()` at each
recursion. `P5DEPTH` then bounds the right nesting only. The deepest stack
use is measured again as #1267 did (`-fstack-usage`, `-fcallgraph-info` of
the LTO build) against `STACKRESERVE`.
`Point: the walks' restructuring — L2 Possible / I2 Medium / E2 Reasoned → Plan`

### D6. Nested evaluations, an address asked for, an unknown type

- `P5MARKS`: the marks move into the arena with the evaluation (one entry per
  nested evaluation, no fixed bound), or the bound is raised to the proven
  nesting limit (63 arrays nested in their indexes, step 3b of
  `expression-tree.md`) plus a margin; the implementer measures both by
  size and takes the smaller.
- `asked == T_ADDR`: the pass types the value as a Long (an address is a
  Long in every rule of `expression-types`).
- `unk && asked`: the inventory of task 5.1 names the statements; the pass
  takes them with `want = 0` and the type the build reports for them.
- Outside a unit: the inventory names the callers; each becomes a unit.
`Point: a fallback case not covered by the inventory — L2 Possible / I2 Medium / E1 Assumption → Plan` (E1: the inventory with a debug counter over the corpus, the CD and the tests raises it; it is task 5.1)

### D7. The libraries are used by the pass's decisions (slice 4)

Today the build uses the libraries of its own code (`convprep`, `opprep`,
`tokuse` at the original's moment) and the pass's code may call others
(`relockeep`); a library the build used but the pass's code does not call
is still linked. With one emitter the operator and conversion routines are
used where the pass decides them (`p5prep`); `convprep` and `opprep` keep
their checks ("Can't Convert Types", "Illegal Operator for Type") at the
same moment and stop using libraries. The order of the libraries in the
library area and of the relocations follows the pass (not observable,
changes executables: named); a library no code calls is no longer linked
(smaller executables).
`Point: library order and dropped libraries — L2 Possible / I2 Medium / E2 Reasoned → Plan`

### D8. The gate before the first emitter change

- `tests/perf/bench/bexpr.bas`: the analyst's `bse.bas` (its 14 loops) plus
  the better forms B1 (`l=-1`, a negated constant under a Long: `bse`'s
  `wneg`, kept) and B2 (`f=2*f1`, a constant left of a Float operation), `c=a2(1,jw*kw)` (W4's
  Word product), `w=w1 MOD 16`, `b=b1 MOD 16` (exist in `bmath`: not
  repeated). Budgets measured on main before slice 1 (two runs plus 1 %
  plus 3), targets from `perf-original` (the CD's compiler). A slice that
  makes a loop faster tightens its budget (budget rule, `tests/README.md`).
  The values of `bse.table` (analysis) are the expectation: a budget far
  from them is checked before it is committed.
- The size gate (`testing/previous-commit`, ADDED): the corpus runner's and
  `cdcmp`'s report line of a differing executable gives both sizes;
  `-DPREV_NOTLARGER=ON` fails a larger executable unless listed in
  `PREV_GROW`. Each slice runs with it on; a growth is listed only with its
  cause in the slice's report and the commit message (a form that the
  benchmark shows faster may cost bytes: D-032 weighs it, a growth without
  a hot-path gain is a defect of the slice). The analyst's classification
  of sites (`tasks/single-emitter-data/scripts`, outside the repository,
  disposable) is repeated for the reports, not made a test.
`Point: the size gate as permanent infrastructure — L2 Possible / I2 Medium / E2 Reasoned → Plan`
`Point: bexpr budgets move with the code layout — L2 Possible / I1 Low / E2 Reasoned → Monitor`

### D9. Slices, prev comparisons, originals

- Slice 0 (#1271) is merged before slice 1; slice 1's base is main after it.
- Slice 1 changes only the executables whose expressions the pass writes
  today; its patterns are verified with a scratch build that forces
  `p5same` off (not committed), as the analysis did: the benchmark loops of
  the pattern within their budgets, the literal and index tests pass.
  `Point: slice 1 verified on a scratch variant — L2 Possible / I1 Low / E2 Reasoned → Monitor`
- Every slice that changes executables names them by rule 3: the list the
  run prints (`prev differs in: PREV_INTENDED=...`) in the commit message
  and in `prev-intended/sliceN.txt` of this change (D-028), passed with
  `-DPREV_INTENDED`; no `ON` (an unlisted difference must still fail).
  Precedent: CLAUDE.md rule 3, `tasks/1240-endfunction-prev-intended.md`.
- The originals comparisons judge outputs and errors only, not executables
  (`tests/README.md`, "Corpus"; spec `testing/original-comparisons`), so
  no originals expectation changes with an executable; `originals` runs
  once per slice to show it (correction of the analysis, which expected a
  rework). `bug-orig` runs per slice: an open test that turns FIXED stops
  the slice (proposal.md).
- Tests that pin code bytes (`blitz2_array_index_code`, the fast-path code
  tests, `ab3_cli`'s `SAME` pairs and `HUNKS` layouts) are checked per slice;
  a pin changes only with the slice's named reason.
- Full acceptance (D-026) once per slice batch before the push: clean
  rebuild, `all`, `bug-orig`, `originals`, and `perf` (D-032).

### D10. Order against the other changes (the user's, Q1)

Files this change and another open change both edit:

- `compiler-static-library`: group 1 moves the large a4 data
  (`arena` 7,728 in `exprtree.c`, `foldnotes` 1,024, `p5stk` 768,
  `operators` 832 in `eval.c`) to `__far` bss or `const`; group 2 splits
  `main.c` (`begin`, where `constpcat` is allocated) and renames 20 symbols;
  group 3 switches every port cell of the runners to `tedstub-c` (the prev
  comparisons this change relies on); its tasks forbid any result change
  and compare each group with the commit before it.
- `acidlibs-on-demand` groups 2-7: `asmlibs.c` (`uselib3`/`uselib3a`, the
  `cfetchmode` branch D4 keeps), `libcall.c` (other functions than
  `evalconst2`), `main.c`; its tasks forbid any result change, and 7.1
  compares with the commit before group 2; its 3.1 keeps the
  `LIBF_CONSTOK` libraries resident, which D4's calls still need.
- `compiler-function-optimizer`: `eval.c` `afunction` and label references
  (not scheduled).
- `perf-hot-path-coverage`, `original-products-commands`,
  `console-break-option`: `tests/perf/budgets.txt` (lines appended per
  program; textual conflicts only).
- The pending compiler stack measurement (round entry "The compiler stack
  size after #1267: 32 KB unless a real source needs more"): D5 changes the
  stack profile of the pass (Q3).

Options (Q1): (a) before compiler-static-library; (b) after it, before
acidlibs-on-demand groups 2-7; (c) after acidlibs-on-demand groups 2-7,
before the first-release packaging; (d) after compiler-static-library,
in parallel with acidlibs-on-demand groups 2-7. Recommendation (b), reasons
in "Questions for the user".

### Saving (E2 for the removals, measured by the analysis as upper bounds; E1 for the additions)

| Slice | Removed (blitz2, LTO) | Added (E1) | Data | Net |
|---|---|---|---|---|
| 1 | 0 | +0.3 to +0.8 KB (W1-W5) | 0 | +0.3 to +0.8 KB |
| 2 | -1,480 (S1), -220 (`p5today`, if dead) | 0 | 0 | -1.5 to -1.7 KB |
| 3 | -2,764 (fold) | +0.4 to +0.8 KB (FFP and library calls, the build-time zero check, the asm fold) | -1,024 a4 (`foldnotes`), -1,024 heap (`constpcat`) | -2.0 to -2.4 KB code, -2 KB data |
| 4 | -1,360 (mixed), -756 (small) | +0.8 to +1.5 KB (loops of the walks, the leaf, the marks, the library use) | 0 to +0.2 KB | -0.6 to -1.3 KB |
| all | -6,580 | +1.5 to +3.1 KB | -2 KB | about -3.5 to -5 KB code, -2 KB data |

Against the gap of 23-28 KB after compiling (acidlibs-on-demand, "Expected
saving"): about 5.5-7 KB of free memory, 20-30 %. Each slice measures its
figure (`m68k-amigaos-size` of `blitz2`, `blitz2-ab3`, and after
compiler-static-library `ted`) and writes it into `reports/sliceN.md` and
its commit message; the integration measures the free memory (`memdrv` of
acidlibs-on-demand task 6.1, if present).

### Effort

18 implementer tasks (tasks.md), each one to two implementer runs; slices 3
and 4 carry most of it (high effort, high risk by the analysis). Four
batches with a full acceptance (slices 1+2 may form one batch, then 3, 4,
the integration), each 20-25 minutes plus `bug-orig`, `originals`, `perf`.
Estimate (E1): about the size of compiler-static-library plus half again.

## Risks / Trade-offs

- [A value changes in a corner the tests do not reach] → D2, D4 by the same
  routines or the spec's readings; the expression matrix (40,561 cells), the
  corpus with and without runtime error checking, the CD tables (result,
  line, message of 724 sources in both modes) per slice.
- [An error moves or disappears] → task 4.1 first (tests of every error of a
  constant evaluation and of the "first of two errors" cases, passing on
  main); `exprtype.c` and the checks of `convprep`/`opprep` stay.
- [A form gets slower or larger] → D8's gate before slice 1.
- [The stack profile changes with D5] → measured as #1267; Q3.
- [600+ executables change shortly before the release] → Q1 (b) puts the
  change before acidlibs-on-demand groups 2-7, leaving those and the
  packaging as soak time.
- [The saving falls short of the upper bound] → measured per slice; the
  criterion's other levers (acidlibs-on-demand, the library rounds, the
  stack) are unchanged.
- [An open bug-orig test changes] → the slice stops (proposal.md).
- [Merge conflicts in `eval.c` with other work] → the eval.c line (task
  decision 2026-11-22): other changes that touch `eval.c` wait or join it.

## Migration Plan

Slices in order, each merged and accepted on its own (D-026). A slice that
fails its gate is not merged. Rollback: revert the slice's commits; no file
format and no saved file changes.

## Questions for the user (Decide)

Answered by the user on 2026-12-06 (rounds/first-release, entry
"single-expression-emitter: Q1-Q3"): Q1 (b), Q2 (a), Q3 (a). The options
are kept below for the reasoning.

**Q1. Where the change goes in the order of the first release.** The user's
order is compiler-static-library, then acidlibs-on-demand groups 2-7, then
the packaging (round entry "compiler-static-library: Q1, Q3, Q5, Q7").
- (a) Before compiler-static-library: its group 1 waits; both edit the
  a4 data and `main.c`; the push that waits for the full acceptance with
  csl group 1 (round entry of 2026-12-06) waits longer.
- (b) After compiler-static-library, before acidlibs-on-demand groups 2-7
  (recommended): the two "no result change" changes keep their own
  comparisons across their groups; the ~600-entry lists are made on the
  runner form of csl group 3; the memory measurement of acidlibs task 6.2
  sees the final compiler and judges the criterion once; the riskiest
  change lands earliest. Cost: acidlibs groups 2-7, the main memory lever,
  start later by the emitter's duration.
- (c) After acidlibs-on-demand groups 2-7: acidlibs first, the emitter last,
  about 600 executables changed right before the packaging (the analysis'
  warning); the memory figures measured twice.
- (d) After compiler-static-library, in parallel with acidlibs groups 2-7:
  fastest; every merge compares only with its predecessor, acidlibs 7.1
  needs the emitter's lists or per-group comparisons (an edit of that
  change), and the two compete for emulator slots.
`Point: order (b) — L2 Possible / I4 High / E2 Reasoned → Decide`

**Q2. `?` label addresses (D-003).** D-003 lists "label addresses taken with
`?`" as observable; every slice changes code size, so the distance between
two labels (`?b-?a`) changes, as after every earlier code change (perf-fastpaths,
type-system-rework). The brief's "`?` label addresses unchanged" cannot
hold for any slice.
- (a) Read D-003's item as: `?label` gives the label's address in the
  compiled program (recommended; the array-index test pins it and is
  adjusted per slice).
- (b) Keep label distances: not possible with any change of code size;
  the change would stop.
`Point: reading of D-003's ? item — L2 Possible / I3 Observable / E2 Reasoned → Decide`

**Q3. The compiler stack measurement and slice 4.** The round entry of
2026-12-06 measures whether the CD and Aminet sources compile with a
32 KB stack. Slice 4 makes the pass take long chains and deep nesting; its
walks have other frames than the build's code.
- (a) The measurement stays as decided now; slice 4 repeats it with the
  decided size and stops if a source no longer compiles (recommended).
- (b) The size decision waits until after slice 4.
`Point: stack after slice 4 — L2 Possible / I3 Observable / E2 Reasoned → Decide`

## Contradictions (rule 2, named, not resolved)

- The brief's "`?` label addresses unchanged" against any code change: Q2.
- compiler-static-library's and acidlibs-on-demand's "no result change"
  across groups against an emitter slice merged in between: Q1.
- The analysis expected the originals expectations to be reworked; the
  originals comparisons judge outputs only (D9): none expected.
- The analysis named `#const`/`CNIF` "constant mode (`constmode`)"; they are
  `cfetchmode` (Context).
- The analysis: "the build's typing stays for the errors and the library
  order"; D7 moves the library use to the pass (the errors stay).
- The delta `compiler/expression-types`, scenario "A literal with a point
  under a Long destination", says `m.l=-1.9` is -2 "as before"; the
  previous compiler gives -1 (FFP 1.9, SPNeg, f2l cut towards zero:
  measured on 90a189c6f), and the requirement's own text ("the value the
  run-time conversion of the previous compiler gave") gives -1. D2's
  "floor for a Long" is the same slip: a Float is cut towards zero. Task
  2.1 keeps -1 (D-003). Corrected by the user on 2026-12-07 (round
  entry "single-expression-emitter: the -1.9 scenario of the spec
  delta"): the scenario and D2 say -1.

## Findings of slice 1

- Task 2.1 (D2). Where the pass writes a folded constant whose value a
  wanted type takes (`p5end`), it writes that type's value
  (`p5constset`): a literal with its minus signs by `exprarith_lit_conv`
  (to a Quick its digits, #1250; to a Float its FFP value; to a whole type
  a Float-class literal cut towards zero, a Quick-class one rounded down),
  any other constant as its run-time conversion gives it
  (`p5constconv`), and a Float-class constant the build reads as a Quick
  by the build's own fold (`p5constbuild`, `p5buildval` now reads a
  literal under a Quick by its digits: `q=1-32767.9999` is $80010007).
  Only where the value fits the wanted type (else the conversion, and the
  overflow check of runtime error checking, stay), not in a constant
  evaluation (`cfetchmode`). With `p5same` still present the pass also
  takes a literal whose build code has run-time work left (a minus sign
  or a conversion to or from a Quick or a Float: `p5litbuild`), with the
  build's value; that is the commit's change (`l=1.9`, `f=-2.5`, `l=-1`
  one move each). `p5constapply` no longer keeps the build's code of a
  negated literal (B1 inside an operation).
- With `p5same` off two values of folded non-literal Float-class
  constants under a Quick still came from the pass's FFP reading and
  differed from main (`q=0.1*3`: $4CCC against main's $4CCB,
  `q=30000.3+0`: $75304D00 against $75304CCC), both the build's reading
  in main; `p5constbuild` gives main's values. Not covered by a test
  before; `const-consumer` and the host test cover the literals only.
- Task 2.2 (W3). `p5bin`'s Mod of whole numbers by a constant 2^k or
  -2^k (`p5modpow2whole`, the range of `modpow2right`, never in AB3 mode)
  is `p5modpow2`'s andi; the divisor is not loaded (the build loads it in
  front of its andi), so the pass's code is 6 bytes shorter than main's
  build code: with `p5same` off bmath.lmod16 49.0 (main 63.0), bmod16
  39.0 (45.1), wmod16 33.0 (40.9), bexpr.lmod256 50.7 (61.1). The AB3 Mod
  tests are not built (AB3 mode suspended); `ext_modpow2` keeps modlib
  there.
- Task 2.3 (W4). A later index without runtime error checking that the
  pass writes is narrowed as `idxnarrow` narrows the build's
  (`p5idxnarrow`, after `p5apply` in `p5end`, also under `ETC_FLOOR`: a
  Quick element): one constant whose code stays the build's gets
  `ELF_NARROW` (move.w), one Byte, Word or Quick element is fetched with
  `ELF_CONV | ELF_NARROW` (no ext.l, a Quick's clr.w and swap only) and
  is the Long the index is taken as. `p5bin` passes the build's
  `BNF_WORDS` to `doop` for a Long * or / of two Word-range operands
  (`p5wordval`): muls.w and divs.w inline. `p5apply` still clears
  `ELF_NARROW` of a leaf (the flag is set only after it, by
  `p5idxnarrow`; that is how the design's "keeps" is done). On the commit
  no executable changes (the pass writes no later index today: empty
  list). With `p5same` off `blitz2_array_index_code` passes and idx2* are
  main's values (idx2w 446.9 -> 307.5).
- Task 2.4 (W5). In `p5bin`'s general path a Float operation whose left
  operand is a whole number or a Quick (in one register) gets that
  operand's conversion as an action of its own after the left operand's
  last action (`p5convafter`, `p5lconvact`; decided at the preparation,
  the libraries recorded there): before the right operand is loaded, so
  no movem around SPFlt or the Quick's routine. The operand keeps its
  type (`P5F_CONVED` tells `p5operands`): a first try that set the
  operand's type to Float turned a Quick Mod operand into the Float Mod
  (`expr-constmod-larger` grew by 112 bytes, caught by the size gate).
  With `p5same` off bexpr.lmulf 987.6, qaddf 607.2, bmath.fndiv 2760.4
  (main's values) and the expression matrix passes.
- Task 2.6 (Pi). `Pi` is the only constant token the build folds that
  the pass did not take as a constant (`SizeOf`, `On`, `Off`, `#name`,
  `$` and `%` already come through `p5constleaf`): `fetchpi` makes it a
  constant of the pass (`p5pileaf`), its FFP value, marked `flt` in
  `exprtyping_node`: a Float beside every operand, never a Quick beside
  one (`cls_of`, `cls_pc`), as the build fetches it. A folded subtree
  with `Pi` is written by the pass from the build's FFP value
  (`p5ffpbuild`: mathffp's routines called in the compiler for each
  Float operation, a whole operand converted by SPFlt, a Quick one
  exactly; the other nodes by `p5buildval`; `p5pifold` in `p5encode` and
  `p5constkeep`), not kept as the build's code. A first try kept the
  build's code (`P5F_KEEP`): its `constfold` writes the operands' code
  before it takes it back, which near the end of a program raises
  `bigpc`, and the code area of the executable is sized by `bigpc` (zero
  bytes before the strings): SCROLL.BB2 +36 and LINE_TORUS6.BB2 +68
  bytes against main, though their code was shorter. The same padding
  follows every constant fold near the end of a program in main (and in
  the original, whose fold runs the code the same way); only the folds
  with `Pi` avoid it now. On the commit `l.l=Pi` and the other lone `Pi`
  under another type are one move (expr-leaves), and the folds with `Pi`
  the build computed at run time (`eh=2*Pi` under a Quick, `Pi/180`
  beside a Quick) are one move.
- Task 2.6 (the other forms). The worse sites of slice1.md for the Word
  arguments of a library call (expr-libcalls), `expr-pair-call` and the
  index conversions with runtime error checking are sites of the
  analysis's pairing, not losses: `r=1+(2+(3+(4+(5+Len(a$+"d")))))` is
  five `move.w #K ; ext.l` (the `ext.l` at the additions) in main and
  five `move.l #K` with `p5same` off (30 bytes and 60 cycles both);
  `l1=q1+(q2+q4*Abs(q5*q6))` converts the three Quicks before the call
  (W5) instead of after it (seven calls both, 8 bytes and one movem pair
  fewer); in an index the left operand's `ext.l` is written after the
  right operand's load (the same instructions). The addendum of
  reports/slice1.md counts them per program.
- Found in task 2.6: a program compiled under volamos folds a comparison
  with `Pi` (`If Pi>3.14`) wrongly in main (`constfold` runs the
  comparison's code through `callregs`; cause in volamos not analysed); compiled in the emulator
  the same compiler gives the right value, as the originals 1.95 and 2.10
  do. With task 2.6 the pass folds it (exactly), so the executables no
  longer depend on it; the difference of volamos is reported, not
  changed here.
- Task 2.7. The three remaining size-only forms of the 2.6 addendum are
  sites of the analysis's pairing, not losses; the task changes no code.
  A Quick taken as a Long (expr-tsr-div-beside-quick) is the same
  `clr.w ; swap ; ext.l` after the right operand's call instead of before
  it; the further `movea.l ffpbase,a6` is the load SPNeg made, now at the
  next FFP call because the negated constant is folded (one call fewer
  per expression, the same number of loads of `a6`); the SPFlt before
  the operand loads (compiler-quick-long-arith) is W5's conversion at the
  end of the left operand, 8 bytes and a saved register fewer. Every
  program with one of them is smaller or the same with `p5same` off
  (reports/slice1.md, task 2.7 addendum).

## Findings of slice 2

- Task 3.1. Without `p5same` the pass writes every expression it takes;
  only `p5same`, `p5eq`, `p5eqbin`, `p5result` and `p5lossless` became
  dead. `p5consteq`, `p5constlowered`, `p5raised`, `p5constmodfrac`,
  `p5todaybin` and `p5today` stay: `P5F_KEEP` (`p5constkeep`),
  `p5constbuild`, `p5buildval` and `p5ffpbuild` use them (they go with
  `P5F_KEEP` in task 4.2; tasks.md changed by the coordinator). Two forms
  grow and are slice 3's (`PREV_GROW`, the user's decisions of
  2026-12-07): the whole constant converted at run time
  (expr-tsr-destination, expr-tsr-shift-top, +4 bytes) and `Not` of a
  constant, which `exprtyping_isconst` does not count as a constant, so
  `a = 3-Not 0` is `move.l #3 ; move.l #0 ; not.l ; sub.l` where the
  build's `constfold` wrote `move.l #4` (expr-build +8, -runerrs +12).
- Task 3.2 (#1285). `p5bin` writes a whole `/` by a constant 2^k (a
  Byte up to 2^6, a Word up to 2^14, a Long up to 2^30) as `tst`,
  `bpl.s`, `addq`/`addi` of 2^k-1, `asr` (`p5divshift`; a shift over 8
  bits as `asr #8` and the rest, a Long by 16 or more `swap ; ext.l`
  first: no scratch register, also when the dividend is in D7), the divisor
  not loaded (as `p5modpow2whole`'s Mod); a Long `/` of a value of the
  Word range (`o->fast`, or a Byte or Word operand: the typing gives a
  Word by a constant under a Long destination the type Long without
  `o->fast`) by a constant of the Word range other than 0, 1 and -1 is
  `divs.w ; ext.l` (`p5divwordconst`). Both behind `ext_modpow2` (AB3
  mode keeps the library division). The shift of a Word by 2^k with
  k >= 4 is 10 bytes against the build's `move.w #K ; ext.l ; divs.w` (8
  bytes), about 30 cycles against 150: FUN_EXAMPLE9 (`ox/16,oy/16,oz/16`
  in its per-object loop) grows by 8 bytes, a `PREV_GROW` entry by the
  user's choice (2026-12-07). The original compilers give the values of
  `expr-divpow2` except where they convert a variable divisor 65536 to a
  Quick under a Quick destination (0, "Division by Zero").

## Findings of slice 3

- Task 4.1 (reports/constants.md). A constant evaluation may use only
  the libraries with `LIBF_CONSTOK` (lmullib, ldivlib, floatquicklib):
  every Float operation (mathffp's library), a whole `Mod` (modlib) and
  a 48.16 operation (compilerlib) is "Illegal Constant Expression", so a
  constant evaluation computes whole numbers only; the Float folds are
  those of expressions (`constfold` of the build's code the pass keeps,
  `P5F_KEEP`). The message is "Illegal Constant Expression", not
  "Can't use this Library!" (D4 and the spec delta's scenario quote
  the comment at blitz2.s:5846); the spec delta's scenario "A constant
  computed in Float" (`#c=1.5*3`) is that error with the previous
  compiler, not a value. Corrected by the user's choice of 2026-12-07
  (round entry "single-expression-emitter slice 3: constpcat, spec slips,
  Division by Zero"): D4 and the delta describe the previous behaviour;
  a Float value in a constant evaluation is the extension #1286. A product of
  two constants beyond 32 bits depends on the loaded lmullib only in an
  operand of the inline assembler (`constmode`: the build's code run;
  the CD's lmullib gives 1603272705 for `196608*30000`); a `#` constant
  and an expression give the product modulo 2^32 with either library.
  `Data` takes one literal and is no constant evaluation.
- Task 4.2 (D4). The build's fold is gone (`constfold`, `foldnote`,
  `foldregs`, `foldoperands`, `foldnotes`, `foldat`, `overchks`,
  `foldmodtrap`; the notes branch of `divzerochk`, which runs the
  divisor's code until task 4.3). Where the pass took the build's code of
  a folded constant (`P5F_KEEP`) it now writes the value that code gave,
  computed in C: `p5buildval` (whole and Quick: exprfold on the build's
  decisions; a product of lmullib beyond the Long range by the routine
  of the library the compiler loaded, `p5libmul` through `tokeroutine`;
  #1219's Quick Mod by a divisor below 1 is 0; Not) and `p5ffpbuild`
  (Float: mathffp's routines through `MathBase` by the fold's FFP table,
  `exprfold_ffp`, whose host test runs the matrix model's FFP,
  `em_ffp_*`, against the values measured in the emulator). The build's
  code stays (`P5F_BUILD`, the renamed `P5F_KEEP`) for a lone constant
  (its leaf's code, `constemit`: no fold) and for a kept subtree with an
  operator the build does not fold (`BNF_NOFOLD`, `p5nofold`: a Long or
  Float Mod), whose other folds `p5foldbuild` makes: a Long Mod is
  modlib's when the program runs, and the CD's modlib gives other values
  (`compiler-expr-1235-dl-b-01`, `-pl-b-01` with the CD's libraries: a
  first try wrote the port's floor Mod there and their declared
  deviations no longer held). The decision which value is taken
  (`p5constkeep` with `p5consteq`, `p5constlowered`, `p5raised`,
  `p5constmodfrac`, `p5today`, `p5todaybin`) stays: it keeps the values
  of the previous commit (#1250's Quick reading of a Float-class
  constant, the build's FFP fold), so these are not removed (tasks.md:
  "if nothing else uses them"). A scratch probe on 66b88852f (an error
  where `constfold` met a kept subtree whose value `p5buildval`/
  `p5ffpbuild` do not know) found none over the 561 prev comparisons and
  the CD sources.
- The evaluations the pass refuses had their folds from `constfold`
  too: in the tests `expr-build`'s `arr(3+4,1+1) = 9` and `expr-stack`'s
  sums of 3000 constants (deeper than `P5DEPTH`), and every operand of the
  inline assembler (`compiler-copyconst-limit`'s operand of 131 terms was
  "Expression too Complex" without the fold: its code no longer fit the
  constant buffer). `p5foldbuild` folds them from the pass's tree at
  `p5end`'s refusal: each largest subtree of operators of two constants
  (`BNF_FOLD`) one move of the build's value. The pass now records the
  tree of an assembler operand (`constmode`) and refuses it at `p5end`;
  `p5takesconst`, `p5relaxbin` and `p5relaxnot` stay off there, so its
  errors keep their place. The walks along a chain's left operands are
  loops (`p5today`, `p5nopall`, `p5foldbuild`, `p5nofold`; `p5foldchain`
  computes a chain's values from its bottom with the left links turned
  on the way down and back on the way up, and `p5buildval`/`p5ffpbuild`
  keep each node's value). A first try took an array of the chain from
  the arena (`exprtree_alloc` of 12 KB, more than a block): it wrote
  behind the block, and the driver of `expr-stack` crashed (vector 5)
  when it ran after its compile in the same session.
- Not of a constant is a constant of the pass (`p5const`, used by
  `p5folded`; its value by the classes, `exprtyping_constvalue`):
  `a = 3-Not 0` is `move.l #4` again (expr-build, slice 2's
  `PREV_GROW`). A whole constant beyond the Quick range under a wanted
  Quick is written wrapped (the `swap ; clr.w` of the run-time
  conversion) where that conversion has no overflow check (runtime error
  checking with overflow checking keeps it): `fq{1 LSL 16}`,
  `yq.q=1 LSL 16` (expr-tsr-destination, expr-tsr-shift-top).
- The zero padding behind the code that the fold's run left near a
  program's end (`bigpc`, slice 1's finding of 2.6) is gone, e.g.
  expr-stack's driver 58,040 -> 34,048 bytes.
- Task 4.3. "Division by Zero" of a `/` or `Mod` of two constants is
  decided in `binopbuild`, where `divzerobuild` ran the operands' code
  (before what is read after the operator: the first of two errors stays
  the first), from the right operand's subtree of the pass (`p5divzero`:
  the build's value, `p5buildval`/`p5ffpbuild`, converted as the
  operation converts its divisor before it divides; nothing written or
  run). `divzerobuild`, `divzerochk` (and its second check when the code
  is written), `emitkeep`/`emitback`, `operate`'s and `mixedop`'s
  `zeroonly` and `foldfrom` are gone. The operands of the inline
  assembler have the pass's tree since task 4.2, so `MOVEQ #1/0,d0` is
  still "Division by Zero". Without a tree (more than `P5MARKS` nested
  evaluations, `P5STACK` pending nodes) a division of two constants by 0
  is not reported when the program is compiled; it divides when it runs
  (not reached by any source of the sets).
- Task 4.4. A constant evaluation (`evalconst2`: `#` constants, CNIF,
  `~` constants, sizes, Dcb, Ds, SysJsr, ...; `evalconst3` from
  `asmfixer`) builds its unit and takes the value the typing pass knows
  (`p5constresult` at `p5end`: the root written as one constant, a lone
  constant's leaf, the build's value of a tree the pass refuses - an
  assembler operand's minus sign -, or the classes' value of a constant
  the pass's code computes, a shifted constant with a point, where it is
  a whole number), widened to the Long as the code at the evaluation's
  end widens it (`ext`, `quicktolong`'s floor, `SPFix`'s cut); the unit
  ends without its code (`unitdrop`): nothing is written or run.
  `numfloat` stays the last number's, as the code left d6. Where the pass
  does not know the value the code is still written into `constpcat`
  and run; a probe (an error on that path) met it in no source of the
  prev comparisons (563) and the CD, so `constpcat` and that path stay as
  a fallback no tested source reaches (tasks.md: "removed if unused"; it
  is not unused). The library checks ("Illegal Constant Expression") are
  made while the expression is built and stay where they were; the
  values of const-eval, const-eval-errors and lmullib-cross-swap
  (the assembler's product with the CD's lmullib is 1603272705 through
  `p5libmul`) are unchanged, and no executable of the prev comparisons
  differs.

## Findings of slice 4

- Task 5.1 (reports/fallbacks.md). Over the 4,389 compiles of `ctest
  --preset all` and `bug-orig` (the CD, the corpus with and without
  runtime error checking, the site examples, the tests) the pass refuses
  the assembler's operands, string expressions, a string comparison in a
  numeric expression (3,307 evaluations), chains deeper than `P5DEPTH`
  (34) and a literal beyond its range (an FFP value from 2^60 on or below
  2^-60, which `p5ffpq` cannot hold as num/den: 36, the mark `bad`). The
  other refusals cannot occur: more than `P5MARKS` nested evaluations and
  a `P5STACK` overflow (an evaluation nests only as an element, the build
  allows 31 pending elements: 30 nested arrays compile, 31 are
  "Expression too Complex"; D6's "63 arrays nested in their indexes" does
  not hold), an evaluation outside a unit, `asked == T_ADDR` and `unk &&
  asked` (no caller). `constpcat` is reached by no compile of the sets;
  it is reached by the literal beyond the pass's range in a constant
  evaluation (const-eval, case beyond_pass: the value 0 with the port and
  the original compilers).
- The test of a constant "Division by Zero" without a pass tree cannot
  take the route tasks.md and the round entry of 2026-12-07 name (more
  than `P5MARKS` nested evaluations or a `P5STACK` overflow: not
  reachable); it takes the literal beyond the pass's range, which leaves
  the evaluation without a tree (expr-div0-notree, label `bug-port`:
  `x.f = 5000000000000000000.0 + 1/0` compiles without an error; in a
  constant evaluation the literal's operator is a Float operation,
  "Illegal Constant Expression" before the division, as with any Float
  literal). So task 5.2 gives that literal a tree, beside the walks
  and the marks.
- Task 5.2 (D5, D6). Every walk of the pass over a tree loops along the
  left operands and recurses only into right ones: the predicates and
  the walks without a result (`has_quick`, `has_qcls`, `has_point`,
  `shifts_point`, `has_point_operand`, `counts_whole`, `q16_wide`,
  `fastpaths`, `clear`, `cls_clear`, `cls_mark`, `p5hasstr`,
  `p5relaxed`, `p5pattern`, `p5wideok`, `p5constmodfrac`,
  `p5constlowered`, `p5lowset`) as plain loops (their result does not
  depend on the order); the walks with a result per node (`cls_val`,
  `cls_of`, `wb_need`, `exprtyping_isconst`, `typed`, `frac_value`,
  `p5apply`, the build's values `p5buildval`/`p5ffpbuild` through
  `p5foldchain`) go down the left operands and come up by the link
  `up` each walk sets on its way down (a node's parent: every walk sets
  the same), each node's part before its left operand and the part
  after it split (`typed_pre`/`typed_post`, `frac_pre`/`frac_post`,
  `p5applypre`/`p5applypost`, `cv_node`, `cls_node`), what the part after
  needs kept in the node meanwhile (`fr`), so that the order of
  everything done is the recursion's. The right operand is computed in
  the walk's own loop, so the recursion per right operand is one frame
  of the walk. Three walks keep their result per node: `cls_of` (the
  class of a node for the arguments it was reached with, `cgen` per
  classification: `cls_mark` asks for every node, which made the
  classification quadratic in the length), `wb_need` (`wbn`, per
  `exprtyping_type`) and `exprtyping_isconst` (`isc`: a subtree does not
  change once built). `P5DEPTH` counts the nesting of right operands
  (`p5binop`: the left operand's depth, the right one's plus 1), so a
  chain of any length is the pass's: `sum.l=` 1000 terms (expr-limits
  chain_1000) and 3000 constants (expr-stack chain_3000) have the same
  code as the build's, a sum of 3000 Quick terms with a Float factor
  (expr-limits quick_chain_3000, new) is the pass's 48.16 sum, 59,990
  (the spec delta's scenario; the build's code of the previous commit,
  126,404 bytes of executable against 72,500, did not end within 60 s in
  the emulator).
- `P5MARKS` and `P5STACK` stay as they are (task 5.1: 30 nested
  evaluations and 33 pending nodes at most, against 48 and 192); D6's
  two forms (the marks in the arena, a bound raised to the proven limit)
  are not needed, both would cost code.
- A literal beyond the pass's num/den (task 5.1) is a node of the tree:
  a Float constant whose exact value the classes do not know (`den` 0:
  every fold with it is "not known", so its value is the build's FFP
  value, `p5constkeep`); `x.f=5000000000000000000.0+1/0` is "Division by
  Zero" again (expr-div0-notree, no longer `bug-port`), and the corpus's
  `f=9E+18` (t40_print) is the pass's (8 bytes smaller).
- The stack (#1267's method: `-fstack-usage -fcallgraph-info=su,da` of
  the LTO link of `blitz2-compiler`): per right operand the walks take
  `typed` 136 bytes (148 before), `cls_val` 132 (456), `p5apply` 36
  (156), `cls_of` 116 (116), `frac_value` with `frac_side` 152 (136);
  `typed_bin`, `cv_node` and `p5applypost` have a check of their own
  (frames that are no longer part of the walk's level), so the deepest
  path below a check of the pass is the one STACKRESERVE counts
  (`p5applypost`, `p5bin`, `p5qmod`, `domylib`, `qtof2`, the library
  routine, `err`: 624 bytes with the library's recursion once, as before
  from `p5apply`); STACKRESERVE stays.
- Q3 repeated after task 5.2 (`COMPILERSTACK` 32 KB, Stack 4000): the
  CD's 715 sources (`corpus_cd`, whose default is Stack 4000) keep their
  table in result, line and message; the 730 sources of the AmiBlitz
  sets (aminet ab2.42-distri and amibl2src, bernd, archive/sources,
  amiblitz3; text sources tokenised as in tasks/stack32-sources.md, the
  CD's DEFLIBS and ACIDLIBS, no assigns: 48 compile) give the same
  result, line, message and size with the compiler of 5.2 and the one
  before it. No source is lost.
- Task 5.3 (D1, D6). A comparison of strings is a leaf of the pass
  (`p5binop`: a Word, `boolv`, its code the build's), so a numeric
  expression with one is the pass's; `T_ADDR` is wanted as a Long and
  `unk && asked` wants no type (no caller has either), an evaluation
  outside a unit cannot occur (task 5.1). With the pass's rules the leaf
  first grew three test programs (`NPrint (a$<b$)*1.5`: a 48.16 product
  printed through the run-time fit, compilerlib linked, +2,648 bytes;
  `(a$<b$)*3` under a Long: lmullib's Long product; AND/OR under a Long:
  `ext.l` of both operands). By the user's decision of 2026-12-07 (where
  the constant or the range is known, a 16.16 Quick operation is used) these
  narrowings, values and printed forms unchanged:
  * `q16_narrow`: a 48.16 + - or * at the top under no wanted type or a
    wanted Quick whose operands' ranges are known (a Byte or Word
    variable, a comparison's -1 or 0, a constant exact in 16.16;
    `q16_range`) and whose every value is exact in 16.16 (a product with
    a whole operand) and in the Quick range is the 16.16 operation;
  * a * of two Byte or Word operands under a Long destination is
    `muls.w` (the Word handler, its product a Long), not the Long
    product;
  * AND, OR, EOR of two Byte or Word operands under a Long destination
    in a Word (extended once at the end);
  * `wb_need` of the comparison leaf is 1 bit.
  They apply to numeric expressions too: 140 executables differ (29
  corpus programs in each runtime-error setting, 8 CD sources, the rest
  tests; prev-intended/slice4-5.3.txt), 125 smaller (-5,948 bytes in
  sum), 15 of the same size, none larger. bexpr: `q=(sa$<sb$)*1.5` 2050.0
  -> 1255.9 cycles, `q=bb*1.25` 411.4 -> 411.8 (noise; lmullib's Quick
  product instead of the 48.16 one, the executable 2,592 bytes smaller).
  expr-q16-narrow tests the narrowing at the edges of the ranges.
- Task 5.4 (first part). A constant evaluation takes the pass's value or
  is "Illegal Constant Expression" (`evalunit`); `evalconst2` writes and
  runs no code, the buffer `constpcat` (1,024 bytes of heap) is gone. No
  executable differs. Not done (reports/slice4.md): `operate`'s numeric
  paths, `compareop` and `mixedop`'s handler part still run for a folded
  subtree the pass keeps as the build's (`P5F_BUILD`, a Long or Float
  Mod: modlib when the program runs); `negemit`, `notemit` and `cutact`
  write the code of an element read outside an expression (`recordact`
  without a unit); `idxnarrow`/`rawcutact` stay because removing them
  changes `evalbuild`'s frame through LTO's inlining of `p5end` and with
  it which deep expressions the 32 KB stack takes; `cmpconst`, `ownleft`
  and D7's library use not started.
- Task 5.4 (E0 to E3, by the user's decisions of 2026-12-07;
  reports/slice4-rest-analysis.md). `p5end` is `noinline` (the frame of
  `evalbuild` 84 bytes per nested evaluation, `p5end` 252 with its own
  check; the #1080 nesting and the deep direct-mode line compile as in the
  original). E1: `idxnarrow` and `rawcutact` gone (prev list empty). E3: a
  constant Long or Float Mod and lmullib's product folded by the port's
  rule (22 executables smaller, -2,616 bytes; the 11 CD-library cells
  moved to the original compiler's deviations). E2: `operate` writes the
  operators of strings only, `compareop` and `mixedop`'s handler part
  gone (prev list empty). `blitz2-compiler`: 218,296 bytes at the end;
  slice 4 net +1,300 against 216660d95 and +4,836 against 90a189c6f;
  the analyst's estimate for the end was 218,100. Kept: `mixedop`'s
  switch and `cmplq`, `negemit`/`notemit`/`cutact`/`rawcut` (an element
  read outside an expression).
- Part B (`cmpconst`, `ownleft`) taken back by the user's stop rule: with
  both disabled `blitz2-compiler` is 217,552 (-744) but four matrix
  drivers grow (dq-a and dq-b-fix1177-01 by 164, pq-a and
  pq-b-fix1177-01 by 168 bytes: Long-against-Quick comparisons with
  constants). It moves with D7 (`convprep`/`opprep`) to a later change.
- The stack at b3311a9d8 (E1 to E3 do not touch the walks): per right
  level `typed` 132, `cls_val` 128, `p5apply` 32, `cls_of` 112,
  `frac_value` 104; the deepest path below a check 676 bytes;
  `STACKRESERVE` unchanged.
- directmode-stack's line `g` (a deep expression in direct mode) has
  compiled since task 5.2, as the original 1.95 compiles it; by the
  user's decisions of 2026-12-07 it stays so.
- Acceptance (clean rebuild, prev 216660d95, `PREV_NOTLARGER` on, the
  union list of 163 entries): `all` 2,922 of 2,922; `bug-orig` 19 of 26
  failing on purpose (as before); `originals` 1,745 of 1,747 (the
  stringfunclib mid-overflow cell orig195,cd, where the original corrupts
  memory depending on the machine state, and a timeout of
  `bug_orig_record_ted_wb_info_shortread` under load, passing alone; both
  on issue #1287); `perf` 25 of 25.
