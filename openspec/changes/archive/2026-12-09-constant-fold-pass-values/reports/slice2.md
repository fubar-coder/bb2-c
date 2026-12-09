# Slice 2: the values follow the pass (task 3.1)

Base main 16337f93d; prev = 16337f93d with `PREV_NOTLARGER=ON`, no
`PREV_GROW`. The list: `prev-intended/3.1.txt` (14 entries). The rules for
the places without a pass value: `reports/3.1-question.md` and the
coordinator's choices (round `first-release`, coordinator-decisions.md,
"constant-fold-pass-values 3.1: where the pass has no value").

## The measurement

Made with the implementation itself (the rules of the coordinator's choice
applied; a non-lone constant without a value is "Illegal Operand", so a
source of the sets that needed it would fail to compile), then prev with
the list:

- **No source of the sets reaches "Illegal Operand".** Every source the
  prev comparisons compile (the tests, the corpus, the CD, the matrix, the
  site examples: 1,149 comparisons) compiles with the result of the prev
  compiler; only the new test `const-fold-values-fallback` differs, which
  the prev compiler does not compile.
- **No executable is larger.** None of the CD (`corpus_cd_prev` passed:
  the 810 trees, a minus sign `cmpconst` absorbed into a whole literal, are
  written by the pass with the same bytes as by the leaf's code; tasks.md's
  "CD executables change" does not hold), of the corpus or of the site
  examples changes. Changed: 13 test and matrix sources, 5 of them smaller,
  8 of the same size (the list). Remedy B for the 810 was not needed.
- **Group 1** (`t40_print.bas:66` `f=-2.5E-12`): byte-identical (corpus,
  `corpus_runerr`; the new test `const-fold-values-no-value` gives the
  prev compiler's executable).
- **Group 3** (`f=9E+18`): a lone constant taken in its leaf's type keeps
  its leaf's code (D8), unchanged.

## Sizes of the programs

| Program | 16337f93d | task 3.1 | Difference |
|---|---|---|---|
| `blitz2` (`blitz2-compiler`) | 219,684 | 219,256 | -428 |
| `tedstub-c` | 189,852 | 189,368 | -484 |
| `ted` | 254,072 | 253,644 | -428 |

Removed: `p5constkeep`, `p5constsame`, `p5consteq`, `p5constlowered`,
`p5constmodfrac`, `p5raised`, `p5constbuild`, `p5litbuild`, the
build-value branches of `p5constapply` (`p5buildvalue`, `p5foldbuild` from
there) and the `P5F_BUILD` tests of a tree in `p5fast`/`p5bin` (only a lone
constant has the flag now). Added: the lone literal without an exact value
in `p5encode` (Pi's branch), the Float `Mod` of the fallback (`p5ffpmod`,
the steps of `p5fmod` in C), the comparison of the fallback
(`p5cmpfall`, `SPCmp` and the operator's Scc), `cv_cmpbad` in
`exprtyping.c`.

## The benchmark (cycles per call, A500)

`ctest --preset perf`: 25 of 25 passed. The loops of `bexpr` (one run),
unchanged within the run's noise against slice 1:

```
command                      cycles   budget     target  factor  loop
bexpr.qconst                   29.9       34       30.1    0.99  q=0.9
bexpr.fconst                   30.0       34       29.9    1.00  f=0.5
bexpr.fnegconst                31.8       36      115.2    0.28  f=-2.5
bexpr.lconstf                  29.9       34      195.0    0.15  l=1.9
bexpr.lmulf                   987.8     1003      989.4    1.00  f=l*f1
bexpr.qaddf                   607.1      615     2078.1    0.29  f=x+f1
bexpr.idx2                    247.4      255      247.2    1.00  c=a2(w1,w2)
bexpr.idx2c                   239.0      245      240.9    0.99  c=a2(1,2)
bexpr.idx2l                   252.7      257      250.9    1.01  c=a2(l1,l2)
bexpr.idx2e                   291.0      299      292.7    0.99  c=a2(w1+1,w2+1)
bexpr.wneg                     31.8       34       35.3    0.90  l=-1
bexpr.wplusl                   57.1       63       58.9    0.97  l=w1+l1
bexpr.lmod256                  50.8       55       61.0    0.83  c=l MOD 256
bexpr.qparm                   123.6      128      125.1    0.99  q=QLimit(0.9,0,1)
bexpr.fmul2                   578.5      588      578.4    1.00  f=2*f1
bexpr.idx2w                   299.0      314      307.5    0.97  c=a2(1,jw*kw)
bexpr.ldiv16                   79.2       83     2826.7    0.03  c=ln/16
bexpr.wdiv16                   61.1       65      186.5    0.33  w=wn/16
bexpr.wldiv16                  79.1       84     2826.8    0.03  c=wn/16
bexpr.wldiv10                 203.0      208     2822.1    0.07  c=wn/10
bexpr.strcmpq                1255.9     1272          -       -  q=(sa$<sb$)*1.5
bexpr.bytemulq                412.0      421          -       -  q=bb*1.25
```

## The values

No value of the sets moved: the matrix, the corpus, the CD, `const-fold`,
`const-fold-values*` (the guard cases included), `const-eval`,
`expr-tsr-const-point` pass with their expectations of the commit before.
1.1's Quick-class forms of D2.4 (`q=0.7*10`, `q=100.3*2`, `q=-0.1*3`)
already had their D2f values from task 2.3; `const-fold` q2/q3 and
`compiler-quick-literal-wrap` `l_one_minus` keep $75304CCC and $80010007.

What changed in the written code, the values the same:

| Form | Before | Now | Where |
|---|---|---|---|
| a folded whole constant under a wanted Quick the block kept for its build code (`fl.q=$FF00 OR $FF`, expr-tsr-conv-quick case `a_whole_constant_wraps`; the matrix' Quick destinations) | `move.l #65535,d0 : swap d0 : clr.w d0` (the run-time conversion) | `move.l #$FFFF0000,d0` (the converted value, wrapped as that conversion wraps) | expr-tsr-conv-quick, dq-a, dq-b, pq-a, pq-b |
| a constant with a point under a bit operator (`vq AND -1.5`) | the operand $FFFE8000 (the build's -1.5) | $FFFE0000 (its whole part, the pass's) | compiler-expr-1209-*-b-01, the matrix' b sources; the operator's `clr.w` gives the same result |

New value tests (`const-fold-values-no-value`, port and original:
`f=-2.5E-12` $AFEBFF9A, under a Quick and a Long 0, `-9E+18` under a Long
and a Float as its variable form; `const-fold-values-fallback`, the port
only: a Float `Mod` and comparisons by the fallback, each its variable
form's value).

## Findings

1. **A comparison with an unknown exact difference was "equal".** The
   classes' comparison of Float operands (`cv_node`) took the difference
   of two rationals and, where it left int64_t, read its numerator 0 as
   "equal": `If 0.12345678=0.12345678*0.22345678` was true. Since task 2.3
   the decimal values make this reachable with literals of 8 digits (the
   variable form: false). `exprtyping_constvalue` now reports such a
   comparison as not known (`cv_cmpbad`), and the pass compares it by the
   fallback (`p5cmpfall`). Host test and `const-fold-values-fallback`,
   case `fallback_compare_wide`.
2. **The prev compiler does not compile `const-fold-values-fallback`**
   ("SetInt without End SetInt" at line 1 of the test driver's macros, a
   misplaced error): there the block hands a Float-class tree it cannot
   compute (a Float `Mod` beyond the exact values) to the build's code
   (`P5F_BUILD`), which no longer writes numeric operators. The cause was
   not analysed further; with this task such a tree is folded by the
   fallback or is "Illegal Operand".
3. The original (blitz2 1.95) does not compile `const-fold-values-fallback`
   either ("Numeric Over Flow" at the Float `Mod`; it refuses
   `0.12345678^3` in a comparison too), so the test runs on the port only.
