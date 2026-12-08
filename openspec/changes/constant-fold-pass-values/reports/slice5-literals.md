# Task 7.1: every Float literal as its nearest FFP value, measured

Design D11 item 4; inventory `reports/fold-exceptions.md` 2.2. Base main
735f43891 (its code equals 8d543e34e's), prev = 735f43891 with
`PREV_NOTLARGER=ON`. Measured on 2026-12-08 in a scratch build; nothing of
the compiler change is committed.

## The scratch change

Every value of a literal comes from the reader (`libcall.c`): the lone
literal's `P5(k)->ffp` in `p5encode` (`eval.c:6017-6023`), the Float
reading of `exprtyping`'s constants (`exprarith.c:643`) and the constant
evaluation all take its FFP value; a fold takes the literal's decimal value
(`p5decval`) and rounds once (`exprarith_q_ffp`). So the change is two
lines in the reader: every literal with a point or an exponent takes
#1239's exact path (`decffp`, `exprarith_dec_ffp`) instead of the
original's (SPFlt of the whole part, SPFlt of the fraction / SPFlt of
10^digits, SPAdd; an exponent by SPMul/SPDiv with the table `facts`):

```
fetchnum:  exact = litbig || numval >= 0x800000;   ->  exact = TRUE;
fetchfrac: fetchpoint2(type, data, TRUE, FALSE)    ->  fetchpoint2(type, data, TRUE, TRUE)
```

`p5encode`'s lone-literal branch then gives the same value as the fold
(`f.f=1.3` and `f.f=1.3+0` are both $A6666641); it needs no change of its
own for the values (task 7.5 may still drop it as a simplification).

## Runs

* `ctest --preset all -R 'prev|corpus|compiler_|site_examples|ted_ab'`:
  1,149 tests (the preset's label filter applied), 10 not passed: the 8
  prev comparisons below, the case `compiler-point-literal-overflow`
  `unchanged`, and `ted_ab` (not run: its fixture `corpus` failed on
  `t40_print`'s expected output). Build without warnings.
* `ted_ab` again with `t40_print`'s expectation moved in the scratch
  tree and `PREV_INTENDED="corpus:t40_print"`: passed (`Cc-Pc` equal: TED
  writes the same files).
* The tests with an affected literal outside the regex (from the scan
  below): `blitz2_const_fold_values*`, `blitz2_expr_float_point_compare*`,
  `blitz2_expr_fold_compare_point*`, `blitz2_expr_modpow2*`,
  `blitz2_expr_tsr_const_point*`, `corpus_exprmatrix*`, `t141`,
  `bug_orig_const_fold_values_point_literals*`,
  `bug_orig_printlib_ffptoascii_tiny_overflow*`,
  `bug_orig_compiler_point_literal_overflow*`.
* `ctest --preset host`: 243 of 243 passed.

## Results that change

8 entries, all in the port's own tests and corpus; the list is
`prev-intended/7.5-measured.txt`.

| Set | Changed | Of |
|---|---|---|
| CD executables (`corpus_cd_prev`) | 0 | 724 sources (496 compile) |
| corpus (`corpus`, `corpus_runerr`) | 2 (`t40_print` in both) | 74 / 138 checks |
| compiler tests (`compiler_prev`, `*_prev` of the test model) | 6 | all `*_prev` of the run |
| site examples (`site_examples_run`, `_compile`, variants) | 0 | |
| TED (`ted_ab`, `Cc-Pc`) | 0 | |
| libraries, `acidlibs`, `deflibs` (`prev_results`) | 0 | |
| expression matrix (`corpus_exprmatrix_*_prev`) | 0 | |

The 6 compiler tests: `const-fold-values`, `const-fold-values-no-value`,
`const-fold-values-operand-types`, `expr-float-point-compare`,
`expr-fold-compare-point`, `compiler-point-literal-overflow`. No
executable changed size (each differing pair has the same length); only
the FFP longwords of the literals below changed.

## The changed literals

Found by comparing the longwords of each differing pair of executables
(prev against scratch):

| Literal | Old (original's path) | New (nearest) | Distance | Where |
|---|---|---|---|---|
| `1.3` | $A6666741 (1.30000007) | $A6666641 (1.29999995) | 1 ulp | `const-fold-values*`, `expr-fold-compare-point`, `compiler-point-literal-overflow` |
| `-1.3` | $A66667C1 | $A66666C1 | 1 ulp | `const-fold-values*` |
| `2.6` | $A6666742 (2.60000014) | $A6666642 (2.59999990) | 1 ulp | `expr-float-point-compare` |
| `1E+17` | $B1A2BD79 | $B1A2BC79 | 1 ulp | `t40_print` (`facts[17]` is not the nearest Float) |
| `9E+17` | $C7D7157C (9.0000009e17) | $C7D7147C (9.0000002e17) | 1 ulp | `t40_print` |
| `1E+18` | $DE0B6C7C | $DE0B6B7C | 1 ulp | `t40_print` (`facts[18]` is not the nearest Float) |
| `3E-16` | $ACF02F0D (2.99999985e-16) | $ACF0300D (3.00000012e-16) | 1 ulp | `t40_print` |
| `9E+18` | **$FFFFFF7F** (9.223371e18, the largest Float) | $F9CCD97F (9.0000002e18) | **406,310 ulps (2.4 %)** | `t40_print`, `const-fold-values-no-value`, `printlib-ffptoascii-tiny-overflow` |

Seven of the eight differ in the last bit only. **Surprise: `9E+18`**
moves by 2.4 %: the original's path reads it as the largest Float,
$FFFFFF7F, although 9e18 is below it (9.2233715e18). The cause is the
exponent step: `9` ($90000044) times `facts[18]` ($DE0B6C7C) has the
exponent $80 before the product (0.5625 * 0.867 = 0.488) is normalized,
and SPMul saturates on it (the cause is read from the operands, not traced
in mathffp; measured is the value: the prev executables hold $FFFFFF7F,
and `t40_print.orig.out` shows the original's 9.223371E+18). By that rule
a literal of about 9.0E+18 to 9.22E+18 (a mantissa product below 0.5 at
exponent $80) saturates; `5E+18` does not (its product 0.542 needs no
shift). By the model below `5E+18` still moves by 1 ulp (`facts[18]`), but
no prev comparison holds it (only `printlib-ffptoascii-tiny-overflow`,
whose printed `5E+18` stays). The new reading gives these literals their
value. No compile result or error of the sets
changed; a value of a constant evaluation (`#c=`, `Dim`, `CNIF`) was not
looked for separately (task 7.5's stop rule names it).

No result grew; no other value moved by more than one bit.

## Which tests' expectations move (task 7.5)

* `tests/blitz2/const-fold-values.test.bas` case `lone_literal`, check
  `lf1` (line 64): `$A6666741` becomes `$A6666641` (the planned change:
  `f=1.3` beside `f=1.3+0` equal).
* `tests/bug-orig/compiler/compiler-point-literal-overflow.test.bas`
  (`fixed-orig = 1239`) case `unchanged`, check `p1_3` (line 25): it pins
  #1239's "every other literal keeps the original's value bit for bit"
  ($A6666741); that rule is what item 4 replaces.
* `tests/bug-orig/libs/printlib-ffptoascii-tiny-overflow.test.bas`
  (`fixed-orig = 241`), check `largest`: it uses `9E+18` as "the literal
  9.223371E+18, the largest FFP number"; now `Str$(9E+18)` is `"9E+18"`.
  The test needs another way to the largest Float (a `Poke.l` of
  $FFFFFF7F as its other cases do, or the literal `9.223371E+18`), its
  `[asserts] output` and probably its `[deviations."libs=cd"]` cell
  (not measured: the CD libraries' cell was not run).
* `tests/corpus/expect/corpus/t40_print.fixed-234.out`: line 54
  `float [9.223371E+18]` becomes `float [9E+18]`, line 79
  `[900000100000000000]` becomes `[900000000000000000]` and
  `[.0000000000000002999999]` becomes `[.0000000000000003]` (measured
  with the scratch build; `t40_print.orig.out` is the original's output
  and stays).
* Executables only, their checks unchanged: `const-fold-values-no-value`,
  `const-fold-values-operand-types`, `expr-float-point-compare`,
  `expr-fold-compare-point`.

## Literals that are not exactly a Float

A text scan (throw-away, not part of the build) of the decimal literals
with a point or an exponent, modelling the original's path as SPFlt,
SPDiv, SPAdd and SPMul/SPDiv by `facts` each rounded to the nearest (the
model gives $A6666741 for `1.3`; it does not model SPMul's saturation):

| Set | Distinct literals | Not exactly a Float | Original's path not the nearest |
|---|---|---|---|
| CD (the 496 sources that compile; comments included) | 189 | 115 | 2: `1.3` (in a comment), `1.8` (`Data` without a type: a Word) |
| `tests/blitz2` | 169 | 59 | 3: `1.3`, `2.6`, `9E+18` |
| `tests/bug-orig` | 106 | 50 | 4: `1.3`, `1E+18`, `5E+18`, `9E+18` |
| `tests/corpus` | 68 | 35 | 6: `1.3` (`t141`'s `Scale`, no Float there), `1E+17`, `1E+18`, `3E-16`, `9E+17`, `9E+18` |
| site examples, `tests/ted-ab`, `tests/bug-port` | 3 | 2 | 0 (a `1.3` in a CMake comment) |

Most literals that are not exactly a Float are read as their nearest
Float by the original's path already (one rounding of the fraction, one
of the sum: they meet the nearest value unless the two roundings go the
same way past a midpoint); the change touches only the few above, the
literals with an exponent of 17 or 18 (the table `facts` holds 10^17 and
10^18 one ulp above the nearest) and the saturating `9E+18`.

## Assessment for task 7.5

The intended prev list of 7.5 is short: 8 entries (6 compiler tests, 2
corpus checks of one program), no CD executable, no library, no TED file,
no site example, no size change. Four tests' expectations move (two of
them `fixed-orig` tests whose wording names the old reading: #1239's
"bit for bit" and #241's "9E+18 is the largest FFP number"). The one
value that moves by more than one bit is `9E+18` (the original's SPMul
saturation; a declared deviation in the kind-B row of 7.5, or its own
original bug, for the coordinator to decide); task 7.5's stop rule ("a
value that moves by more than one bit ... stops the task") hits it.
