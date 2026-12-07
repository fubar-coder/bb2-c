# Slice 1: the Float-class fold by D2f (task 2.3)

Base main ab0c81107; prev = ab0c81107 with `PREV_NOTLARGER=ON`, no
`PREV_GROW`. The list: `prev-intended/2.3.txt` (14 entries). Findings:
design.md, D2, "Findings of task 2.3". Tasks 2.1 and 2.2 change no
program of the compiler (test infrastructure).

## Sizes of the programs

| Program | ab0c81107 | task 2.3 | Difference |
|---|---|---|---|
| `blitz2` (`blitz2-compiler`) | 218,296 | 219,684 | +1,388 |
| `tedstub-c` | 188,456 | 189,852 | +1,396 |
| `ted` | 252,604 | 254,072 | +1,468 |
| `blitz2-ab3` | not built | not built | AB3 mode suspended |

By the link map (LTO, so by neighbourhood): `p5encode` +360 (the
fallback's call, R1 instead of `SPFlt`/`SPDiv`, `Pi` alone), `p5qdec` and
`p5ffpfall` about +500, the decimal walk of `cv_node` and
`exprtyping_constvalue_dec` about +210, `p5decval` in `p5elemdone` about
+250, `exprarith_q_ffp` and `ffpround` the rest; `p5pifold` and `p5hasflt`
-50 and less. The design's estimate for the three parts was +350 to +800
(D2f, R1, the fallback): the 64-bit shifts, compares and divisions are
long on the 68000.

## The benchmark (cycles per call, A500)

`ctest --preset perf` on the commit: 24 of 24 passed, every command of
every program within its budget. The loops of `bexpr` (one run; constant
folds are not in them, so no value moved beyond the run's noise):

```
command                      cycles   budget     target  factor  loop
bexpr.qconst                   29.8       34       30.1    0.99  q=0.9
bexpr.fconst                   29.9       34       29.9    1.00  f=0.5
bexpr.fnegconst                31.7       36      115.2    0.28  f=-2.5
bexpr.lconstf                  29.9       34      195.0    0.15  l=1.9
bexpr.lmulf                   987.9     1003      989.4    1.00  f=l*f1
bexpr.qaddf                   607.1      615     2078.1    0.29  f=x+f1
bexpr.idx2                    247.3      255      247.2    1.00  c=a2(w1,w2)
bexpr.idx2c                   238.9      245      240.9    0.99  c=a2(1,2)
bexpr.idx2l                   252.9      257      250.9    1.01  c=a2(l1,l2)
bexpr.idx2e                   290.9      299      292.7    0.99  c=a2(w1+1,w2+1)
bexpr.wneg                     31.8       34       35.3    0.90  l=-1
bexpr.wplusl                   57.1       63       58.9    0.97  l=w1+l1
bexpr.lmod256                  50.8       55       61.0    0.83  c=l MOD 256
bexpr.qparm                   123.4      128      125.1    0.99  q=QLimit(0.9,0,1)
bexpr.fmul2                   578.4      588      578.4    1.00  f=2*f1
bexpr.idx2w                   299.0      314      307.5    0.97  c=a2(1,jw*kw)
bexpr.ldiv16                   79.3       83     2826.7    0.03  c=ln/16
bexpr.wdiv16                   61.1       65      186.5    0.33  w=wn/16
bexpr.wldiv16                  79.2       84     2826.8    0.03  c=wn/16
bexpr.wldiv10                 202.8      208     2822.1    0.07  c=wn/10
bexpr.strcmpq                1255.8     1272          -       -  q=(sa$<sb$)*1.5
bexpr.bytemulq                411.7      421          -       -  q=bb*1.25
```

## The values that moved (each with its form)

| Form | Before (ab0c81107, the originals) | Now (D2f) | Where |
|---|---|---|---|
| `q=0.1*3` | $4CCB | $4CCC | const-fold q1, point-literals q1 |
| `q=0.3*3`, `q=0.3+0.3+0.3` | $E664 | $E666 | point-literals q2, q7 |
| `q=1.1*1.1` | $135C1 | $135C2 | point-literals q3 |
| `q=0.7*10` | $6FFFE | $70000 | point-literals q5 |
| `q=-0.1*3` | $FFFFB335 | $FFFFB334 | point-literals q6 |
| `q=100.3*2` | $C89998 (the original $C8999A) | $C89999 | quick-decimal q4 |
| `z1.q=352/(260*0.05)` | $1B1562 | $1B13B1 | CHECKBOARD.BB2:16, point-literals cz1 |
| `z2.q=352/(80*0.05)` | $580581 | $580000 | CHECKBOARD.BB2:17, point-literals cz2 |
| `f=0.1*3*10` | $C0000142 | $C0000042 | const-fold f8, point-literals tf1 |
| `f=1.0/3+1.0/3` | $AAAAAB40 | $AAAA0040 | const-fold f9, point-literals kf1 |
| `f=1.0/3*3` | $80000041 | $FFFF0040 | point-literals kf2 |
| `f=1.0/3.0/7.0` | $C30C313C | $C30B6E3C | point-literals kf3 |
| `ang1.q=(2*Pi)*(4/200)` | $202B | $2026 | LINE_TORUS1-6, point-literals pa1 |
| `f=1.3+0` | $A6666741 | $A6666641 | point-literals lf2 |
| `q=-1.3*3`, `q=-1.3*10`, `q=1.3*10` | $FFFC199C, $FFF30008, $000CFFF8 | $FFFC199A, $FFF30000, $000D0000 | point-literals gqc1-3 (the user's answer) |
| `f=0.001*0.001` | $8637BE2D | $8637BD2D | t02_float.bas:8, point-literals of3 |
| `If 0.1*3=0.3` | false (the original true) | true | const-fold-values-compare mb1 (#1293) |

Every row is one of design D2.4's (or the guard's Quick forms, or #1293):
none moves by more than one bit outside D2.4's lists. Unchanged: the
guard's Long and Word cases, every constant evaluation (`const-eval`,
`const-fold-values-pi`: `#p=Pi` 3), the matrix, the other value tests of
1.1 (`overflow_forms`, `literal_forms`, `pi_folds`, `divisor_exact_zero`
$80000057, `long_literal` $9F9ADD40).

## Task 2.4 (2026-12-07): the cross-reduction in `rq_op`

`rq_op` (exprtyping.c) reduces crosswise before the cross products of `*`
(gcd(a.n, b.d), gcd(b.n, a.d)) and `/` (gcd(a.n, b.n), gcd(a.d, b.d): the
numerator and the denominator of a quotient are a.n*b.d and a.d*b.n, so
the reducible pairs are the ones that stand on one side of the quotient
line after the inversion; D2.7's wording "gcd(a.n, b.d), gcd(b.n, a.d)"
holds for the product). `gcd64` takes the absolute value of both
arguments (b.n of a divisor can be negative). `+` and `-` stay as they
are: D2.7 names no reduction for them. The decimal walk of task 2.3 has no
rational routine of its own: `p5decval` keeps `dnum`/`dden` of a literal
and the folds go through this `rq_op`, so the one change covers them.

Test: `test_exprtyping.cpp`, "the decimal value reduces crosswise before it
multiplies (D2.7)": `2147483640.0 * 2147483640.0 * 0.3` (1.4e19 overflows,
the value 1.38e18 does not), the same divided by `0.3` and by `-0.3`, and
`0 / -0.3`; it fails without the change (cases not known) and passes with
it.

Size of `blitz2-compiler`: 219,684 before, 220,456 after (+772; text
186,212 to 186,960).

Result: measured on branch commit df8074fa7 (not merged); no value moved over the sets (prev 1147/1147 with an empty list). Discarded by the user on 2026-12-07 ("Verwerfen (Recommended)": +772 bytes without effect in the sets; an overflowing form keeps the FFP fallback).
