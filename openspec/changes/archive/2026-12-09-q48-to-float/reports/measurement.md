# Measurement (task 2.1)

A scratch build of main at f1cee1f33 plus task 1.1 (ba89acc2b) with the
change of task 3.1 written out but not committed: compilerlib's `q48tof`
at `$D61B` (header `$d600,$d61c`, 68000 assembler as design D3: d2 saved,
one stack slot for the fraction test), `p5q48tof` through `domylib`, the
three prep marks of `getffpbase` for the conversion (`p5q48tof`'s prep,
`evalexit`'s Float form of an untyped parameter, `ETC_TOFLOAT`) replaced
by `q48tof`, and `p5encode`'s `case T_FLOAT` taking `exprarith_q48_ffp`
for a value of Quick class (exact in 1/65536). Prev build: f1cee1f33,
`-DPREV_NOTLARGER=ON`, `PREV_INTENDED` and `PREV_GROW` empty; run
`ctest --preset all -R 'prev|corpus|compiler_|site_examples|ted_ab'`
(2026-12-09, a1200 and volamos as the passes choose; BB2 mode only, AB3
mode is suspended and not built).

## Correctness of the scratch build

- `libtest compilerlib` (`libs_emulator`) with `q48tof` added to
  `libtest_q48` (edge pairs, their low halves sign-extended, the random
  pairs, Quick values and wide values with a half; kept registers d2-d7,
  a0-a6) against `exprarith_q48_ffp`: passed.
- A probe model test (`fixed = 1289`, port cell, not committed): every
  value of the issue's table and the spec delta (`q1/b3+f0` $AAAA003F,
  `q1/b3+q1/b3` $AAAA0040, `-(q1/b3)` $AAAA00BF, `q1/b3+q1` $AAAA8041,
  `qn/b3+f0` $AAAB00C0, `qa*qb+f0` with 1/65536 $80000031 and its negation
  $800000B1, `(q256+qe)+f0` and `t.q=q256+qe : t+f0` both $80000049,
  `ql*wm+f0` $927CA052, `(lx+qh)+f0` and `(lx+q3h)+f0` $80000058,
  `1.0/3+f0` $AAAA003F, a 48.16 `Select` with a Float `Case` and a Float
  `Select` with a 48.16 `Case`): all passed.
- The rest of `ctest --preset all` (2244 tests, without the prev
  comparisons and the corpus): passed except three cases whose checks hold
  the values of the bug (below, "Tests whose expected values change").

## The count per set

| Set | Compared | Differ | Larger | Smaller | Same size |
|---|---|---|---|---|---|
| Compiler tests compiled by both (`blitz2_*_prev`, `bug_orig_*_prev`, `regression_*_prev`, `corpus_exprmatrix_*_prev`; with their `-runerrs` compiles) | - | 247 | 224 | 22 | 1 |
| Corpus (`corpus`, `corpus_runerr`, `corpus_serial`, `corpus_serial_runerr`) | - | 36 | 34 | 2 | 0 |
| The CD, BB2 mode (`corpus_cd_prev`) | 724 | 129 | 124 | 5 | 0 |
| The CD, AB3 mode | not built (AB3 mode suspended) | | | | |
| Site examples (`site_examples_run`; the other groups and `site_examples_compile`: none) | 49 | 22 | 21 | 1 | 0 |
| `ted_ab` (`Cc-Pc`) | - | 3 | | | |
| Library files (`prev_results`) | 794 | 1 | | | |

Total: 434 executables differ, 403 of them larger, 30 smaller, 1 the
same size; the `ted_ab` entries are `06-compile`, `29-cmp-t06_flow` and
`29-cmp-t11_math` (the compiled `t01_int`, `t06_flow`, `t11_math`); the
library file is `libs/compilerlib/compilerlib.obj` (`blitz2/acidlibs`,
`blitz2/deflibs` and every other library file unchanged).

A second scratch run without the fold's change (only the routine and the
call sites) gave the same list of differing executables with the same
sizes, and the CD's table the same hash for every source: **no folded
constant moves in any of these sets** (the band needs a constant
expression of Quick class with a fraction whose bits all lie below the
24-bit mantissa except the rounding bit, as 256 + 1/65536).

## By the size of the change

| Change in bytes | Executables | Meaning |
|---|---|---|
| +132 | 343 | compilerlib was linked already, no conversion site: the routine alone (compilerlib is copied whole) |
| +28 to +80 | 38 | the routine, one or two conversion sites 52 bytes shorter each (+80: 33, +28: 4, +76: 1) |
| 0 | 1 | `select-fraction-runerrs` |
| +1336 to +2652 | 22 | compilerlib linked only now (its 2682 bytes), less the shorter sites; the four of +1336/+1340 also leave out a library they needed only for the conversion (presumably ffplib: `getffpbase` is no longer called) |
| -4 to -2936 | 30 | compilerlib linked already; several sites shorter, or a library no longer linked (-2936, -2260: `print-a-agree-01`, `print-b-agree-01`, `expr-pair-call`) |

Programs that now link compilerlib and grow by all of it (22; five of
them):

| Executable | Before | After | Source of the conversion |
|---|---|---|---|
| CD `BUM9B/BUM9EXAMPLES1/USERCODE/DYNALIST.BB2` | 14528 | 17180 | a 48.16 value converted to a Float (not traced to its line) |
| site `compared-with-original/expressions/type-system` #1 | 5552 | 8128 | `NPrint w+v+q` (a 48.16 sum to `NPrint`: the Float form of an untyped parameter) |
| site `.../type-system` #20 (`-19` in the test) | 5432 | 8064 | `NPrint x LSR h` and the other shifts printed |
| `blitz2_expr_tsr_float_top_prev` | 12912 | 15536 | Float tops of 48.16 subtrees (`tests/blitz2/expr-tsr-float-top.test.bas`) |
| `blitz2_expr_tsr_shift_count_prev` | 18444 | 21076 | `NPrint x LSL q2` and the like (`tests/blitz2/expr-tsr-shift-count.test.bas`) |

The others: `expr-tsr-const-bitshift`, `expr-tsr-shift`,
`expr-tsr-shift-point`, `expr-tsr-whole-width`, `expr-fold-shift`,
`expr-tsr-fold`, `compiler-compare-right-operand-refused-const-shift`,
`compiler-expr-1235-print-a-now-01`, `-print-b-now-01`, `-df-a-now-01`,
`-df-b-now-01`, `-pf-a-now-01`, `-pf-b-now-01`, the expression matrix's
`df-a-agree-01`, `df-b-agree-01`, `pf-a-agree-01`, `pf-b-agree-01`.

## Values that change at a conversion site

Every conversion of a 48.16 value whose bit 0 is set, or that has more
than 24 significant bits, gives other bits. Examples (old -> new):

| Line | Old | New |
|---|---|---|
| `x.f=q1/b3+f0` (#1289) | $AAA8003F | $AAAA003F |
| `t.f=(a1/180.0)*r` with `a1.w=60` (site page type-system #8; `expr-tsr-const-point`, case `cd_wbsnake_angle`) | $AAA8003F (.333313) | $AAAA003F (.3333282) |
| `f(i)=(i*7 MOD 10)/3-1.5`, i=1 (corpus `t10_sort`) | .833313 | .8333282 |
| `kv2.f=ka/kb*3` with `ka=1`, `kb=3` (`const-fold-values-quick-class`) | $FFFC0040 | $FFFF0040 |
| `rf=0.1-vq-vw` with `vq=2.75`, `vw=3` (`expr-tsr-const-point`, `constant_left_in_a_chain`) | $B4CCC0C3 | $B4CCE0C3 |

## Expected outputs and tests that change with the fix

These hold the values of the bug and change in task 3.1 (not named in
the proposal):

- `tests/corpus/expect/corpus/t10_sort.fixed-1216.out` and
  `tests/corpus/expect/corpus_runerr/t10_sort.fixed-1216.out`, lines 8-9:
  `.833313` -> `.8333282`, `7.833313` -> `7.833328`.
- `tests/site-examples/expect/default/page-compared-with-original-expressions-type-system-8.out`
  (`.333313` -> `.3333282`) and the page's text itself,
  `site/src/content/docs/docs/compared-with-original/expressions/type-system.md:253`
  (`port: .333313`): a site change (`ctest --preset site`), although the
  user chose no website row for #1289.
- `tests/blitz2/const-fold-values-quick-class.test.bas` (kv1, kv2, kv3:
  the comment calls them "#1289, open, not analysed"; kv1 is $AAAA0040,
  kv2 $FFFF0040, kv3 $C30B6E3C with the fix),
  `tests/blitz2/expr-tsr-const-point.test.bas` cases `cd_wbsnake_angle`
  (`product` $AAAA003F, `cos_term` $C8000F44) and
  `constant_left_in_a_chain` (`float_chain` $B4CCE0C3).

## Sizes

| | Before | After |
|---|---|---|
| compilerlib in an executable | 2550 bytes (2570 with runtime error checking) | 2682 (2702) |
| `compilerlib.obj` / `compilerlib.big` | 3348 / 3356 | 3504 / 3512 |
| `q48tof` | - | 132 bytes in the executable (156 in the library file with its token entry) |
| `blitz2-compiler` | 212644 | 212760 (+116: the embedded compilerlib +156, the compiler's code 40 bytes shorter) |

## Speed

`ctest --preset perf -R bq48` before and after: no loop of `bq48`
converts a 48.16 value to a Float (`wwmulhaddz` adds the Quick `z`, not a
Float: 354.7 cycles both times); the other loops within 0.2 cycles. A
scratch loop `fr=q/w+f0` (`q.q=2.5`, `w.w=3`, `fr.f`, `f0.f`; task 4.1's
`fqdivbaddf` with a Word divisor) measured 2456.1 cycles per iteration
with the inline mathffp sequence and 1541.6 with `q48tof`: about 915
cycles fewer per conversion.

## Against the proposal's "Impact"

The kinds of change are those the proposal names; nothing else changes.
The numbers it left to this measurement: 434 executables, 403 larger
(343 by the routine alone, 22 by all of compilerlib), the CD 129 of 724;
no folded constant moves. Not named in the proposal: the expected
outputs of `t10_sort` (corpus), of the site example type-system #8 and
the text of its page, and the checks of three cases of two model tests
that hold the bug's values.
