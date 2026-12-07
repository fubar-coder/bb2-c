# Slice 4: every numeric evaluation through the pass (tasks 5.1 to 5.4)

The commits of slice 4 on main 2ecacf976: db72f42b2 and 85616252b (task
5.1: the tests and the inventory reports/fallbacks.md), 2352d4e69 (task
5.2: the walks along the left operands, the literal beyond the pass's
range), 845df928e (expr-div0-notree is the test of #1288), 74eed9171
(task 5.3: the string comparison as a leaf, the 16.16 narrowing), 291429303
(task 5.4's first part: the constant evaluations write and run no code),
and after d31f0bf4c: 0e1bf16db (`p5end` noinline; the #1080 nesting and
the deep direct-mode line compile as in the original, by the user's
decisions of 2026-12-07), 84b23c2a5 (the analysis
reports/slice4-rest-analysis.md), ea7fc3e6b (E1: `idxnarrow` and
`rawcutact` gone), 654fe4d32 (E3: a constant Long or Float Mod and
lmullib's product folded by the port's rule), 79d270711 (E2: the build
writes the operators of strings only). Their `PREV_INTENDED` lists:
`prev-intended/slice4-5.2.txt` (6 entries, prev 85616252b),
`slice4-5.3.txt` (140, prev 2352d4e69), `slice4-5.4.txt` (empty),
`slice4-5.4b.txt`, `slice4-5.4c.txt` (E1, empty), `slice4-5.4d.txt` (E3),
`slice4-5.4e.txt` (E2, empty). Every prev run with `PREV_NOTLARGER` on
and no `PREV_GROW`. Findings: design.md, "Findings of slice 4".

## Sizes of the programs

| Program | before slice 1 (e80cc740a) | before slice 4 (2ecacf976) | after 5.2 (2352d4e69) | after 5.3 (74eed9171) | 0e1bf16db | E1 (ea7fc3e6b) | E3 (654fe4d32) | end (79d270711) |
|---|---|---|---|---|---|---|---|---|
| `blitz2-compiler` | 213,460 | 216,996 | 219,372 | 220,348 | 219,492 | 219,288 | 218,928 | 218,296 |
| `tedstub-c` | 183,096 | 186,364 | 188,624 | 190,664 | 189,660 | 189,456 | 189,092 | 188,456 |
| `ted` | 247,224 | 250,396 | 252,696 | 254,100 | 253,896 | 253,692 | 253,260 | 252,604 |
| a4 area of `blitz2-compiler` | | 32,628 | 32,624 | 32,628 | | | | 32,624 |
| a4 area of `ted` | | 51,880 | 51,884 | 51,884 | | | | 51,876 |


Net of slice 4: `blitz2-compiler` +1,300 bytes against 2ecacf976 and
+4,836 against e80cc740a (before slice 1). The design expected -0.6 to
-1.3 KB for slice 4 (the removal of the build's mixed and small operator
code, -2.1 KB, against +0.8 to +1.5 KB of additions). The additions are
larger than estimated, the removal smaller:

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
- Task 5.4: the code-run path of `evalconst2` gone (with it `constpcat`'s
  1,024 bytes of heap; -188 bytes of code); a constant evaluation whose
  value the pass does not know is "Illegal Constant Expression" (no
  source of the sets reaches it, task 5.1). Then, by commit
  (`blitz2-compiler`): 0e1bf16db -856 against 5.3, ea7fc3e6b (E1) -204,
  654fe4d32 (E3) -360, 79d270711 (E2) -632.

Estimates of reports/slice4-rest-analysis.md against the measured
change of `blitz2-compiler`: E0 (`p5end` noinline) -668 / -668, E1 -196 /
-204, E3 -568 / -360, E2 -700 / -632; the end 218,100 estimated, 218,296
measured.

## What task 5.4 removed, and what it kept

Removed (the user's decisions of 2026-12-07; reports/slice4-rest-analysis.md):

- E0 (0e1bf16db): `p5end` is `noinline`, so LTO no longer inlines it into
  `evalbuild`; the frame is 84 bytes per nested evaluation (208 -> 264
  when inlined). The #1080 nesting and the deep direct-mode line
  (directmode-stack, `g`) compile as in the original.
- E1 (ea7fc3e6b): `idxnarrow` and `rawcutact` gone; the pass narrows
  every later index. The list `slice4-5.4c.txt` is empty.
- E3 (654fe4d32): a constant Long or Float Mod and lmullib's product are
  folded by the port's rule in C (`p5libmul`, `exprfold_libdep`,
  `p5nofold`, `tokeroutine` gone). 22 executables are smaller (-2,616
  bytes; `slice4-5.4d.txt`); the 11 cells of the CD libraries (10 of
  #1235 and lmullib-cross-swap's assembler cell) moved to the original
  compiler's deviations.
- E2 (79d270711): `operate` writes the operators of strings only,
  `compareop` is gone and `mixedop`'s handler part is gone;
  `slice4-5.4e.txt` is empty. An internal error in the reduced path was
  never reached over the prev set.

Kept:

- `mixedop`'s switch and `cmplq`: the pass's own code (`ETY_MIXED` and
  the exact Long/Quick comparison of `p5bin`).
- `negemit`, `notemit`, `cutact`, `rawcut`: an element read outside an
  expression (a statement's own parse, `recordact` without a unit) writes
  its code at once through them; a first try that made them "not
  reached" failed there.
- `cmpconst`, `ownleft` and the library use of `convprep`/`opprep`
  (design D7): Part B, below.

Part B (`cmpconst`, `ownleft`) was taken back by the user's stop rule.
With both disabled `blitz2-compiler` is 217,552 bytes (-744), but four
matrix drivers grew: dq-a and dq-b-fix1177-01 by 164 bytes each, pq-a and
pq-b-fix1177-01 by 168 bytes each (Long-against-Quick comparisons with
constants: D7 territory). Part B moves with D7 to a later change
(tasks.md, "Workflow follow-up").

## The benchmark

`ctest --preset perf` after each task: 25 of 25 within their budgets.
New in task 5.3: bexpr `strcmpq` (`q=(sa$<sb$)*1.5`: 2,050.0 cycles with
the build's code of 2352d4e69, 1,255.9 with the pass's 16.16 product)
and `bytemulq` (`q=bb*1.25`: 411.4 and 411.8, noise), their budgets 1,272
and 421.

## The stack

Measured as #1267 did (task 5.2, design.md) at 0e1bf16db; E1 to E3 do not
touch the walks. `evalbuild` 84 bytes per nested evaluation, `p5end` 252
bytes with its own check; per right level the walks take `typed` 132,
`cls_val` 128, `p5apply` 32, `cls_of` 112, `frac_value` 104; the deepest
path below a check is 676 bytes; `STACKRESERVE` is unchanged. The CD
(`corpus_cd`, Stack 4000) and the 730 sources of the AmiBlitz sets
compile as before with `COMPILERSTACK` 32 KB (Q3).

## directmode-stack since task 5.2

blitz2_directmode_stack__lines expected the direct-mode line `g` to end
with "Expression too Complex"; since task 5.2 (85616252b passes,
2352d4e69 and later: g = -64) it compiled, as the original 1.95 does.
By the user's decisions of 2026-12-07 it compiles as in the original
(0e1bf16db).

## Acceptance

Clean rebuild, prev 2ecacf976, `PREV_NOTLARGER` on, the union list of
163 entries from 5.2, 5.3, 5.4b and 5.4d: `ctest --preset all` 2,922 of
2,922; `bug-orig` 19 of 26 failing on purpose (as before); `originals`
1,745 of 1,747: `bug_orig_stringfunclib_mid_overflow__len_overflow_originals`
cell orig195,cd (the original corrupts memory, machine-state dependent;
passes in another build directory) and
`bug_orig_record_ted_wb_info_shortread` (timeout under load; passes
alone), both recorded on issue #1287; `perf` 25 of 25.
