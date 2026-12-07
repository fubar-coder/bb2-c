# Slice 2: p5same removed (tasks 3.1 and 3.2)

The commits of slice 2 on main cdfeb03f5: 9bd1c4c64 (task 3.1, `p5same`
removed), 427a72d3f (the bexpr loops of the whole division and the
budgets after 3.1), 4dd581113 (the value test `expr-divpow2`), 1cc881d19
(task 3.2, #1285, the whole division by a constant 2^k inline). Their
`PREV_INTENDED` lists are `prev-intended/slice2-3.1.txt` (727 entries,
prev cdfeb03f5) and `prev-intended/slice2-3.2.txt` (66 entries, prev
9bd1c4c64); one file per task as the preamble of tasks.md says (task
3.1's text names `prev-intended/slice2.txt`, written before the lists
were split by task). Every prev run with `PREV_NOTLARGER` on. Findings:
design.md, "Findings of slice 2".

## Sizes of the programs

| Program | before slice 1 (e80cc740a) | before slice 2 (cdfeb03f5) | after task 3.1 (9bd1c4c64) | after slice 2 (1cc881d19) |
|---|---|---|---|---|
| `blitz2` (`blitz2-compiler`) | 213,460 | 217,384 | 216,476 | 217,260 |
| `tedstub-c` | 183,096 | 187,788 | 185,948 | 186,680 |
| `ted` | 247,224 | 251,600 | 249,940 | 250,672 |
| `blitz2-ab3` | not built | not built | not built | not built (AB3 mode suspended) |

Task 3.1 removes `p5same`, `p5eq`, `p5eqbin`, `p5result` and
`p5lossless` (-908 bytes of `blitz2`); the design's estimate of -1.5 to
-1.7 KB counted `p5consteq`, `p5constlowered`, `p5raised`,
`p5constmodfrac`, `p5todaybin` and `p5today`, which `P5F_KEEP` and its
helpers still use until task 4.2. Task 3.2 adds `p5divpow2`,
`p5divwordconst` and `p5divshift` (+784 bytes). Slice 2 in sum: -124
bytes of `blitz2`, -1,108 of `tedstub-c`, -928 of `ted`.

## The benchmark (cycles per call, A500)

"before" is task 3.1's commit for the four new loops (two runs, the
larger) and the last commit of slice 1 for the others (reports/slice1.md,
column "commit"); "3.1" one run of task 3.1's commit; "after" one run of
the slice's last commit 1cc881d19.

| Loop | before | 3.1 | after | budget |
|---|---|---|---|---|
| bexpr.qconst `q=0.9` | 29.8 | 30.0 | 29.9 | 34 |
| bexpr.fconst `f=0.5` | 29.8 | 30.0 | 31.7 | 34 |
| bexpr.fnegconst `f=-2.5` | 31.7 | 32.0 | 29.9 | 36 |
| bexpr.lconstf `l=1.9` | 29.7 | 30.0 | 29.9 | 34 |
| bexpr.lmulf `f=l*f1` | 989.6 | 989.7 | 989.5 | 1003 |
| bexpr.qaddf `f=x+f1` | 605.3 | 605.3 | 605.1 | 615 |
| bexpr.idx2 `c=a2(w1,w2)` | 247.3 | 247.6 | 247.5 | 255 |
| bexpr.idx2c `c=a2(1,2)` | 238.9 | 239.0 | 238.9 | 245 |
| bexpr.idx2l `c=a2(l1,l2)` | 252.7 | 252.8 | 252.7 | 257 |
| bexpr.idx2e `c=a2(w1+1,w2+1)` | 292.7 | 292.9 | 292.7 | 299 |
| bexpr.wneg `l=-1` | 29.9 | 29.9 | 29.8 | 34 |
| bexpr.wplusl `l=w1+l1` | 57.0 | 57.1 | 57.0 | 63 |
| bexpr.lmod256 `c=l MOD 256` | 62.9 | 50.9 | 50.7 | 67 -> 55 |
| bexpr.qparm `q=QLimit(0.9,0,1)` | 125.1 | 123.4 | 125.1 | 128 |
| bexpr.fmul2 `f=2*f1` | 578.4 | 578.5 | 576.7 | 588 |
| bexpr.idx2w `c=a2(1,jw*kw)` | 307.5 | 307.7 | 309.4 | 314 |
| bexpr.ldiv16 `c=ln/16` | 526.4 | 526.4 | 77.3 | 535 -> 83 |
| bexpr.wdiv16 `w=wn/16` | 188.3 | 186.6 | 61.0 | 194 -> 65 |
| bexpr.wldiv16 `c=wn/16` | 524.7 | 524.7 | 79.0 | 533 -> 84 |
| bexpr.wldiv10 `c=wn/10` | 528.6 | 528.6 | 204.5 | 537 -> 208 |
| bmath.lmod16 `c=a MOD 16` | 63.3 | 48.9 | 48.9 | 67 -> 53 |
| bmath.bmod16 | 45.1 | 37.1 | 37.0 | 51 -> 41 |
| bmath.wmod16 | 41.0 | 35.0 | 34.8 | 46 -> 39 |
| bmath.fndiv | 2,760.3 | 2,760.2 | 2,760.2 | 2,793 |

The targets of the new loops (perf-original, the CD's blitz2 2.10):
ldiv16 2826.7, wdiv16 186.5, wldiv16 2826.8, wldiv10 2822.1. Task 3.1
gives the Mod by a constant 2^k the pass's andi where main kept the
build's code (the values the scratch build of slice 1 measured); task 3.2
the shift and `divs.w`. Every loop of every benchmark program is within
its budget (`ctest --preset perf`, 25 of 25).

## The growths (`PREV_GROW`) and their causes

| Task | Executable | Bytes | Cause | When fixed |
|---|---|---|---|---|
| 3.1 | expr-tsr-destination, expr-tsr-shift-top | +4 each | a whole constant converted at run time (`move.l #K ; swap ; clr.w` where the build wrote the converted value) | slice 3 (task 4.2) |
| 3.1 | expr-build, expr-build-runerrs | +8, +12 | `Not` of a constant is no folded constant of the pass (`exprtyping_isconst`): `a = 3-Not 0` is `move.l #3 ; move.l #0 ; not.l ; sub.l` where the build's `constfold` wrote `move.l #4` | slice 3 (task 4.2) |
| 3.2 | CD FUN_EXAMPLE9.BB2 | +8 | the shift of a Word division by 2^k with k >= 4 (`tst.w ; bpl.s ; addi.w #15 ; asr.w #4`, 10 bytes) is 2 bytes longer than the build's `move.w #16 ; ext.l ; divs.w`; the three sites `ox/16,oy/16,oz/16` lie in the program's per-object loop, about 150 -> 30 cycles each (bexpr.wdiv16 188 -> 61); the shift stays for every k | kept (the user's choice) |

All by the user's decisions of 2026-12-07. Against cdfeb03f5 (the
acceptance below) only three stay larger: expr-tsr-shift-top, expr-build
and expr-build-runerrs. Task 3.2 makes expr-tsr-destination (21,632 ->
21,628) and FUN_EXAMPLE9 (74,140 -> 74,128) smaller than before slice 2,
so their `PREV_GROW` entries are stale against cdfeb03f5. No other
executable of any set is larger; no library file and no file TED writes
differs.

## What changed, by set (prev cdfeb03f5 against 1cc881d19)

Task 3.1: 213 bug-orig, 149 tests/blitz2, 94 matrix and 25 regression
drivers, 131 CD sources (28 smaller, 103 the same size, -1,676 bytes in
sum), the corpus passes (50, 50, 1, 1), 10 site example executables, 3
compiles of `ted_ab`. Task 3.2: 23 CD sources (14 smaller, 8 the same
size, FUN_EXAMPLE9 larger; -220 bytes in sum against 9bd1c4c64), 10 + 10
corpus programs, 12 matrix, 2 bug-orig and 9 tests/blitz2 drivers, all
smaller but FUN_EXAMPLE9. Every corpus output is as expected, the CD
table is the same in result, line and message.

## Acceptance (the batch of slices 1 and 2)

A clean rebuild (`cmake --build --preset amiga --clean-first`, prev
cdfeb03f5, `PREV_NOTLARGER` on, the union of `slice2-3.1.txt` and
`slice2-3.2.txt`, 732 entries) without a warning. Not built: tests/ab3
and `blitz2-ab3` (AB3 mode suspended).

- `ctest --preset all`: 2,897 of 2,899 passed; `corpus_cd_prev` and
  `blitz2_expr_tsr_destination_prev` failed on the stale `PREV_GROW`
  entries of FUN_EXAMPLE9 and expr-tsr-destination (above). With
  `PREV_GROW` the three entries that stay larger, the prev tests of the
  four (`corpus_cd_prev`, expr-tsr-destination, expr-tsr-shift-top,
  expr-build) pass.
- `ctest --preset bug-orig`: 19 of 26 fail on purpose (REPRODUCED);
  of the 7 that pass, `bug_orig_bundle_50` is the runner of a bundle
  whose members are judged by their own tests (all REPRODUCED), the other
  6 are snitch tests of the C libraries (debuglib, crunchlib, sortlib),
  whose libraries are byte-identical to prev's. No open compiler test
  turned FIXED.
- `ctest --preset originals`: 1,738 of 1,739; the cell `orig210,cd` of
  `bug_orig_rishapeslib_lecludgeshapes_odd_cmap_68000__odd_cmap_originals`
  (the original compiler with the CD's libraries, which this slice does
  not touch) ended by the time limit instead of its declared crash after
  a 45 s wait for an emulator slot; it passed in two runs alone.
- `ctest --preset perf`: 25 of 25.
- `ctest --preset host` after each task: 243 of 243; `test_exprarith`
  with `-DHOST_SANITIZE=ON` (a separate host build): 32 test cases pass.
