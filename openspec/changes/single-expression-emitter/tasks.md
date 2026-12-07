# Tasks

Start after #1271 (the `&var` typing, slice 0) is merged and at the place
in the order the user chooses (design.md, Q1). Every task: a clean rebuild
without warnings, `ctest --preset host` (with `-DHOST_SANITIZE=ON` where it
touches a host-tested module), the tests it names, in a worktree, never in
the main checkout. "prev" means `cmake --preset amiga -DBLITZ2_PREV=<commit
before the task>` and every prev comparison (`ctest -R
'prev|corpus|compiler_|ab3_|site_examples|ted_ab'`); "the list" is the
`PREV_INTENDED` the run prints, written to
`openspec/changes/single-expression-emitter/prev-intended/sliceN-TASK.txt` (one file per task:
each task has its own prev) and
quoted in the commit message (CLAUDE.md rule 3); never `PREV_INTENDED=ON`.
Libraries and the files TED writes never differ (`prev_results` without
entries). From task 2.1 on every emitter task runs with
`-DPREV_NOTLARGER=ON` (D8) and `ctest --preset perf`. An open bug-orig test
that turns FIXED stops the task (proposal.md). Each slice's report:
`reports/sliceN.md` (sizes of `blitz2`, `blitz2-ab3`, after
compiler-static-library `ted`; the bench values before and after; the
growths with their cause).

## 1. The gate (no emitter change)

- [x] 1.1 `tests/perf/bench/bexpr.bas` from the analysis' `bse.bas` (decisions repository `tasks/single-emitter-data/bse.bas`: 14 loops) plus `f=2*f1` (B2) and `c=a2(1,jw*kw)` (W4's Word product); budgets on this commit (two runs plus 1 % plus 3), targets from `perf-original`; `tests/README.md` "The benchmark" lists the program and its forms (the list the spec delta of `compiler/fast-paths` refers to). Verify: `ctest --preset perf` passes; the values agree with `bse.table` of the analysis within the code-position noise (3 cycles), a larger gap explained in the commit; a deliberately lowered budget of one loop fails (not committed, named in the commit).
- [x] 1.2 The size gate (design D8, spec `testing/previous-commit`): the report line of a differing executable in `corpusrun` (corpus passes, compile-only passes) gives both sizes; cache options `PREV_NOTLARGER` and `PREV_GROW` in `cmake/prev.cmake`, passed as pass-file keys; `corpus_cd_prev` judged from its table's size column. Tests with broken input in `tests/corpus/runner/test_corpus.c` and `compiler_selftest_*_prev`-style passes: a grown executable fails, the same listed passes, a stale `PREV_GROW` entry fails, a malformed entry is refused. `tests/README.md` "The prev build". Verify: the new tests and `ctest --preset host`; prev identical with the option on.

## 2. Slice 1: the pass reaches the build's forms (p5same still present)

Each task is verified twice: on the commit (prev with the list: only
executables whose expressions the pass writes today may change) and on a
scratch build with `p5same` forced off (not committed, design D9), where the
named tests and bench loops must pass.

- [x] 2.1 W1, W2 and the run-time conversions of constants (design D2): a folded constant, a negated one and a folded constant expression written as its consumer's value at `p5exit`/`p5constapply` and at a converted operand, from the reading the run-time conversion takes. Verify: scratch: `bug_orig_compiler_quick_literal_exact`, `..._wrap`, `blitz2_literal_q48_const` pass; bexpr `qconst`, `fconst`, `qparm` within their budgets; commit: new tests of the scenarios of the `compiler/expression-types` delta ("A constant is converted ...": values and "no library routine" by the code's calls), bexpr `lconstf` and `fnegconst` faster (budgets tightened); host test of the fold against the matrix's literal cases; prev with the list.
- [x] 2.2 W3: `p5bin`'s whole `Mod` by a constant 2^k as `p5modpow2`; AB3 mode keeps modlib for two whole operands. Verify: scratch: `bmath.lmod16`, `bmod16`, `wmod16`, bexpr `lmod256` within their budgets; the fast-path tests (`compiler/fast-paths`, "Mod by a constant power of two") and the AB3 Mod tests pass; prev with the list.
- [x] 2.3 W4: `p5apply`/`p5bin` keep `ELF_NARROW` and the Word operation of a later index. Verify: scratch: `blitz2_array_index_code` passes; bexpr `idx2*` within their budgets; prev with the list.
- [x] 2.4 W5: a left operand's library conversion written at the end of the operand (design D3). Verify: scratch: `bmath.fndiv`, bexpr `lmulf`, `qaddf` within their budgets; the expression matrix (`corpus_exprmatrix_*`) passes; prev with the list.
- [x] 2.5 The scratch build with `p5same` off measured as the analysis did (every set of its table "Size per program" and "Kinds of difference"): no "worse" site left on the corpus, the perf sources and the site examples; every remaining one in the other sets listed with its form. Verify: `reports/slice1.md`; a remaining hot-path loss goes to the coordinator before slice 2.
- [x] 2.6 The losses `reports/slice1.md` lists with `p5same` off, except the shifts of two constants and the expr-build fold (slice 3), by the user's choice (round entry "single-expression-emitter: slice 1's remaining losses before slice 2", 2026-12-07): `Pi` and the other constant tokens as a folded constant in the pass (`theta*(Pi/180.0)`, `Sin((2*Pi)*n/3600)`: one `move.l #FFP` as main); the Word arguments of a library call; `expr-pair-call`; the index conversions with runtime error checking. Verify: scratch (`p5same` off): none of these forms worse than main on the CD sources and the sets of 2.5 (an addendum to `reports/slice1.md`), the 23 CD sources with `Pi` not larger than main; a test for the `Pi` form (value and no library call); `perf` within budgets; commit: prev with the list (`prev-intended/slice1-2.6.txt`), `PREV_NOTLARGER` on.
- [x] 2.7 The remaining size-only forms of the 2.6 addendum of `reports/slice1.md`, by the user's choice (round entry "single-expression-emitter: task 2.6's remaining forms", 2026-12-07): `expr-tsr-div-beside-quick` (a Quick taken as a Long), the further `movea.l ffpbase,a6` after `SPNeg` (the bug-orig and matrix sites), the `SPFlt` before the operand loads in `compiler-quick-long-arith`. The whole constant converted at run time (`expr-tsr-destination`, `expr-tsr-shift-top`) goes to slice 3; in slice 2 it is the only `PREV_GROW` entry, with its cause. Verify: scratch (`p5same` off): none of the three forms worse than main in per-program sums (addendum to `reports/slice1.md`); tests where none covers a form; `perf` within budgets; commit: prev with the list (`prev-intended/slice1-2.7.txt`), `PREV_NOTLARGER` on.

## 3. Slice 2: p5same removed

- [x] 3.1 `p5same`, `p5eq`, `p5eqbin` and the helpers only they used removed; `P5F_KEEP` stays (the build's constant code until slice 3), and with it `p5consteq`, `p5constlowered`, `p5raised`, `p5constmodfrac`, `p5todaybin`, `p5today` that it and `p5constbuild`/`p5buildval`/`p5ffpbuild` still use (removed in 4.2). `PREV_GROW`: `expr-tsr-destination`, `expr-tsr-shift-top` (a whole constant converted at run time) and `expr-build`, `expr-build-runerrs` (`Not` of a constant not folded by the pass), each fixed in slice 3 (round entries of 2026-12-07). Verify: prev with the list (`prev-intended/slice2.txt`, about 600 entries by the analysis), `PREV_NOTLARGER` on (growths in `PREV_GROW` with their cause); `ctest --preset all`, `bug-orig`, `originals`, `perf` with a clean rebuild (D-026; the batch of slices 1-2); `reports/slice2.md` with the sizes.
- [x] 3.2 #1285 (the user's choice, round entry "Whole division by a constant 2^k: fast path after slice 2", 2026-12-07): the pass writes a whole division by a constant 2^k (k >= 1) inline as a shift with the correction for a negative dividend (truncation towards zero), and a Word operand divided by a constant that fits a Word under a Long destination as `divs.w`; division by zero reported as now; AB3 mode as `p5modpow2` decides. Verify: bexpr loops for both forms (budgets before, tightened after); a test of the values (negative dividends, k = 1 and a larger k, a Byte, Word and Long dividend, under Word, Long and Quick destinations) passing on the commit before and after; the `compiler/fast-paths` delta gets the requirement (like "Mod by a constant power of two"); prev with the list (`prev-intended/slice2-3.2.txt`), `PREV_NOTLARGER` on; `perf`.

## 4. Slice 3: constants without running code

- [x] 4.1 Test first: the inventory of the constant evaluations (`evalconst2` callers, `asmfixer`, `constfold`, `divzerobuild`, `divzerochk`) and their errors, in `reports/constants.md`; a test of the BASIC test model (or a compiler test where the model cannot express it) for each value form (whole, Quick, Float, a `*` of lmullib with the port's and the CD's libraries, `Data`, a size, an inline-assembler operand) and each error ("Can't use this Library!", "Division by Zero", "Overflow", the type errors, the first of two errors); all pass on this commit. Verify: the new tests pass; each error test fails with the error disabled in a scratch build (named in the commit).
- [x] 4.2 Float and library-dependent folds by the pass (design D4): the fold's FFP table (mathffp through `MathBase` in the compiler, the C model in the host tests), the library routine called from C; `P5F_KEEP` gone, and with it `p5consteq`, `p5constlowered`, `p5raised`, `p5constmodfrac`, `p5todaybin`, `p5today` if nothing else uses them; `Not` of a constant folded by the pass (`expr-build`, slice 2's `PREV_GROW`) and the whole constant converted at its consumer (`expr-tsr-destination`, `expr-tsr-shift-top`); `constfold`, `foldnote`, `foldregs`, `foldoperands` and `foldnotes` removed. Verify: 4.1's tests; host tests of `exprfold.c` and `exprarith.c` (also sanitized); the matrix; prev with the list, `PREV_NOTLARGER` on.
- [x] 4.3 "Division by Zero" of constants from the pass's subtree when the operator is built; `divzerobuild`, `divzerochk` removed. Verify: 4.1's error tests (also the first-of-two cases of `compiler/expression-limits`); prev with the list.
- [x] 4.4 `evalconst2` and `asmfixer` take the folded value; no code written or run; `constpcat` removed if unused. Verify: 4.1's tests; `corpus_cd`, `corpus_cd_ab3` tables unchanged in result, line and message; `ab3_cli`; `ctest --preset all`, `bug-orig`, `originals`, `perf` with a clean rebuild (D-026); `reports/slice3.md` with the sizes and the a4 area.

## 5. Slice 4: every numeric evaluation through the pass

- [x] 5.1 Inventory with a debug counter (not committed): how often each refusal of `p5begin`/`p5end` occurs over the corpus, the CD sources (both modes), the site examples and the tests (depth, nesting, outside a unit, `T_ADDR`, `unk && asked`, strings), with one example source each, in `reports/fallbacks.md`; also how often the code-run fallback of the constant evaluations (`constpcat`, kept by 4.4) is reached, and a test of a constant "Division by Zero" without a pass tree (more than `P5MARKS` nested evaluations or a `P5STACK` overflow) that requires the message (it fails on this commit: slice 3 reports it only from the pass's tree; round entry "single-expression-emitter slice 3: constpcat, spec slips, Division by Zero", 2026-12-07). Verify: the report; every case has a test that reaches it (added where none does, passing on this commit, except the Division by Zero test, which 5.2 makes pass).
- [x] 5.2 The pass's walks loop along the left operands (design D5); `P5DEPTH` bounds the right nesting; the nested evaluations' marks (design D6). Verify: the scenarios of the `compiler/expression-limits` delta (1000 and 3000 terms, Quick chain); 65 brackets still "Precedence Stack Overflow"; the stack measured as #1267 did (`-fstack-usage`, `-fcallgraph-info`) against `STACKRESERVE`; the CD and Aminet sources compile with the `COMPILERSTACK` then decided (Q3); 5.1's Division by Zero test passes; prev with the list.
- [ ] 5.3 `T_ADDR`, `unk && asked`, the evaluations outside a unit, and a string comparison as a leaf of the pass (design D1, after the stale-type-word analysis of round entry rule (3) and its issue). Verify: 5.1's tests; the corpus with and without runtime error checking (`t03_str` among them); prev with the list.
- [ ] 5.4 The build records no numeric operator code: `mixedop`, `cmplq`, `cmpconst`, `ownleft`, `negemit`, `notemit`, `cutact`, `rawcut` and the numeric parts of `operate`/`binopact` removed; the code-run fallback of the constant evaluations (`constpcat`) removed, or kept only where 5.1's count shows a case the pass cannot take, named in the report; `convprep`/`opprep` keep their errors, the libraries used by the pass's decisions (design D7). Verify: prev with the list, `PREV_NOTLARGER` on; `ctest --preset all`, `bug-orig`, `originals`, `perf` with a clean rebuild; `reports/slice4.md` with the sizes.

## 6. Documentation and integration

- [ ] 6.1 `docs/blitz2/expression-tree.md` (a step "one emitter": what the build still records, the table of the removed routines), `docs/blitz2/expression-types.md` ("Where the rules are in the code", "Constant expressions"), `docs/structure.md` if a file goes, `tests/README.md` (bexpr, the size gate), the function heads of the changed functions (`docs/development.md`, "Function comments"). Verify: the docs checks of the build (`check-readme`, the test-registration checks).
- [ ] 6.2 Integration: clean rebuild without warnings; `ctest --preset all`, `bug-orig`, `originals`, `perf` against the prev build of the commit before task 2.1 with the union of the slices' lists; the free memory on the 1 MB A500 (acidlibs-on-demand's `memdrv` if present, else its procedure by hand) against that commit. Verify: `reports/integration.md` with the saving per slice against the gap of 23-28 KB.

## Workflow follow-up

- Sync the delta specs and archive the change after 6.2.
- acidlibs-on-demand 6.2 and 7.1, compiler-static-library 5.1: their base
  commits follow the order the user chooses (Q1).
