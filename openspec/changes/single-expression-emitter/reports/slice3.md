# Slice 3: constants without running code (tasks 4.1 to 4.4)

The commits of slice 3 on main b114a2b29: dcec5e76b (task 4.1, the tests
of the constant evaluations' values and errors), de7c8eebf (task 4.1,
the inventory reports/constants.md), c50091131 (task 4.2, the build's
fold gone), 6cfbb5e11 (task 4.3, "Division by Zero" from the pass's
subtree), c9a4bbe3f (task 4.4, the constant evaluations take the pass's
value). Their `PREV_INTENDED` lists: `prev-intended/slice3-4.2.txt` (114
entries, prev b114a2b29), `slice3-4.3.txt` and `slice3-4.4.txt` (empty:
no executable differs from the commit before). Every prev run with
`PREV_NOTLARGER` on and no `PREV_GROW`. Findings: design.md, "Findings of
slice 3".

## Sizes of the programs

| Program | before slice 1 (e80cc740a) | before slice 3 (b114a2b29) | after 4.1 | after 4.2 (c50091131) | after 4.3 (6cfbb5e11) | after 4.4 (c9a4bbe3f) |
|---|---|---|---|---|---|---|
| `blitz2` (`blitz2-compiler`) | 213,460 | 217,260 | 217,260 | 216,460 | 216,408 | 216,996 |
| `tedstub-c` | 183,096 | 186,680 | 186,680 | 186,496 | 185,688 | 186,364 |
| `ted` | 247,224 | 250,672 | 250,672 | 249,964 | 249,796 | 250,396 |
| a4 area of `blitz2-compiler` | | 32,668 | 32,668 | 32,632 | 32,620 | 32,628 |
| a4 area of `ted` | | 51,916 | 51,916 | 51,884 | 51,876 | 51,880 |

Task 4.1 changes tests only. Task 4.2 removes `constfold`, `foldnote`,
`foldregs`, `foldoperands`, the note table `foldnotes` (1,024 bytes, far
BSS, not the a4 area) and `foldat`; it adds the writing of the build's
values (`p5buildvalue`, `p5foldbuild`, `p5foldchain`, `p5nofold`,
`p5libmul`, the FFP table, `p5const`): -800 bytes of `blitz2`. Task 4.3
removes `divzerobuild`, `divzerochk`, `emitkeep`/`emitback` and adds
`p5divzero`: -52 bytes. Task 4.4 adds `p5constresult` and `unitdrop`
(the code path of a constant evaluation stays as a fallback, below):
+588 bytes. Slice 3 in sum: -264 bytes of `blitz2`, -316 of `tedstub-c`,
-276 of `ted`, -40 bytes of the a4 area. `blitz2-ab3`: not built (AB3
mode suspended).

The design's estimate counted the removal of `p5consteq`,
`p5constlowered`, `p5raised`, `p5constmodfrac`, `p5today`, `p5todaybin`
and of `constpcat`: they stay. The first six decide which value a
folded constant takes (the previous commit's: #1250's Quick reading of a
Float-class constant, the build's FFP fold); `constpcat` is the fallback
of a constant evaluation whose value the pass does not know, which no
source of the tests and the CD reaches (a probe on that path).

## The benchmark

`ctest --preset perf` after task 4.2: 24 of 24 within their budgets; no
bexpr or bmath loop moved (no constant fold lies in a measured loop:
bexpr.qconst 30.0, fconst 31.8, fnegconst 30.0, lconstf 30.0, lmod256
50.9, ldiv16 77.4, wdiv16 61.2, as in slice 2). Budgets unchanged.

## What changed (task 4.2, prev b114a2b29)

10 CD sources (all smaller, -260 bytes), 2 corpus and 7 corpus_runerr
programs, 52 expression matrix drivers, 31 bug-orig and regression
drivers, 10 tests/blitz2 drivers, 1 site example, ted_ab's 06-compile:
of the 92 executables of the comparisons with sizes, 84 smaller, 8 the
same size, none larger (-42,920 bytes, most of it the zero padding the
fold's run left behind the code near a program's end: expr-stack's
driver 58,040 -> 34,048). No library file and no file TED writes
differs. The growths of slice 2 (`PREV_GROW` of expr-tsr-destination,
expr-tsr-shift-top, expr-build) are gone: those executables are smaller
than before slice 2.

## Acceptance

A clean rebuild (`cmake --build --preset amiga --clean-first`, prev
b114a2b29, `PREV_NOTLARGER` on, `PREV_INTENDED` the union of the slice 3
lists, 114 entries) without a warning. Not built: tests/ab3,
`blitz2-ab3`, `corpus_cd_ab3` and `ab3_cli` (AB3 mode suspended).

- `ctest --preset all`: 2,915 of 2,915; `corpus_cd` with its table
  unchanged in result, line and message.
- `ctest --preset bug-orig`: 19 of 26 fail on purpose (REPRODUCED), as
  after slice 2; no open test turned FIXED.
- `ctest --preset originals`: 1,745 of 1,746; the cell `orig195,cd` of
  `bug_orig_compiler_operand_beyond_d7_arg7__arg7_originals` (below)
  failed and passed three times alone.
- `ctest --preset perf`: 24 of 24 (after task 4.2; tasks 4.3 and 4.4
  change no executable).
- `ctest --preset host` after each task: 243 of 243; `test_exprfold`,
  `test_exprarith`, `test_exprtyping` with `-DHOST_SANITIZE=ON`: all
  pass.
- Seen in the runs, not caused by the slice: the originals cell of
  `bug_orig_compiler_operand_beyond_d7_arg7` (blitz2 1.95's wrong code
  reads a0: its check h2 gets -1 instead of the declared 0) failed in
  three of the four full runs (two prev comparisons, originals) and
  passed in every run alone; blitz2 1.95 compiles it, not the port, so
  the slice does not change its program.
