# Task 4.8: AB3 mode under the rework's rules

Measured 2026-11-28 on main 3798a6a4e (the worktree of task 4.8).

## Method

Throw-away copies (not committed) of all 33 `tests/blitz2/expr-tsr-*`
tests and of `select-case-exact` were placed in `tests/ab3/model/` with
the matrix `compiler = ["ab3", "amiblitz3"]`: the sources unchanged except
the keywords `Mod` and `Not` written `MOD` and `NOT` (AB3 mode refuses
mixed case: "Garbage at End of Line"), the tomls without the cells of
blitz2 and their deviations, runtime error checking off as in the
originals (on where the original sets it), the compile-error data sources
(`[data]`, `basic-compile`) left out, and the `amiblitz3` cells of the
two tests with `!ExpectError` (div0-checked, intrinsic-checked) excluded.
Run: `ctest --preset all -R '^ab3_zz' -E '_prev$'` (side port) and
`ctest --preset oracle -R '^ab3_zz'` (AmiBlitz3 v3.14.0).

## blitz2-ab3 (AB3 mode)

150 cases of the expr-tsr copies, 4 of select-case-exact (both runtime
error settings): 16 fail, select-case-exact passes.

* 13 fail as in blitz2 (`ctest --preset all -R expr_tsr -E 'ab3|prev'`:
  the same 13 cases, the same values): const-point
  `print_point_and_no_fraction`, `beside_a_quick`, `beside_whole_numbers`;
  const-whole `print_constants_in_a_sum`, `print_negated_constant`,
  `sums_under_destinations`; conv-whole `negative_fractions` (its
  `r_exact_constant`), `beyond_the_range`; div-exception
  `below_other_operators`; div-whole `negative_and_positive`; fold
  `mod_over_a_division_1229`; quick48 `cut_under_long`; shift-top
  `below_another_operator`. They wait for tasks 3.2-3.4 (constants,
  folding), not for 4.8.
* 3 fail by a library AB3 mode links from AmiBlitz3:
  * mod `signs`: `7 MOD -3` 1 (rule -2), `-7 MOD -3` -4 (rule -1); also
    with variables (`a MOD b`, `a.l=7`, `b.l=-3`; a Word `c.w=-3`): the
    whole `Mod` calls modlib's `domodlong`/`domodword`, AmiBlitz3's
    modlib has the original's sign rule (#1197). The Quick `Mod`
    (`fractions`, `two_constants`) is the port's code: as blitz2.
  * conv-whole `negative_fractions` `r3_power`: `v^n` 15 (rule -15),
    AmiBlitz3's library 44 (#1189; the user's decision "P1 Library 192").
  * intrinsic `frac_beyond_quick` `positive_extra_calls` 3 (rule 0):
    AmiBlitz3's `Frac` takes a Float, so the intrinsic's inline form is
    not used; the values are right.

## AmiBlitz3 v3.14.0

83 of the 133 expr-tsr cases and 3 of the 4 Select cases differ. Some
rows below are also failures of blitz2-ab3 today (the 13 cases of tasks
3.2-3.4 above): there AmiBlitz3's value is listed against the rule's.

Refused at compile time: bitop-float (`rf.f=b AND 1`, three cases) and
shift-float (`rf.f=b LSR 1`, three cases) and shift-point (`rb.b=1.5 LSL
2`, two cases) "Illegal operator for this type"; data (`Data.b -1.5,1.0`)
"Bad data". div0-trap: 10 of its 14 cases go on with a value (byte,
word, long, quick, wide, whole_quotient_quick, nested_left, nested_right,
mod_byte, mod_long), the Float divisor, the whole quotient under a
Float, the Word and Quick `Mod` trap, as blitz2 1.95.

### Checks (test, case, check, the rule's value, AmiBlitz3's)

| Test | Case | Check | Rule | AmiBlitz3 |
|---|---|---|---|---|
| expr-tsr-array-index | a_quick_calculation_beyond_the_range | g_later_index | 7 | 0 |
| expr-tsr-bitop | not_of_a_quick | h_not | 0 | 0.9999847412109375 |
| expr-tsr-compare | a_condition_with_a_wide_value | if_true | 1 | 0 |
| expr-tsr-compare | a_condition_with_a_wide_value | until_once | 1 | 2 |
| expr-tsr-compare | a_condition_with_a_wide_value | while_once | 1 | 0 |
| expr-tsr-compare | a_quick_sum_beyond_the_range | if_true | 1 | 0 |
| expr-tsr-compare | a_quick_sum_beyond_the_range | value_true | -1 | 0 |
| expr-tsr-compare | while_until_select | until_true | 1 | 2 |
| expr-tsr-compare | while_until_select | while_true | 1 | 0 |
| expr-tsr-const-point | beside_whole_numbers | r_exact_half | -2 | -1 |
| expr-tsr-const-whole | sums_under_destinations | r_negated_word | 32764 | -4 |
| expr-tsr-conv-quick | a_float_rounded_down | x_float_quotient | -943719 | -943718 |
| expr-tsr-conv-quick | saturation | x_whole_sum | 2147483647 | -2036137984 |
| expr-tsr-conv-quick | saturation | y_product | 2147483647 | -1673527296 |
| expr-tsr-conv-quick | saturation | z_long | 2147483647 | -2036334592 |
| expr-tsr-conv-whole | a_quotient_at_the_top | r2_long_by_quick | -7 | -10 |
| expr-tsr-conv-whole | a_quotient_at_the_top | r_long | -2 | -1 |
| expr-tsr-conv-whole | beyond_the_range | r_float_wrap | 1410065408 | 2147483647 |
| expr-tsr-conv-whole | negative_fractions | r3_power | -15 | 15 |
| expr-tsr-conv-whole | negative_fractions | r_exact_constant | -2 | -1 |
| expr-tsr-div-exception | below_other_operators | x_compare | -1 | 0 |
| expr-tsr-div-whole | negative_and_positive | x_compare | -1 | 0 |
| expr-tsr-div-whole | quick_operand | r_quick_quotient | 7 | 6 |
| expr-tsr-float | quick_and_float | r_long | 2 | 1 |
| expr-tsr-float | quotient_before_float | x_float | 0.2087402 | 0.20875|
| expr-tsr-float-top | comparison_and_unary_minus | x_comparison | -1 | 0|
| expr-tsr-float-top | comparison_and_unary_minus | y_unary_minus | -0.2087402 | -0.20875|
| expr-tsr-fold | division_1225 | y_variable | 0 | 1 |
| expr-tsr-intrinsic | frac_beyond_quick | positive_extra_calls | 0 | 3 |
| expr-tsr-intrinsic | int_beyond_quick | negative | -100001 | 31070 |
| expr-tsr-intrinsic | int_beyond_quick | negative_sum | -99998 | 31073 |
| expr-tsr-intrinsic | int_beyond_quick | positive | 100001 | -31070 |
| expr-tsr-intrinsic | int_beyond_quick | positive_extra_calls | 0 | 1 |
| expr-tsr-intrinsic | int_wraps | below_long | -2147483648 | 0 |
| expr-tsr-intrinsic | int_wraps | beyond_long | -2147483648 | 0 |
| expr-tsr-mod | fractions | x_quick_whole | 1.5 | 1 |
| expr-tsr-mod | signs | r2_negative_divisor | -2 | 1 |
| expr-tsr-mod | signs | r3_both_negative | -1 | -4 |
| expr-tsr-mod | two_constants | r_negative_both | -2 | -3 |
| expr-tsr-mod | two_constants | x_quick | 1.25 | 1 |
| expr-tsr-mod | two_constants | z_negative_dividend | 0.75 | 0 |
| expr-tsr-order | a_float_in_the_chain | r_long_first | 12 | 11 |
| expr-tsr-order | an_intermediate_leaves_its_format | x_product_first | 22500 | 6116 |
| expr-tsr-order | base_plus_scaled_quick | adr2_quick_first | 2097158 | 2097156 |
| expr-tsr-order | base_plus_scaled_quick | adr_base_first | 2097158 | 2097156 |
| expr-tsr-order | bit_operator_shift_and_not | and_long_first | 13 | 12 |
| expr-tsr-order | bit_operator_shift_and_not | and_long_last | 13 | 12 |
| expr-tsr-order | bit_operator_shift_and_not | lsl_long_first | 26 | 24 |
| expr-tsr-order | bit_operator_shift_and_not | lsl_long_last | 26 | 24 |
| expr-tsr-order | bit_operator_shift_and_not | not_long_first | -14 | -13 |
| expr-tsr-order | bit_operator_shift_and_not | not_long_last | -14 | -13 |
| expr-tsr-order | comparison_of_a_chain | if_long_first | 1 | 0 |
| expr-tsr-order | long_and_quicks | r2_long_last | 14 | 13 |
| expr-tsr-order | long_and_quicks | r_long_first | 14 | 13 |
| expr-tsr-order | words_and_a_quick_under_a_word | x_words_first | 10 | 9 |
| expr-tsr-print | str_of_a_float_form | str_float | "100001.5" | "-31070.5" |
| expr-tsr-quick48 | cut_under_long | r_long | -1 | 0 |
| expr-tsr-quick48 | products_beyond_the_range | x_product | 22500 | 6116 |
| expr-tsr-quick-whole | a_48_16_operand_of_a_bit_operator_or_shift | r2_lsl | 200003 | 200002 |
| expr-tsr-quick-whole | a_long_and_a_quick_under_and | quick_first | 1 | 0 |
| expr-tsr-quick-whole | flags_and_masks | h_not | 0 | 0.9999847412109375 |
| expr-tsr-quick-whole | shifts_of_a_quick_under_a_long | r2_asl | 24 | 16 |
| expr-tsr-quick-whole | shifts_of_a_quick_under_a_long | r_lsl | 6 | 4 |
| expr-tsr-shift | a_quick_under_a_long | r_long | 6 | 4 |
| expr-tsr-shift-count | a_quick_count_beside_a_quick_operand | rl_long | 6 | 4 |
| expr-tsr-shift-top | a_quick_left_operand_and_a_sum | u_saturated | 2147483647 | 32768 |
| expr-tsr-shift-top | below_another_operator | x_product | 0 | 0.46875 |
| expr-tsr-shift-top | below_another_operator | y_unary_minus | 0 | -0.0078125 |
| expr-tsr-shift | whole_widths | x_word_lsr | 8191 | -1 |
| expr-tsr-whole-width | unary_minus | x_quick | 2147483647 | -2147483648 |

### Output (case, the rule's lines, AmiBlitz3's)

| Case | Rule | AmiBlitz3 |
|---|---|---|
| print_constants_in_a_sum | `200 40000` | `200 -25536` |
| print_negated_constant | `32764` | `2147483644` |
| print_whole_quick | `90000` | `24464.` |
| print_beside_a_quick | `2 2` | `2 1.5` |
| print_other_neighbours | `1.75 2 2 1.5` | `1.75 2 2 2` |
| print_shifts_1233 | `-.5 -.5` | `-1 -1` |
| print_word_sums_in_both_orders | `40000.5 40000.5` | `-25536 -25535.5` |
| print_the_three_forms | `4.5 150000 100001.5` | `4.5 18928 -31070.5` |
| print_the_other_forms | `-100001.5 6.44245E+9 6` | `31070.5 0 6` |
| print_a_boolean_times_a_long | `-100000 -100000` | `31072 -100000` |
| print_sum_beyond_the_range | `40000` | `-25536` |
| print_a_quick_count_beside_a_whole_operand | `0` | `.75` |
| print_a_constant_with_a_point_shifted | `.75 4 6` | refused: "Illegal operator for this type" (line 11, `rb.b=1.5 LSL 2`) |
| print_whole_beside_a_quick | `1.25 1.25` | `1.625 1.625` |
| print_a_quick_count | `0` | `.75` |
| print_whole_widths | `124 65536` | `2147483644 65536` |
| print_quick_in_48_16 | `40000` | `-25536` |
| print_sums | `200 40000` | `200 -25536` |
| print_unary_minus | `32768` | `-32768` |
| print_not | `32767 2147483647` | `2147483647 2147483647` |

### Select/Case (select-case-exact)

Every Case of the cases `fraction`, `wider` and `quotient` matches (r=1),
as blitz2 1.95: AmiBlitz3 converts each Case to the Select's type. The
case `equal` agrees.

## Decided: the whole `Mod` in AB3 mode

Decided 2026-11-28 (user, "Ok, wie empfohlen"): option A, AB3 mode keeps
AmiBlitz3's modlib, as for #1189.


The spec ("Both compiler modes follow the rework's rules") and the #1197
row of `docs/blitz2/deviations.md` ("both modes") say AB3 mode computes
the floor Mod; it does for a Quick and a Float, not for a Byte, Word or
Long `Mod`, which call AmiBlitz3's modlib. Options:

* A: keep AmiBlitz3's modlib in AB3 mode, as for `^` (#1189, "P1 Library
  192"): a row (`tsr_mod_sign`, written so), the #1197 row of
  deviations.md and the spec's AB3 requirement name the exception.
* B: AB3 mode computes the whole `Mod` without AmiBlitz3's modlib: a
  routine of the port's own compilerlib (which AB3 mode already brings)
  or inline code. As a change of the shared code (D-029) BB2 mode takes
  it too, with prev differences in every executable with a whole `Mod`
  in both modes; code that only AB3 mode compiles would need the user's
  word on where it goes (D-029 names AB3 extensions only). Correcting
  the result after AmiBlitz3's call would rely on that routine's
  internals (it adds the divisor to every negative remainder).
* Recommendation: A (the precedent of #1189; AB3 mode's libraries are
  AmiBlitz3's), with the spec's exception named; B if both modes must
  give one value.
