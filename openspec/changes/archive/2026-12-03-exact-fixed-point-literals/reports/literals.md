# The literals whose reading changes (task 1.1)

Date: 2026-12-03. Measured on the emulator (`corpusrun pass --observe`,
machine a1200): `ref` = the CD's blitz2 2.10 with the CD's DEFLIBS and
ACIDLIBS; `port` = the port at the merge base 542787907 (before #1250) with
the same libraries; `new` = the port of the #1250 fix. The sources of the
measurement were throw-away programs printing `Hex$(Peek.l(&q))` and the
Byte values (not kept). The list of the changed results is the prev
comparison of every compiled test, corpus and CD source
(`ctest --preset all -R '_prev|^corpus|ted_ab$|prev_results'`, 818 tests):
only the tests named below differ; no corpus program, no CD source, no
`tests/ab3` source (`ab3_*_prev`, `ab3_cli_prev_*`) and no library file.

## The open question of design.md: `Data.b` with a fraction

| Source | ref (2.10) | port before | new |
|---|---|---|---|
| `Data.b 2.5` | 2 | 2 | 2 |
| `Data.b -2.5` | -2 | -2 | -2 |
| `Data.b 2.999999` (FFP 2.9999990) | 2 | 2 | 2 |
| `Data.b 2.0` | 2 | 2 | 2 |
| `Data.b 2.99999999` | "Numeric Over Flow" (#1239: fraction of 8388608 and more) | 3 (its FFP value 3.0) | 2 |
| `Data.b -2.99999999` | "Numeric Over Flow" | -3 | -2 |
| `b.b=2.5` | 2 | 2 | 2 |
| `b.b=2.999999` | 2 | 2 | 2 |
| `b.b=2.99999999` | "Numeric Over Flow" | 3 | 3 (not whole by its digits: a Float, its FFP value 3.0 converted) |
| `b.b=-2.5` | -2 | -3 | -3 (the Quick -2.5 rounded down: the rule of #1235, unchanged) |

The original's rule: `Data.b` takes the whole part of the magnitude, cut
towards zero (`SPFix` of the positive FFP value), the minus applied
after it. The port keeps that rule and takes the whole part from the
digits, so `Data.b 2.99999999` is 2. No new behaviour beyond the spec is
needed. Under a Byte destination the exact "is it whole" test makes
`2.99999999` a Float (its reading is then the Float one, FFP 3.0): the
value 3 stays.

## The Quick readings (ref, port before, new)

| Source | ref | port before | new |
|---|---|---|---|
| `x.q=30000.3` | `75304D00` | `75304D00` | `75304CCC` |
| `x.q=13333.2` | `34153340` | `34153340` | `34153333` |
| `x.q=128.1` | `0080199A` | `0080199A` | `00801999` |
| `x.q=32767.9999` | `80000000` | `7FFFFFFF` | `7FFFFFF9` |
| `w.q=q2+32767.9999` (`q2=0`) | `80000000` | `7FFFFFFF` | `7FFFFFF9` |
| `y.q=q2+30000.3` (`q2=1`) | `75314D00` | `75314D00` | `75314CCC` |
| `Data.q 30000.3` | `75304D00` | `75304D00` | `75304CCC` |
| `Data.q 16383.9` | `3FFFE680` | `3FFFE680` | `3FFFE666` |
| `Data.q -16384.1` | `BFFFE680` | `BFFFE680` | `BFFFE667` |
| `f.f=30000.3 : x.q=f` | `75304D00` | `75304D00` | `75304D00` (Float reading) |
| `q.q=0.99999999` | "Numeric Over Flow" | `00010000` | `0000FFFF` |
| `Data.q -32768.00001` | "Bad Data" | `80000000` | "Bad Data" (the review of 2026-12-03: `Data.q` valid from -32768 up to below 32768) |
| `Data.q 40000.5`, `Data.q 32768.0` | "Bad Data" (measured) | "Bad Data", `7FFFFFFF` | "Bad Data" |
| `Data.q -32768.0` | "Bad Data" (measured) | `80000000` | `80000000` |
| `q.q=1.5 : r.l=q AND 40000.5` | "Illegal Operator for Type" (measured) | the same | the same (a Float under a bit operator) |
| `w AND 0.0000152587890625` | "Numeric Over Flow" (#1239) | "Illegal Operator for Type" (by the code, not measured: more than 12 fraction digits judged not exact, a Float) | 0 (exact by its digits: a Quick) |
| `q=32768.0`, `q=40000.5`, `q=-40000.5` | | `7FFFFFFF`, `7FFFFFFF`, `80000000` | the same |
| `q=-32767.9999`, `-(32767.9999)`, `1-32767.9999` | | `80000000`, `80000001`, `80010001` | `80000007`, `80000007`, `80010007` |
| `q=32767.99998`, `q=32767.998` | | `7FFFFFFF`, `7FFFFF80` | `7FFFFFFE`, `7FFFFF7C` |

## The literals of the scan (decisions repository, rounds/literals/1250-facts.md §4)

| Literal | Reading | Old | New |
|---|---|---|---|
| `tests/corpus/tests/t21_val.bas:39` `pf{-12345.678}` | Float (parameter `x.f`) | FFP | unchanged (corpus prev: same) |
| `tests/corpus/tests/t40_print.bas:107` `f=999.96` | Float (`f.f`) | FFP | unchanged |
| `tests/blitz2/expr-modpow2.test.bas:113` `Data.q ... 16383.9,-16384.1` | `Data.q` (Quick) | `3FFFE680`, `BFFFE680` | `3FFFE666`, `BFFFE667`; the test compares the constant and the variable form of each value, its checks pass; the executables (`expr-modpow2`, `-runerrs`) change |
| `tests/blitz2/expr-tsr-const-point.test.bas:30` `yq.q=q2+30000.3` | Quick beside a Quick | `75314D00` (pinned) | `75314CCC` (pin changed, the original's value a deviation) |
| `tests/blitz2/expr-tsr-const-bitshift.test/and_point.bas:4` `w AND 30000.3` | Float beside a Word: refused | refused | refused (unchanged) |
| `tests/bug-orig/compiler/compiler-quick-literal-wrap.test.bas:12,17,25,37,43,46,49` (#1070) | Quick (assignment) | `7FFFFFFF`, `7FFFFFFF`, `7FFFFF80`, `80000000`, `7FFFFFFF`, `80000001`, `80010001` | `7FFFFFF9`, `7FFFFFFE`, `7FFFFF7C`, `80000007`, `7FFFFFF9`, `80000007`, `80010007` (pins changed) |
| `tests/bug-orig/compiler/compiler-quick-literal-data.test.bas:10` (#1070) | `Data.q` | `7FFFFFFF`, `80000000`, `80000000` | `7FFFFFF9`, `80000007`; `-32768.00001` moved to its own error test (`literal-data-quick-below`: "Bad Data"), `-32768.0` added (`80000000`) |
| `tests/bug-orig/compiler/compiler-point-literal-overflow.test.bas:24` `rf=32767.9999` | Float | `80000050` | unchanged |
| `tests/bug-orig/libs/printlib-format-carry-lost.test.bas:12,14` `f.f=999.96` | Float | FFP | unchanged |

## Literals whose class changes (the 48.16 constants)

Not in the scan's list (their value is exact; the class changes from a
Float operand to a 48.16 constant), found by the prev comparison:

| Literal | Reading | Old | New |
|---|---|---|---|
| `tests/blitz2/expr-q48-bigconst.test.bas` `-99898.5`, `100103.5`, `99898.5` beside the Quick-class `l+q-lx` | 48.16 constant | the comparisons and sums: 48.16 pairs already (#1220, folded); `(l+q-lx)/99898.5` a Float division | the division is a 48.16 one, rounded down: `(l+q-lx)/99898.5>-1` is false (check `div_gt` changed to 0; the variable form `(l+q-lx)/(lx2+0.5)` with `lx2=99898` gives 0 as well, measured) |
| `tests/blitz2/expr-q48-paths.test.bas` `Case 5368709117`, `Case 5368709118` (`sel_big`) | Case of a 48.16 Select | wrapped to 1073741821, 1073741822 | 48.16 constants of their written value (no match: 44 stays); the new check `sel_big_hit` |
| `tests/blitz2/select-fraction.test.bas:27` `Case 150000.5` (and `select-fraction-runerr`) | Case of a 48.16 Select | a Float Case, compared in Float | a 48.16 pair, compared exactly; the same match (the tests pass), the executables change |

## The changed results (PREV_INTENDED of the #1250 fix)

`bug_orig_compiler_quick_literal_wrap_prev:compiler-quick-literal-wrap`,
`bug_orig_compiler_quick_literal_data_prev:compiler-quick-literal-data`,
`bug_orig_compiler_quick_literal_exact_prev:compiler-quick-literal-exact` (new test),
`blitz2_expr_q48_bigconst_prev:expr-q48-bigconst`,
`blitz2_expr_q48_paths_prev:expr-q48-paths`,
`blitz2_expr_tsr_const_point_prev:expr-tsr-const-point`,
`blitz2_expr_modpow2_prev:expr-modpow2`,
`blitz2_expr_modpow2_prev:expr-modpow2-runerrs`,
`blitz2_literal_q48_const_whole_prev:literal-q48-const-whole` (new test),
`blitz2_literal_q48_const_prev:literal-q48-const` (new test),
`blitz2_select_fraction_prev:select-fraction`,
`blitz2_select_fraction_runerr_prev:select-fraction-runerr-runerrs`,
`blitz2_literal_data_quick_below_prev:literal-data-quick-below`,
`blitz2_literal_data_quick_beyond_prev:literal-data-quick-beyond`,
`blitz2_literal_exact_digits_prev:literal-exact-digits` (new tests of the review);
blitz2 and blitz2-ab3 as programs.
