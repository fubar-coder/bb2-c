# Integration (task 6.2)

Base: main b796f0d7d (slices 1 to 4 merged). Compared with e80cc740a, the
commit before task 2.1. Clean rebuild in a worktree, no warnings
(`build.log`: 0 `warning:`), prev build of e80cc740a built by the
ExternalProject, `-DPREV_NOTLARGER=ON`, no `PREV_GROW`.

## Acceptance

Configuration: `cmake --preset amiga -DBLITZ2_PREV=e80cc740a
-DPREV_NOTLARGER=ON -DPREV_INTENDED=<union>`. The union of the 17 lists in
`prev-intended/slice*.txt`, deduplicated: 827 entries after the changes
below (`prev-intended/union-6.2.txt`, one entry per line; the entries are
`TEST:NAME` of the comparisons with the prev build; no library file
entry). Libraries (`prev_results`: acidlibs, deflibs, every library file)
and the files TED writes do not differ.

| Preset | Result |
|---|---|
| `ctest --preset all` | 2922 tests; 2919 passed, 3 failed (below), after the union was corrected the 3 pass |
| `ctest --preset bug-orig` | 26 tests, 19 fail on purpose, as in slice 4's run: all REPRODUCED, none BROKEN, none FIXED |
| `ctest --preset originals` | 1747 tests; 1745 passed, 2 failed under load, both pass alone (issue #1287): `bug_orig_compiler_resmacs_textlen_max__macro_text_max_originals`, `bug_orig_iffmakelib_saveshape_depth_zero__depth_zero_originals` |
| `ctest --preset perf` | 25 of 25 passed |

The first `all` run was started with a union whose lists were joined
without separator (a mistake of mine in building the argument; the runner
refused it at once) and stopped; the run reported here used the correct
union. The three failures of that run, all in the comparison with
e80cc740a:

* `blitz2_expr_div0_notree_prev`: two stale entries,
  `expr-div0-notree/expression.bas` and `expr-div0-notree/tiny.bas` (both
  sources do not compile, in both compilers; no difference). Dropped from
  the union. The entry `expr-div0-notree` stays (executable differs, same
  size 12,200).
* `blitz2_const_eval_prev` and `blitz2_const_eval_errors_prev`: not in any
  slice's list (the tests were added in slice 3 and compared with that
  slice's own prev). Against e80cc740a: const-eval 13,988 against 14,000
  bytes (12 bytes smaller; the result is "ok" in both, only the size
  differs), const-eval-errors 12,104 against 12,104 (same size, other
  code; all 37 error cases give the same result). Both are constants
  evaluated by the pass instead of the build (slices 1 and 3): code
  differs, outputs and messages are the same. Added to the union.

After the correction the three tests, `prev_results` and `prev_stale`
were run again and pass; the whole of `all` was not repeated (the change
touches only these entries).

No executable is larger than against e80cc740a: no `GROWN` line in the
run. The growths of slice 2 (expr-tsr-shift-top, expr-build,
expr-build-runerrs; FUN_EXAMPLE9) are gone by now. Unlisted differences
other than the two above: none; no output, result or message change.

## Sizes

`m68k-amigaos-size` (text / data = the a4 area / bss) and file size:

| Program | e80cc740a | now | Difference |
|---|---|---|---|
| `blitz2-compiler` | 213,460 (179,776 / 32,664 / 13,204) | 218,296 (184,876 / 32,624 / 12,180) | +4,836 (code +5,100, a4 -40, bss -1,024) |
| `tedstub-c` | 183,096 | 188,456 | +5,360 |
| `ted` | 247,224 (184,440 / 51,916 / 13,552) | 252,604 (189,740 / 51,876 / 12,528) | +5,380 |
| `blitz2-ab3` | not built (AB3 mode suspended) | not built | |

The a4 area of `blitz2-compiler`: 32,664 -> 32,624 bytes (-40); of `ted`
51,916 -> 51,876.

## Free memory on the 1 MB A500

Procedure of `tasks/dungen-memory.md` by hand (no `memdrv`/`memwatch` of
the tree: the sampler `memwatch` from that file, `amiga_run --machine a500
--cold`, Kickstart 1.3), DUNGENPAL.BB, RWE acidlibs/deflibs, DEFAULTDBUG,
`blitz2-compiler` of e80cc740a (the prev build's) against now. Userlibs:
"6" = the six the source uses (CD OTHERLIBS: ROMULUSPRTLIB, RIPACKLIB,
RIAMOSFUNCLIB, ELMOREHARDWARELIB, ELMORESYSLIB, ELMOREDOSLIB); "57" = those
and the 51 files of the RWE variant's `userlibs/rwe` (not the analyst's
set of 64: its composition is not recorded). "low" = lowest chip + fast
free during the compile (the sampler samples every tick, so a short
peak can be missed: the repeats differ by up to 0.2 KB, one run by 46 KB,
see below).

| Layout | Libs | free before | e80cc740a: low | now: low | Change in free memory |
|---|---|---|---|---|---|
| 512 KB chip + 512 KB slow | 6 | 794 KB | out of memory (low 2.2 KB) | out of memory (low 17 KB) | both fail |
| 1 MB chip | 57 | 794 KB | out of memory at start (low 87.6 KB) | out of memory at start (low 85.4 KB) | both fail; -2.1 KB |
| 1 MB chip + 512 KB slow | 6 | 1,319 KB | compiles, low 285,992 / 285,824 / 285,880 | compiles, low 283,648 / 283,768 / 283,656 (one run 239,448) | -2.2 KB |
| 1 MB chip + 512 KB slow | 57 | 1,319 KB | out of memory in the compile (low 275.6 KB) | out of memory in the compile (low 264.9 KB) | both fail |
| 1 MB chip + 1 MB slow | 6 | 1,843 KB | compiles, low 810,112 | compiles, low 807,976 | -2.1 KB |
| 1 MB chip + 1 MB slow | 57 | 1,843 KB | compiles, low 610,472 | compiles, low 607,912 | -2.6 KB |

No layout changes from failing to compiling or the reverse: the compiler
that needed 1.5 MB still does, and the 1 MB A500 still cannot compile the
program. The free memory is 2.1 to 2.6 KB lower now, in every layout that
compares. The executable written for DUNGENPAL.BB is 736 bytes smaller
(188,920 against 189,656 with 6 libraries; 188,920 against 189,656 with
57 too: a result change of the intended kind, the fold and constant forms).
The outlier (first run, 1 MB chip + 512 KB slow, 6 libs, now: 239,448)
did not repeat in two further runs; the memory there is exhausted down to a
few hundred KB and the sampler's tick can catch a transient peak: the low
of the layout is taken from the three agreeing runs.

## The saving against the design and the gap

The design (`design.md`, "Saving") estimated net -3.5 to -5 KB of code and
-2 KB of data, 5.5 to 7 KB of free memory, against the gap of 23 to 28 KB
after compiling (#1282). Measured:

| Slice | Design estimate (code) | Measured `blitz2-compiler` | Why |
|---|---|---|---|
| 1 (incl. 2.7) | +0.3 to +0.8 KB | +3,924 | the literal conversion of the pass (`exprarith_lit_conv` 64-bit arithmetic, `p5litconv`, `p5litbuild`, `p5constconv`, `p5constbuild`, ...), 2,488 of it with task 2.1; 3 to 5 times the estimate |
| 2 | -1.5 to -1.7 KB | -124 | only `p5same`, `p5eq`, `p5eqbin`, `p5result`, `p5lossless` could go (-908); the rest of the counted routines are still used by `P5F_KEEP` until task 4.2; task 3.2 adds `p5divpow2`, `p5divwordconst`, `p5divshift` (+784) |
| 3 | -2.0 to -2.4 KB code, -2 KB data | -264 code; -1,024 bss (`foldnotes`), -1,024 heap (`constpcat`, in 5.4) | fold removal -800 only (the pass needs `p5buildvalue`, `p5foldchain`, ...); `p5divzero` -52; `p5constresult`, `unitdrop` +588 (the fallback path of constant evaluation stays) |
| 4 | -0.6 to -1.3 KB | +1,300 | removal -2.1 KB against additions of +3.4 KB: the split walks (`typed_pre/post/bin`, `p5applypre/post`, ... 5.2: +2,376), the leaf and the Quick narrowings (5.3: +976); 5.4 (the code-run path gone, -188, and the reworks after it) -2,052 |
| Sum | -3.5 to -5 KB code | +4,836 (code +5,100) | |

The compiler is 4.8 KB larger than before the change (2.3 %), not 3.5 to 5
KB smaller: every slice's additions were larger than estimated and the
removals smaller, because the routines the removals counted stay in use
until the later slices (the stop rule of task 5.4, `reports/slice4.md`:
the build's typing without `cmpconst` and `ownleft` is a later change).
The data (bss) fell by 1,024 bytes and the heap by another 1,024 as
estimated. In free memory this gives -2.1 to -2.6 KB instead of +5.5 to
+7 KB, and the gap of 23 to 28 KB is not closed by this change; it is 2 to
3 KB wider. What the change brought is the one emitter (the passes'
forms in the sources of the corpus: smaller executables, none larger), not
memory of the compiler. The follow-up named in `tasks.md` (the build's
typing without `cmpconst` and `ownleft`, the libraries used by the pass's
decisions only) is where the build's code can still go.
