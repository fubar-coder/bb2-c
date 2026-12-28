# The results that change (task 5.2, design D8)

The sections up to "The list" are of 2026-12-13, against main 4e16e9e6c.
The branch was merged with main b8bf5001f on 2026-12-28; the list at the
end is of that state ("The state of the merge").

Branch `compilerlib-routine-linking` rebased onto main 4e16e9e6c; the prev
build is 4e16e9e6c (`-DBLITZ2_PREV=4e16e9e6c`, the state before group 1:
main between 76d70cc25 and 4e16e9e6c has only OpenSpec commits),
`PREV_NOTLARGER=ON`, `PREV_GROW` empty.

## How the list was made

1. A clean rebuild with `-DPREV_INTENDED=ON` and `ctest --preset all`
   (3338 tests, all passed): every `prev differs in:` line of the run
   (`Testing/Temporary/LastTest.log`; for `corpus_cd_prev` its report
   `tests/corpus/corpus_cd_prev.txt`, see below), the lines of the tests
   with broken input left out (`compiler_selftest_*`,
   `blitz2_selftest_*`, `corpus_cd_prev_check_prev`), and the library
   file `prev_results` names (`DIFFERS libs/compilerlib/compilerlib.obj`;
   `prevcmp: 794 library files, 1 differ, 0 not intended, 2 new`: the new
   ones are the test library's `unitlib.obj` and `unitlib.lunits`).
2. A clean rebuild with the explicit list below and `ctest --preset all`,
   `bug-orig`, `originals` (task 5.1): no unlisted difference, no STALE
   entry, no executable larger (`PREV_NOTLARGER=ON`, no `GROWN` and no
   `larger than prev` line outside the tests with broken input).

`corpus_cd_prev`'s line `prev differs in:` was cut after about 4 KB (73
of its 129 sources, no closing quote): `cdcmp.c`'s `text_add` formatted
into a buffer of 4096 bytes. Fixed in its own commit ("tests: write the
whole list of the differences of a CD prev comparison", with a check in
`cdrun_compare`); the 129 entries here are the report's `DIFFERS` rows.

## Count

485 entries:

| Where | Entries |
|---|---:|
| `libs/compilerlib/compilerlib.obj` | 1 |
| `corpus`, `corpus_runerr` | 17 + 17 |
| `corpus_serial`, `corpus_serial_runerr` (`t64_serialrx`) | 1 + 1 |
| `corpus_cd_prev` (the CD, 724 sources) | 129 |
| `site_examples_run` | 22 |
| `ted_ab` (`06-compile`, `29-cmp-t06_flow`, `29-cmp-t11_math`: pair `Cc-Pc`) | 3 |
| `blitz2_*_prev`, `regression_*_prev` (models, compiler tests; 18 of them `blitz2_units_*_prev`) | 142 |
| `bug_orig_*_prev` | 94 |
| `corpus_exprmatrix_*_prev` | 58 |

Every executable among them is smaller than prev's (481 with a size in
the run's output; the three `ted_ab` entries are TED compiles of programs
that call compilerlib, `t06_flow` and `t11_math` are among the corpus's 17):
together 1,045,272 bytes, 388 to 2,704 bytes each (by group:
`measurements.md`).

## The analysis of D8 (scratch, not in the repository)

The executables were compiled again outside the tests and compared byte
by byte with a throw-away script:

* **corpus**: the 74 sources of `corpus` (`build/amiga/tests/corpus/src/tests`)
  with `blitz2-compiler` under volamos, by this build and by prev, with
  and without runtime error checking (148 pairs).
* **CD**: `corpusrun cd` with `source=REL|OUT` (keeps the executables),
  this build and prev with the CD's libraries: the 129 differing sources
  and every 25th of the others (23 sources, 13 of which compile to an
  executable).

The method: prev's compilerlib code (the bytes of prev's library from the
end of its token table, $266, to its end, with or without the error check
area) is searched in prev's code hunk; in the new executable the units of
`compilerlib.lunits` are searched (a unit of 12 bytes or less only where
the comparison below confirms it). With the block and the units cut out,
the rest of the two code hunks is compared; a byte that differs must lie
in a long that the new executable relocates (its `HUNK_RELOC32`); with
runtime error checking the 8 bytes behind each `trap #1`/`trap #4` are
masked on both sides, as `prevcmp_mask_traps` does for the tests. Each
placed unit must be referenced by a relocated long (a call site), and the
other hunks must be the same.

| Set | differ | all explained | the same | prev held compilerlib |
|---|---:|---:|---:|---:|
| corpus, runtime error checking | 17 | 17 | 57 | 0 of 57 |
| corpus, without | 17 | 17 | 57 | 0 of 57 |
| CD, CD libraries | 129 | 129 | 13 | 0 of 13 |

* Every listed executable held compilerlib's whole code in prev (one
  block, found once); none of the unchanged ones did.
* The program part of every listed executable equals prev's apart from
  relocated longs (the addresses behind the moved code) and up to 2 zero
  bytes of padding at the end of the hunk; no other hunk changed.
* No unit is placed without a call site. One corpus program
  (`t60_crunch`) held compilerlib in prev and now holds no unit at all: it
  uses only entries that the compiler writes inline (the library was
  marked used without a call). A unit of the entries that compiled code
  does not call (q48add, the casts, q48sat; lqdiv) is in none of the new
  executables.
* That an unchanged executable cannot have held compilerlib follows also
  from the units: prev copied the whole library, which includes the units
  that only a `SysJsr` in inline assembler places (q48add 12, the casts
  44, q48sat 44 bytes), so such an executable (without such a `SysJsr`)
  now is at least 100 bytes smaller.

The functional check is the runs of task 5.1 (`measurements.md`): every
result as before.

## The state of the merge (2026-12-28)

The prev build is main b8bf5001f, `PREV_NOTLARGER=ON`, `PREV_GROW` empty.
The list was made as above (step 1 and 2). It has 531 entries: all 485
from before and 46 of tests, examples and TED scripts that are new in main
or compile compilerlib code since. The 525 executables with a size in the
run's output are 1,143,684 bytes smaller together, 388 to 2,704 bytes
each; none is larger. The byte analysis of D8 was not repeated for the
added entries; their runs give the results as before.

Added entries:

```
blitz2_for_leave_prev:for-leave
blitz2_for_leave_prev:for-leave-runerrs
blitz2_for_values_prev:for-values
blitz2_for_values_prev:for-values-runerrs
blitz2_runerrs_layout_prev:runerrs-layout-runerrs
blitz2_select_calls_prev:select-calls
blitz2_select_calls_prev:select-calls-runerrs
blitz2_select_include_prev:select-include
blitz2_select_include_prev:select-include-runerrs
blitz2_select_leave_prev:select-leave
blitz2_select_leave_prev:select-leave-runerrs
blitz2_select_operand_prev:select-operand
blitz2_select_operand_prev:select-operand-runerrs
blitz2_select_operand_prev:select-operand-runerrs-overflow
blitz2_select_order_prev:select-order
blitz2_select_order_prev:select-order-runerrs
blitz2_select_pop_prev:select-pop
blitz2_select_pop_prev:select-pop-runerrs
blitz2_select_stack_prev:select-stack
blitz2_select_stack_prev:select-stack-runerrs
bug_orig_compiler_run_after_loaddmod_prev:compiler-run-after-loaddmod-runerrs
examples_a1200:blits
examples_a1200:colorcycle
examples_a1200:display
examples_a1200:doublebuffer
examples_a1200:gadgets
examples_a1200:hello
examples_a1200:menus
examples_a1200:scrolling
examples_a1200:sprites
examples_a1200:textview
examples_a1200:wavegen
examples_a1200:windows
examples_a500:blits
examples_a500:colorcycle
examples_a500:display
examples_a500:doublebuffer
examples_a500:gadgets
examples_a500:menus
examples_a500:scrolling
examples_a500:sprites
examples_a500:textview
examples_a500:wavegen
examples_a500:windows
ted_ab:43-opts-switches:Cc-Pc
ted_ab:60-xtra-bits-runtime:Cc-Pc
```

## The list

The value of `PREV_INTENDED` at the merge (one entry per line here; joined
with `;`):

```
libs/compilerlib/compilerlib.obj
blitz2_compile_errors_libs_prev:compile-errors-libs
blitz2_cond_branch_prev:cond-branch
blitz2_cond_branch_prev:cond-branch-runerrs
blitz2_const_fold_fallback_quick_prev:const-fold-fallback-quick
blitz2_const_fold_values_fallback_prev:const-fold-values-fallback
blitz2_const_fold_values_no_value_prev:const-fold-values-no-value
blitz2_const_fold_values_operand_types_prev:const-fold-values-operand-types
blitz2_const_fold_values_prev:const-fold-values
blitz2_const_fold_values_quick_class_prev:const-fold-values-quick-class
blitz2_const_fold_values_quick_decimal_prev:const-fold-values-quick-decimal
blitz2_const_pi_prev:const-pi
blitz2_const_point_whole_value_prev:const-point-whole-value
blitz2_const_point_whole_value_prev:const-point-whole-value-runerrs
blitz2_const_point_whole_value_prev:const-point-whole-value-runerrs-overflow
blitz2_const_shift_q48_value_prev:const-shift-q48-value
blitz2_const_shift_q48_value_prev:const-shift-q48-value-overflow
blitz2_const_shift_q48_value_prev:const-shift-q48-value-runerrs
blitz2_const_shift_q48_value_prev:const-shift-q48-value-runerrs-overflow
blitz2_directmode_lines_prev:directmode-lines-runerrs
blitz2_directmode_stack_prev:directmode-stack-runerrs
blitz2_expr_bit_byte_stale_prev:expr-bit-byte-stale
blitz2_expr_bitops_const_wide_prev:expr-bitops-const-wide
blitz2_expr_bitops_prev:expr-bitops
blitz2_expr_build_prev:expr-build
blitz2_expr_build_prev:expr-build-runerrs
blitz2_expr_calls_prev:expr-calls
blitz2_expr_calls_prev:expr-calls-runerrs
blitz2_expr_constmod_exact_prev:expr-constmod-exact
blitz2_expr_constmod_larger_prev:expr-constmod-larger
blitz2_expr_constmod_right_prev:expr-constmod-right
blitz2_expr_divpow2_prev:expr-divpow2
blitz2_expr_divpow2_prev:expr-divpow2-runerrs
blitz2_expr_float_point_compare_prev:expr-float-point-compare
blitz2_expr_fold_division_prev:expr-fold-division
blitz2_expr_fold_shift_prev:expr-fold-shift
blitz2_expr_fold_shift_quick_prev:expr-fold-shift-quick
blitz2_expr_leaves_prev:expr-leaves
blitz2_expr_leaves_prev:expr-leaves-runerrs
blitz2_expr_libcalls_prev:expr-libcalls
blitz2_expr_libcalls_prev:expr-libcalls-runerrs
blitz2_expr_libs_many_prev:expr-libs-many
blitz2_expr_libs_many_prev:expr-libs-many-runerrs
blitz2_expr_libs_many_prev:expr-libs-many/issue.bas
blitz2_expr_libs_many_prev:expr-libs-many/issue.bas-runerrs
blitz2_expr_limits_prev:expr-limits
blitz2_expr_lookahead_prev:expr-lookahead
blitz2_expr_lookahead_prev:expr-lookahead-runerrs
blitz2_expr_modpow2_prev:expr-modpow2
blitz2_expr_modpow2_prev:expr-modpow2-runerrs
blitz2_expr_nosave_prev:expr-nosave
blitz2_expr_nosave_prev:expr-nosave-runerrs
blitz2_expr_pair_call_prev:expr-pair-call
blitz2_expr_pairs_prev:expr-pairs
blitz2_expr_q16_narrow_prev:expr-q16-narrow
blitz2_expr_q48_bigconst_prev:expr-q48-bigconst
blitz2_expr_q48_cut_down_prev:expr-q48-cut-down
blitz2_expr_q48_literal_fine_fraction_prev:expr-q48-literal-fine-fraction
blitz2_expr_q48_paths_prev:expr-q48-paths
blitz2_expr_q48_to_float_prev:expr-q48-to-float
blitz2_expr_q48_to_float_prev:expr-q48-to-float-runerrs
blitz2_expr_quick_cmp_fraction_const_big_prev:expr-quick-cmp-fraction-const-big
blitz2_expr_quick_cmp_fraction_const_prev:expr-quick-cmp-fraction-const
blitz2_expr_quick_cmp_whole_point_const_prev:expr-quick-cmp-whole-point-const
blitz2_expr_quick_fold_q48_wrap_prev:expr-quick-fold-q48-wrap
blitz2_expr_stack_prev:expr-stack/after.bas
blitz2_expr_stack_prev:expr-stack/brackets32-calls30-sum64.bas
blitz2_expr_stack_prev:expr-stack/calls31-brackets32.bas
blitz2_expr_top_div_trunc_prev:expr-top-div-trunc
blitz2_expr_tsr_array_index_prev:expr-tsr-array-index
blitz2_expr_tsr_array_index_prev:expr-tsr-array-index-runerrs
blitz2_expr_tsr_bitop_float_prev:expr-tsr-bitop-float
blitz2_expr_tsr_chain_wrap_prev:expr-tsr-chain-wrap
blitz2_expr_tsr_compare_prev:expr-tsr-compare
blitz2_expr_tsr_const_bitshift_prev:expr-tsr-const-bitshift
blitz2_expr_tsr_const_point_prev:expr-tsr-const-point
blitz2_expr_tsr_conv_quick_prev:expr-tsr-conv-quick
blitz2_expr_tsr_conv_whole_prev:expr-tsr-conv-whole
blitz2_expr_tsr_destination_prev:expr-tsr-destination
blitz2_expr_tsr_div0_checked_prev:expr-tsr-div0-checked-runerrs
blitz2_expr_tsr_div0_trap_prev:expr-tsr-div0-trap
blitz2_expr_tsr_div0_value_prev:expr-tsr-div0-value
blitz2_expr_tsr_div_beside_quick_prev:expr-tsr-div-beside-quick
blitz2_expr_tsr_div_const_notest_prev:expr-tsr-div-const-notest
blitz2_expr_tsr_div_exception_prev:expr-tsr-div-exception
blitz2_expr_tsr_div_whole_prev:expr-tsr-div-whole
blitz2_expr_tsr_float_prev:expr-tsr-float
blitz2_expr_tsr_float_top_prev:expr-tsr-float-top
blitz2_expr_tsr_fold_prev:expr-tsr-fold
blitz2_expr_tsr_intrinsic_checked_prev:expr-tsr-intrinsic-checked-runerrs
blitz2_expr_tsr_intrinsic_checked_prev:expr-tsr-intrinsic-checked-runerrs-overflow
blitz2_expr_tsr_intrinsic_prev:expr-tsr-intrinsic
blitz2_expr_tsr_mod_prev:expr-tsr-mod
blitz2_expr_tsr_order_prev:expr-tsr-order
blitz2_expr_tsr_pow2_prev:expr-tsr-pow2
blitz2_expr_tsr_print_prev:expr-tsr-print
blitz2_expr_tsr_qmul_prev:expr-tsr-qmul
blitz2_expr_tsr_quick48_prev:expr-tsr-quick48
blitz2_expr_tsr_shift_count_prev:expr-tsr-shift-count
blitz2_expr_tsr_shift_float_prev:expr-tsr-shift-float
blitz2_expr_tsr_shift_point_prev:expr-tsr-shift-point
blitz2_expr_tsr_shift_prev:expr-tsr-shift
blitz2_expr_tsr_whole_width_prev:expr-tsr-whole-width
blitz2_for_leave_prev:for-leave
blitz2_for_leave_prev:for-leave-runerrs
blitz2_for_values_prev:for-values
blitz2_for_values_prev:for-values-runerrs
blitz2_intrinsic_frac_lib_prev:intrinsic-frac-lib
blitz2_intrinsic_frac_lib_prev:intrinsic-frac-lib-runerrs
blitz2_intrinsic_frac_prev:intrinsic-frac
blitz2_intrinsic_frac_prev:intrinsic-frac-runerrs
blitz2_intrinsic_int_prev:intrinsic-int
blitz2_intrinsic_int_prev:intrinsic-int-runerrs
blitz2_libbuf_cut_prev:libbuf-cut
blitz2_literal_exact_digits_prev:literal-exact-digits
blitz2_literal_q48_const_prev:literal-q48-const
blitz2_literal_q48_const_whole_prev:literal-q48-const-whole
blitz2_proc_string_endfunction_prev:proc-string-endfunction
blitz2_proc_string_endfunction_prev:proc-string-endfunction-runerrs
blitz2_quick_arith_long_prev:quick-arith-long
blitz2_runerrs_layout_prev:runerrs-layout-runerrs
blitz2_select_calls_prev:select-calls
blitz2_select_calls_prev:select-calls-runerrs
blitz2_select_case_exact_prev:select-case-exact
blitz2_select_case_exact_prev:select-case-exact-runerrs
blitz2_select_case_q48_fine_fraction_prev:select-case-q48-fine-fraction
blitz2_select_fraction_prev:select-fraction
blitz2_select_fraction_runerr_prev:select-fraction-runerr-runerrs
blitz2_select_include_prev:select-include
blitz2_select_include_prev:select-include-runerrs
blitz2_select_leave_prev:select-leave
blitz2_select_leave_prev:select-leave-runerrs
blitz2_select_operand_prev:select-operand
blitz2_select_operand_prev:select-operand-runerrs
blitz2_select_operand_prev:select-operand-runerrs-overflow
blitz2_select_order_prev:select-order
blitz2_select_order_prev:select-order-runerrs
blitz2_select_pop_prev:select-pop
blitz2_select_pop_prev:select-pop-runerrs
blitz2_select_stack_prev:select-stack
blitz2_select_stack_prev:select-stack-runerrs
blitz2_units_directmode_linked_prev:units-directmode-linked-runerrs
blitz2_units_f2l_prev:units-f2l
blitz2_units_f2q_prev:units-f2q
blitz2_units_mixmult_prev:units-mixmult
blitz2_units_q16mod_prev:units-q16mod
blitz2_units_q16modns_prev:units-q16modns
blitz2_units_q48div_check_prev:units-q48div-check-runerrs
blitz2_units_q48div_nocheck_prev:units-q48div-nocheck
blitz2_units_q48div_prev:units-q48div
blitz2_units_q48mul_prev:units-q48mul
blitz2_units_q48mull_prev:units-q48mull
blitz2_units_q48tof_prev:units-q48tof
blitz2_units_qmw_prev:units-qmw
blitz2_units_qmwns_prev:units-qmwns
blitz2_units_qmx_prev:units-qmx
blitz2_units_qmxns_prev:units-qmxns
blitz2_units_qqmultns_prev:units-qqmultns
blitz2_units_smallest_order_prev:units-smallest-order
blitz2_warn_types_none_prev:warn-types-none
blitz2_warn_types_prev:warn-types
bug_orig_compiler_array_later_index_prev:compiler-array-later-index
bug_orig_compiler_byte_const_compare_prev:compiler-byte-const-compare
bug_orig_compiler_byte_fraction_const_prev:compiler-byte-fraction-const
bug_orig_compiler_compare_compound_left_prev:compiler-compare-compound-left
bug_orig_compiler_compare_right_operand_prev:compiler-compare-right-operand
bug_orig_compiler_compare_right_operand_refused_const_shift_prev:compiler-compare-right-operand-refused-const-shift
bug_orig_compiler_decimal_calc_beyond_long_prev:compiler-decimal-calc-beyond-long
bug_orig_compiler_expr_1178_1189_dl_b_01_prev:compiler-expr-1178-1189-dl-b-01
bug_orig_compiler_expr_1178_1189_i1_j_c_01_prev:compiler-expr-1178-1189-i1-j-c-01-runerrs
bug_orig_compiler_expr_1178_1189_i2_j_c_01_prev:compiler-expr-1178-1189-i2-j-c-01-runerrs
bug_orig_compiler_expr_1178_1189_pl_b_01_prev:compiler-expr-1178-1189-pl-b-01
bug_orig_compiler_expr_1178_db_a_01_prev:compiler-expr-1178-db-a-01
bug_orig_compiler_expr_1178_db_b_01_prev:compiler-expr-1178-db-b-01
bug_orig_compiler_expr_1178_dl_a_01_prev:compiler-expr-1178-dl-a-01
bug_orig_compiler_expr_1178_dl_b_01_prev:compiler-expr-1178-dl-b-01
bug_orig_compiler_expr_1178_dw_a_01_prev:compiler-expr-1178-dw-a-01
bug_orig_compiler_expr_1178_dw_b_01_prev:compiler-expr-1178-dw-b-01
bug_orig_compiler_expr_1178_i1_i_c_01_prev:compiler-expr-1178-i1-i-c-01-runerrs
bug_orig_compiler_expr_1178_i1_i_u_01_prev:compiler-expr-1178-i1-i-u-01
bug_orig_compiler_expr_1178_i1_j_c_01_prev:compiler-expr-1178-i1-j-c-01-runerrs
bug_orig_compiler_expr_1178_i1_j_u_01_prev:compiler-expr-1178-i1-j-u-01
bug_orig_compiler_expr_1178_i2_i_c_01_prev:compiler-expr-1178-i2-i-c-01-runerrs
bug_orig_compiler_expr_1178_i2_i_u_01_prev:compiler-expr-1178-i2-i-u-01
bug_orig_compiler_expr_1178_i2_j_c_01_prev:compiler-expr-1178-i2-j-c-01-runerrs
bug_orig_compiler_expr_1178_i2_j_u_01_prev:compiler-expr-1178-i2-j-u-01
bug_orig_compiler_expr_1178_pl_a_01_prev:compiler-expr-1178-pl-a-01
bug_orig_compiler_expr_1178_pl_b_01_prev:compiler-expr-1178-pl-b-01
bug_orig_compiler_expr_1178_print_a_01_prev:compiler-expr-1178-print-a-01
bug_orig_compiler_expr_1178_print_b_01_prev:compiler-expr-1178-print-b-01
bug_orig_compiler_expr_1178_pw_a_01_prev:compiler-expr-1178-pw-a-01
bug_orig_compiler_expr_1178_pw_b_01_prev:compiler-expr-1178-pw-b-01
bug_orig_compiler_expr_1188_1189_db_b_01_prev:compiler-expr-1188-1189-db-b-01
bug_orig_compiler_expr_1188_db_a_01_prev:compiler-expr-1188-db-a-01
bug_orig_compiler_expr_1188_db_b_01_prev:compiler-expr-1188-db-b-01
bug_orig_compiler_expr_1188_print_a_01_prev:compiler-expr-1188-print-a-01
bug_orig_compiler_expr_1188_print_b_01_prev:compiler-expr-1188-print-b-01
bug_orig_compiler_expr_1189_db_b_01_prev:compiler-expr-1189-db-b-01
bug_orig_compiler_expr_1189_dl_b_01_prev:compiler-expr-1189-dl-b-01
bug_orig_compiler_expr_1189_dq_b_01_prev:compiler-expr-1189-dq-b-01
bug_orig_compiler_expr_1189_dw_b_01_prev:compiler-expr-1189-dw-b-01
bug_orig_compiler_expr_1189_i1_j_c_01_prev:compiler-expr-1189-i1-j-c-01-runerrs
bug_orig_compiler_expr_1189_i2_j_c_01_prev:compiler-expr-1189-i2-j-c-01-runerrs
bug_orig_compiler_expr_1189_pl_b_01_prev:compiler-expr-1189-pl-b-01
bug_orig_compiler_expr_1189_pq_b_01_prev:compiler-expr-1189-pq-b-01
bug_orig_compiler_expr_1189_pw_b_01_prev:compiler-expr-1189-pw-b-01
bug_orig_compiler_expr_1235_db_a_01_prev:compiler-expr-1235-db-a-01
bug_orig_compiler_expr_1235_db_b_01_prev:compiler-expr-1235-db-b-01
bug_orig_compiler_expr_1235_df_a_now_01_prev:compiler-expr-1235-df-a-now-01
bug_orig_compiler_expr_1235_df_b_now_01_prev:compiler-expr-1235-df-b-now-01
bug_orig_compiler_expr_1235_dl_a_01_prev:compiler-expr-1235-dl-a-01
bug_orig_compiler_expr_1235_dl_b_01_prev:compiler-expr-1235-dl-b-01
bug_orig_compiler_expr_1235_dq_a_01_prev:compiler-expr-1235-dq-a-01
bug_orig_compiler_expr_1235_dq_b_01_prev:compiler-expr-1235-dq-b-01
bug_orig_compiler_expr_1235_dw_a_01_prev:compiler-expr-1235-dw-a-01
bug_orig_compiler_expr_1235_dw_b_01_prev:compiler-expr-1235-dw-b-01
bug_orig_compiler_expr_1235_i1_i_c_01_prev:compiler-expr-1235-i1-i-c-01-runerrs
bug_orig_compiler_expr_1235_i1_i_u_01_prev:compiler-expr-1235-i1-i-u-01
bug_orig_compiler_expr_1235_i1_j_c_01_prev:compiler-expr-1235-i1-j-c-01-runerrs
bug_orig_compiler_expr_1235_i2_i_c_01_prev:compiler-expr-1235-i2-i-c-01-runerrs
bug_orig_compiler_expr_1235_i2_i_u_01_prev:compiler-expr-1235-i2-i-u-01
bug_orig_compiler_expr_1235_i2_j_c_01_prev:compiler-expr-1235-i2-j-c-01-runerrs
bug_orig_compiler_expr_1235_if_a_01_prev:compiler-expr-1235-if-a-01
bug_orig_compiler_expr_1235_if_b_01_prev:compiler-expr-1235-if-b-01
bug_orig_compiler_expr_1235_pf_a_now_01_prev:compiler-expr-1235-pf-a-now-01
bug_orig_compiler_expr_1235_pf_b_now_01_prev:compiler-expr-1235-pf-b-now-01
bug_orig_compiler_expr_1235_pl_a_01_prev:compiler-expr-1235-pl-a-01
bug_orig_compiler_expr_1235_pl_b_01_prev:compiler-expr-1235-pl-b-01
bug_orig_compiler_expr_1235_pq_a_01_prev:compiler-expr-1235-pq-a-01
bug_orig_compiler_expr_1235_pq_b_01_prev:compiler-expr-1235-pq-b-01
bug_orig_compiler_expr_1235_print_a_01_prev:compiler-expr-1235-print-a-01
bug_orig_compiler_expr_1235_print_a_now_01_prev:compiler-expr-1235-print-a-now-01
bug_orig_compiler_expr_1235_print_b_01_prev:compiler-expr-1235-print-b-01
bug_orig_compiler_expr_1235_print_b_now_01_prev:compiler-expr-1235-print-b-now-01
bug_orig_compiler_expr_1235_pw_a_01_prev:compiler-expr-1235-pw-a-01
bug_orig_compiler_expr_1235_pw_b_01_prev:compiler-expr-1235-pw-b-01
bug_orig_compiler_let_left_a3_prev:compiler-let-left-a3
bug_orig_compiler_let_left_a3_prev:compiler-let-left-a3-runerrs
bug_orig_compiler_let_left_a6_prev:compiler-let-left-a6
bug_orig_compiler_let_left_string_prev:compiler-let-left-string
bug_orig_compiler_let_left_string_prev:compiler-let-left-string-runerrs
bug_orig_compiler_lone_decimal_beyond_long_prev:compiler-lone-decimal-beyond-long
bug_orig_compiler_lone_decimal_beyond_long_prev:compiler-lone-decimal-beyond-long/point-nonwhole.bas
bug_orig_compiler_macro_cmake_rest_prev:compiler-macro-cmake-rest
bug_orig_compiler_mod_quick_below_one_prev:compiler-mod-quick-below-one
bug_orig_compiler_operand_order_prev:compiler-operand-order
bug_orig_compiler_operand_order_print_prev:compiler-operand-order-print
bug_orig_compiler_point_literal_overflow_frac_prev:compiler-point-literal-overflow-frac
bug_orig_compiler_pow_negative_base_prev:compiler-pow-negative-base
bug_orig_compiler_quick_cmp_whole_const_prev:compiler-quick-cmp-whole-const
bug_orig_compiler_quick_literal_exact_prev:compiler-quick-literal-exact
bug_orig_compiler_quick_literal_wrap_prev:compiler-quick-literal-wrap
bug_orig_compiler_quick_long_arith_prev:compiler-quick-long-arith
bug_orig_compiler_run_after_loaddmod_prev:compiler-run-after-loaddmod-runerrs
bug_orig_compiler_word_const_compare_prev:compiler-word-const-compare
bug_orig_const_fold_values_point_literals_prev:const-fold-values-point-literals
corpus:t01_int
corpus:t02_float
corpus:t04_arr
corpus:t05_proc
corpus:t06_flow
corpus:t10_sort
corpus:t11_math
corpus:t152_poly
corpus:t156_bmpoly
corpus:t157_chunky
corpus:t162_anim
corpus:t164_display
corpus:t31_list
corpus:t52_bank
corpus:t53_fileran
corpus:t60_crunch
corpus:t72_wedit
corpus_cd_prev:BLITZ2_PDDISK_1/DEFENDER/DEFENDER.BB2
corpus_cd_prev:BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2
corpus_cd_prev:BLITZ2_PDDISK_3/CAFFEINEFREE/CAFFEINEFREE.BB
corpus_cd_prev:BLITZ2_PDDISK_3/STARTREK/STARTREK.BB2
corpus_cd_prev:BLITZ2_PDDISK_3/TURBOHOCKEY/TURBOHOCKEY.BB2
corpus_cd_prev:BSS3/REDMAPEDITOR/EXAMPLES/EXAMPLE_MAP/EXAMPLE.BB
corpus_cd_prev:BUI4/DAVES_CODE/TEXT_PLOT/PLOT_SOME_TEXT.BB2
corpus_cd_prev:BUI5/FADING/AGA_FADE.BB2
corpus_cd_prev:BUI6/DAVES_CODE/TEXT_PLOT/PLOT_SOME_TEXT.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/ABALL2.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/CATHWHEEL.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/CHECKS.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/CUBERENDER.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/RCANDLE.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/SCROLL.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/TOWERGEN.BB2
corpus_cd_prev:BUI8/PGC/PGC/PGC.BB
corpus_cd_prev:BUI8/PGC/PGC/SIN.BB
corpus_cd_prev:BUI8/SHED/SHAPE-ED/SHAPEFORMAT.BB
corpus_cd_prev:BUI9/SHED/SHAPE-ED/SHAPEFORMAT.BB
corpus_cd_prev:BUM10A/BLITZLIBS/VIEWLIBS.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/TEDSDEMOS/CHECKBOARD.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/TEDSDEMOS/LINE_TORUS6.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/USERCODE2/CHECKERSCAPE.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/USERCODE2/FUN_MATRIX.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/USERCODE2/FUN_VECTORS.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/USERCODE2/T-MAPPING.BB2
corpus_cd_prev:BUM10B/BUM10EXAMPLES1/USERCODE1/ALIENWINDOW.BB2
corpus_cd_prev:BUM10B/BUM10EXAMPLES1/USERCODE1/DYNAMICMEM.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO1.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO2.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO3.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/GORNY3DLIB.BB2
corpus_cd_prev:BUM9B/BLITZLIBS/VIEWLIBS.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE1.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE2.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE3.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE4.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE4AGA.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE5.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE6.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE6AGA.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE7AGA.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE9.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_MATRIX.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_OBJECTS.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_VECTORS.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/AGACHUNKYMESS.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/AGADUAL_PF.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/BENDY.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/DISP_ADJ.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/LAVALAMP.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS1.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS2.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS3.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS4.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS5.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/PSCYHO_C.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/SNAKE_FRAC.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/SQUIRT1_TO.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/SQUIRT2_TO.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/SQUIRT3_TO.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/TRIPLANES.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/BEZIER1.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/DYNALIST.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/SPHERE.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/SQUIRT.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERGAME/WBSNAKE/WBSNAKE.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/AMIGAABALLS.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/BIO.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/CLOCK.BB
corpus_cd_prev:EXAMPLES/AMIGAMODE/CONVERTER.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/GREP.BB
corpus_cd_prev:EXAMPLES/AMIGAMODE/PALETTE.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/TEXTVIEW.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/WRITE3D.BB2
corpus_cd_prev:EXAMPLES/ANDREWSDEMOS/3DLAND.BB2
corpus_cd_prev:EXAMPLES/ANDREWSDEMOS/ART5.BB
corpus_cd_prev:EXAMPLES/ANDREWSDEMOS/BELLCURVE.BB
corpus_cd_prev:EXAMPLES/ANDREWSDEMOS/DUAL.BB
corpus_cd_prev:EXAMPLES/ANDREWSDEMOS/SCRATCH.BB
corpus_cd_prev:EXAMPLES/BLITZMODE/BBLITS.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/BLITS.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/BLITZBALLS.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/DISPLAY_TEST.BB
corpus_cd_prev:EXAMPLES/BLITZMODE/DOUBLEBUFFER.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/DUALPF.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/QBLITS.BB2
corpus_cd_prev:EXAMPLES/MARKSDEMOS/BSPREAD/BSPREAD.BB2
corpus_cd_prev:EXAMPLES/MARKSDEMOS/CCK/CCK.BB2
corpus_cd_prev:EXAMPLES/MARKSDEMOS/QUIKASM/QUIKASM.BB2
corpus_cd_prev:EXAMPLES/SIMONSDEMOS/DUNGEON.BB
corpus_cd_prev:EXAMPLES/SIMONSDEMOS/EDIT.BB
corpus_cd_prev:EXAMPLES/SIMONSDEMOS/ISOBLASTER.BB
corpus_cd_prev:EXAMPLES/SIMONSDEMOS/ISORENDER.BB
corpus_cd_prev:EXAMPLES/TEDSDEMOS/BENDY.BB2
corpus_cd_prev:EXAMPLES/TEDSDEMOS/LAVALAMP.BB2
corpus_cd_prev:EXAMPLES/TEDSDEMOS/PSCYHOC.BB2
corpus_cd_prev:EXAMPLES/TEDSDEMOS/TRIPLANES.BB2
corpus_cd_prev:EXAMPLES/TOOLS/INTUITOOLS.BB
corpus_cd_prev:EXAMPLES/TOOLS/INTUITOOLS2.BB
corpus_cd_prev:EXAMPLES/TOOLS/SHAPEGRABBER.BB
corpus_cd_prev:EXAMPLES/TOOLS/SHAPESMAKER.BB
corpus_cd_prev:EXTRAS/LIBSDEV/TOOLSSRC/FDCONVERT.BB2
corpus_cd_prev:EXTRAS/LIBSDEV/TOOLSSRC/VIEWLIBS.BB2
corpus_cd_prev:INTERNET/DUNGEN/DUNGEONEX.SRC/EXPL.EDITOR1.1.BB
corpus_cd_prev:INTERNET/DUNGEN/DUNGEONEX.SRC/EXPLORER1.4.BB
corpus_cd_prev:INTERNET/GORNY/3DLIB.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/ENDSETINT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/IFELSEENDIF.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/POP.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/REPEATUNTIL.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/SELECTCASE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/03.PROCEDURES/SHARED.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/04.INPUT_OUTPUT/EDIT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/COS.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/SIN.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/SQR.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/TAN.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/06.STRING_FUNCTIONS/BIN$.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/06.STRING_FUNCTIONS/CHR$.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/06.STRING_FUNCTIONS/HEX$.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/07.FILE_ACCESS/FIELDPUTGET.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/18.SOUND/INITSOUND.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/COLSPLIT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/CUSTOMCOP.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/SBLIT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/STENCIL.BB2
corpus_cd_prev:INTERNET/MUSIC.PREF.SRC/MUSIC.PREFS.BB
corpus_exprmatrix_db_a_agree_01_prev:db-a-agree-01
corpus_exprmatrix_db_a_base_01_prev:db-a-base-01
corpus_exprmatrix_db_b_agree_01_prev:db-b-agree-01
corpus_exprmatrix_db_b_base_01_prev:db-b-base-01
corpus_exprmatrix_df_a_agree_01_prev:df-a-agree-01
corpus_exprmatrix_df_b_agree_01_prev:df-b-agree-01
corpus_exprmatrix_dl_a_agree_01_prev:dl-a-agree-01
corpus_exprmatrix_dl_a_base_01_prev:dl-a-base-01
corpus_exprmatrix_dl_b_agree_01_prev:dl-b-agree-01
corpus_exprmatrix_dl_b_base_01_prev:dl-b-base-01
corpus_exprmatrix_dq_a_agree_01_prev:dq-a-agree-01
corpus_exprmatrix_dq_a_base_01_prev:dq-a-base-01
corpus_exprmatrix_dq_b_agree_01_prev:dq-b-agree-01
corpus_exprmatrix_dq_b_base_01_prev:dq-b-base-01
corpus_exprmatrix_dw_a_agree_01_prev:dw-a-agree-01
corpus_exprmatrix_dw_a_base_01_prev:dw-a-base-01
corpus_exprmatrix_dw_b_agree_01_prev:dw-b-agree-01
corpus_exprmatrix_dw_b_base_01_prev:dw-b-base-01
corpus_exprmatrix_i1_i_c_agree_01_prev:i1-i-c-agree-01-runerrs
corpus_exprmatrix_i1_i_c_base_01_prev:i1-i-c-base-01-runerrs
corpus_exprmatrix_i1_i_u_agree_01_prev:i1-i-u-agree-01
corpus_exprmatrix_i1_i_u_base_01_prev:i1-i-u-base-01
corpus_exprmatrix_i1_j_c_agree_01_prev:i1-j-c-agree-01-runerrs
corpus_exprmatrix_i1_j_c_base_01_prev:i1-j-c-base-01-runerrs
corpus_exprmatrix_i1_j_u_agree_01_prev:i1-j-u-agree-01
corpus_exprmatrix_i1_j_u_base_01_prev:i1-j-u-base-01
corpus_exprmatrix_i2_i_c_agree_01_prev:i2-i-c-agree-01-runerrs
corpus_exprmatrix_i2_i_c_base_01_prev:i2-i-c-base-01-runerrs
corpus_exprmatrix_i2_i_u_agree_01_prev:i2-i-u-agree-01
corpus_exprmatrix_i2_i_u_base_01_prev:i2-i-u-base-01
corpus_exprmatrix_i2_j_c_agree_01_prev:i2-j-c-agree-01-runerrs
corpus_exprmatrix_i2_j_c_base_01_prev:i2-j-c-base-01-runerrs
corpus_exprmatrix_i2_j_u_agree_01_prev:i2-j-u-agree-01
corpus_exprmatrix_i2_j_u_base_01_prev:i2-j-u-base-01
corpus_exprmatrix_if_a_agree_01_prev:if-a-agree-01
corpus_exprmatrix_if_a_base_01_prev:if-a-base-01
corpus_exprmatrix_if_b_agree_01_prev:if-b-agree-01
corpus_exprmatrix_if_b_base_01_prev:if-b-base-01
corpus_exprmatrix_pf_a_agree_01_prev:pf-a-agree-01
corpus_exprmatrix_pf_b_agree_01_prev:pf-b-agree-01
corpus_exprmatrix_pl_a_agree_01_prev:pl-a-agree-01
corpus_exprmatrix_pl_a_base_01_prev:pl-a-base-01
corpus_exprmatrix_pl_b_agree_01_prev:pl-b-agree-01
corpus_exprmatrix_pl_b_base_01_prev:pl-b-base-01
corpus_exprmatrix_pq_a_agree_01_prev:pq-a-agree-01
corpus_exprmatrix_pq_a_base_01_prev:pq-a-base-01
corpus_exprmatrix_pq_b_agree_01_prev:pq-b-agree-01
corpus_exprmatrix_pq_b_base_01_prev:pq-b-base-01
corpus_exprmatrix_print_a_agree_01_prev:print-a-agree-01
corpus_exprmatrix_print_a_base_01_prev:print-a-base-01
corpus_exprmatrix_print_a_fix234_01_prev:print-a-fix234-01
corpus_exprmatrix_print_b_agree_01_prev:print-b-agree-01
corpus_exprmatrix_print_b_base_01_prev:print-b-base-01
corpus_exprmatrix_print_b_fix234_01_prev:print-b-fix234-01
corpus_exprmatrix_pw_a_agree_01_prev:pw-a-agree-01
corpus_exprmatrix_pw_a_base_01_prev:pw-a-base-01
corpus_exprmatrix_pw_b_agree_01_prev:pw-b-agree-01
corpus_exprmatrix_pw_b_base_01_prev:pw-b-base-01
corpus_runerr:t01_int
corpus_runerr:t02_float
corpus_runerr:t04_arr
corpus_runerr:t05_proc
corpus_runerr:t06_flow
corpus_runerr:t10_sort
corpus_runerr:t11_math
corpus_runerr:t152_poly
corpus_runerr:t156_bmpoly
corpus_runerr:t157_chunky
corpus_runerr:t162_anim
corpus_runerr:t164_display
corpus_runerr:t31_list
corpus_runerr:t52_bank
corpus_runerr:t53_fileran
corpus_runerr:t60_crunch
corpus_runerr:t72_wedit
corpus_serial:t64_serialrx
corpus_serial_runerr:t64_serialrx
examples_a1200:blits
examples_a1200:colorcycle
examples_a1200:display
examples_a1200:doublebuffer
examples_a1200:gadgets
examples_a1200:hello
examples_a1200:menus
examples_a1200:scrolling
examples_a1200:sprites
examples_a1200:textview
examples_a1200:wavegen
examples_a1200:windows
examples_a500:blits
examples_a500:colorcycle
examples_a500:display
examples_a500:doublebuffer
examples_a500:gadgets
examples_a500:menus
examples_a500:scrolling
examples_a500:sprites
examples_a500:textview
examples_a500:wavegen
examples_a500:windows
regression_compiler_expr_depth_prev:compiler-expr-depth
regression_compiler_pow_fraction_exponent_prev:compiler-pow-fraction-exponent
site_examples_run:page-compared-with-original-expressions-2
site_examples_run:page-compared-with-original-expressions-5
site_examples_run:page-compared-with-original-expressions-type-system-1
site_examples_run:page-compared-with-original-expressions-type-system-11
site_examples_run:page-compared-with-original-expressions-type-system-12
site_examples_run:page-compared-with-original-expressions-type-system-14
site_examples_run:page-compared-with-original-expressions-type-system-16
site_examples_run:page-compared-with-original-expressions-type-system-19
site_examples_run:page-compared-with-original-expressions-type-system-2
site_examples_run:page-compared-with-original-expressions-type-system-21
site_examples_run:page-compared-with-original-expressions-type-system-22
site_examples_run:page-compared-with-original-expressions-type-system-3
site_examples_run:page-compared-with-original-expressions-type-system-5
site_examples_run:page-compared-with-original-expressions-type-system-6
site_examples_run:page-compared-with-original-expressions-type-system-7
site_examples_run:page-compared-with-original-expressions-type-system-8
site_examples_run:page-compared-with-original-expressions-type-system-9
site_examples_run:page-compared-with-original-expressions-type-system-chain-wrap
site_examples_run:page-compared-with-original-expressions-type-system-div0
site_examples_run:page-how-blitz2-works-compiling-1
site_examples_run:page-language-expressions-1
site_examples_run:page-language-types-1
ted_ab:06-compile:Cc-Pc
ted_ab:29-cmp-t06_flow:Cc-Pc
ted_ab:29-cmp-t11_math:Cc-Pc
ted_ab:43-opts-switches:Cc-Pc
ted_ab:60-xtra-bits-runtime:Cc-Pc
```
