# Slice 4: every numeric evaluation through the pass (tasks 5.1 to 5.4)

The commits of slice 4 on main 2ecacf976: db72f42b2 and 85616252b (task
5.1: the tests and the inventory reports/fallbacks.md), 2352d4e69 (task
5.2: the walks along the left operands, the literal beyond the pass's
range), 845df928e (expr-div0-notree is the test of #1288), 74eed9171
(task 5.3: the string comparison as a leaf, the 16.16 narrowing), and the
commit of task 5.4's first part (the build's code-run path of the
constant evaluations and its buffer; task 5.4 is not finished, below). Their `PREV_INTENDED` lists: `prev-intended/slice4-5.2.txt`
(6 entries, prev 85616252b), `slice4-5.3.txt` (140, prev 2352d4e69),
`slice4-5.4.txt` (empty: no executable differs from 5.3). Every prev run
with `PREV_NOTLARGER` on and no `PREV_GROW`. Findings: design.md,
"Findings of slice 4".

## Sizes of the programs

| Program | before slice 1 (e80cc740a) | before slice 4 (2ecacf976) | after 5.1 | after 5.2 (2352d4e69) | after 5.3 (74eed9171) | after 5.4 |
|---|---|---|---|---|---|---|
| `blitz2-compiler` | 213,460 | 216,996 | 216,996 | 219,372 | 220,348 | 220,160 |
| `tedstub-c` | 183,096 | 186,364 | 186,364 | 188,624 | 190,664 | 190,436 |
| `ted` | 247,224 | 250,396 | 250,396 | 252,696 | 254,100 | 253,884 |
| a4 area of `blitz2-compiler` | | 32,628 | 32,628 | 32,624 | 32,628 | 32,620 |
| a4 area of `ted` | | 51,880 | 51,880 | 51,884 | 51,884 | 51,876 |

Net of slice 4 so far: `blitz2-compiler` +3,164 bytes against 2ecacf976
and +6,700 against e80cc740a (before slice 1); `tedstub-c` +4,072 and
+7,340; `ted` +3,488 and +6,660; the a4 area -8 bytes. The design
expected -0.6 to -1.3 KB for slice 4 (the removal of the build's mixed
and small operator code, -2.1 KB, against +0.8 to +1.5 KB of additions).
The removal did not happen (below), and the additions are larger than
estimated:

- Task 5.2, +2,376 bytes: the walks that keep a result per node are
  split into the part before the left operand and the part after it
  (`typed_pre`/`typed_post`/`typed_bin`, `frac_pre`/`frac_post`/
  `frac_shift_post`, `p5applypre`/`p5applypost`/`p5binpre`/`p5binpost`,
  `cv_node`, `cls_node`/`cls_largs`), several of them `noinline` with a
  stack check of their own so that a walk's level stays small and the
  reserve below a check stays what `STACKRESERVE` counts; the memos
  (`cls_known`/`cls_keep` of the classes, `wb_need`'s and
  `exprtyping_isconst`'s) and `p5foldchain`'s use from `p5buildval`.
  The new node fields (`up`, `fr`, `wbn`, `isc`, `cgen`, `cargs`,
  `cmemo`: 27 bytes per node) are arena memory, not code. A cheap
  reduction is not in sight: inlining the split parts back costs
  stack per level (the reason for `noinline`), and the memos remove the
  quadratic work of a long chain.
- Task 5.3, +976 bytes: the leaf, `q16_range`/`q16_narrow` and the two
  typing narrowings.
- Task 5.4 so far, -188 bytes: the code-run path of `evalconst2` gone
  (with it `constpcat`'s 1,024 bytes of heap); a constant evaluation
  whose value the pass does not know is "Illegal Constant Expression"
  (no source of the sets reaches it, task 5.1).

## What task 5.4 did not remove, and why

- `operate`'s numeric paths, `compareop`, `mixedop`'s handler part: the
  build's operator code still runs for a folded constant subtree the
  pass keeps as the build's (`P5F_BUILD`: a subtree with a Long or Float
  Mod, whose value modlib computes when the program runs, the CD's modlib
  giving other values than the port's; task 4.2). A first try with
  `operate` reduced to the strings stopped there ("not reached" in 66 of
  the prev comparisons). The pass would have to write such a subtree
  itself (as operations at run time), a change of its own.
- `idxnarrow`, `rawcutact` (only for an evaluation the pass refuses): a
  first try that removed them made LTO inline `p5end` into `evalbuild`
  (its frame 208 -> 264 bytes per nested evaluation), and
  regression_compiler_expr_depth's deep_expressions (25 calls) became
  "Expression too Complex"; with `p5end` noinline the frame is 84 bytes
  and expr-stack's calls31-brackets32 and brackets32-calls30-sum64,
  which assert "Expression too Complex", compile. The frame of
  `evalbuild` decides which deep sources the 32 KB stack takes; such a
  change is the user's decision, so they stay.
- `negemit`, `notemit`, `cutact`: an element read outside an expression
  (a statement's own parse, `recordact` without a unit) writes its code
  at once through them; a first try that made them "not reached" failed
  there.
- `mixedop`'s switch and `cmplq` are the code of the pass's
  `ETY_MIXED` and exact Long/Quick comparison (`p5bin`): kept.
- `cmpconst`, `ownleft` and the library use of `convprep`/`opprep`
  (design D7): not done in this run; they change the leaves' code, the
  build's types and the libraries' order and use in many executables and
  need their own prev comparison, value and error runs.

## The benchmark

`ctest --preset perf` after each task: 25 of 25 within their budgets.
New in task 5.3: bexpr `strcmpq` (`q=(sa$<sb$)*1.5`: 2,050.0 cycles with
the build's code of 2352d4e69, 1,255.9 with the pass's 16.16 product)
and `bytemulq` (`q=bb*1.25`: 411.4 and 411.8, noise), their budgets 1,272
and 421.

## The stack

Measured as #1267 did (task 5.2, design.md); the CD (`corpus_cd`, Stack
4000) and the 730 sources of the AmiBlitz sets compile as before with
`COMPILERSTACK` 32 KB (Q3).

## Found: directmode-stack since task 5.2

blitz2_directmode_stack__lines expects the direct-mode line `g` to end
with "Expression too Complex"; since task 5.2 (checked on 85616252b:
passes, 2352d4e69 and later: g = -64) it compiles, as the original 1.95
does. A limit of the port moved by the smaller frames of the walks; the
user's decision (the test's expectation or a smaller lent region).

## Acceptance

Not run as a whole: task 5.4 is not finished and the directmode-stack
expectation waits for a decision. Run per task: the prev comparisons,
host, perf, the stack and constant tests (the commits' messages).
