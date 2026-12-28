# The changed results of task group 3

The value of a Select off the stack (tasks 3.1 to 3.3) and the count of Pop
Select (#1453). Compared with f7e9fa407 (`-DBLITZ2_PREV=f7e9fa407`), 156
entries of `PREV_INTENDED`; they hold for both commits together. With the
one of #1453 alone they are only the entries of
`blitz2_select_pop_prev`, `bug_orig_compiler_popselect_twice_prev` and
`corpus_cd_prev:EXAMPLES/TOOLS/INTUITOOLS.BB`. The site examples
`page-language-program-flow-4` to `-6` come with the site's commit (task 3.4).

## The rule

- An executable changes when its source, the included files with it, has a
  Select, with and without runtime error checking.
- No other executable changes, and no library file.
- No output of a compared program changes, and no source of the CD that
  compiled is refused. The one source that is refused now is
  `select-pop/toomany.bas` (more Pop Select than open Selects).

## How it was checked

1. The comparisons without a list: `prev_results`, every test `*_prev`,
   `corpus`, `corpus_runerr`, `corpus_req`, `corpus_serial`,
   `corpus_serial_runerr`, `corpus_cd`, `corpus_cd_prev`, `site_examples_*`,
   `examples_a1200`, `examples_a500`, `ted_ab`. Each names its differences;
   the list below is their sum. No line "OUTPUT DIFFERS" in any pass.
   `prev_results`, `corpus_req`, `corpus_serial` and `corpus_serial_runerr` have
   no difference; `ted_ab` differs only in the executable of `t06_flow`.
2. Each source of the CD against the rule: 496 compile, as before. 51 of
   them have a Select and 11 more include `FUN_MATRIX.BB2`, which has one;
   these 62 differ, the other 434 are identical. The 62 together are 3,816,500
   bytes instead of 3,827,176. Five are larger, by 12 to 112 bytes
   (`CONVERTH.BB2`, `STARTREK.BB2`, three copies of `VIEWLIBS.BB2`): they have a
   string Select, whose Cases free the string.
3. 5,190 generated Selects (every type of value, constant, computed and
   deep Cases, strings, nested Selects, code in front of the first Case),
   compiled by both compilers with and without runtime error checking and run on
   the host: the same output. Another 570 are refused by both with the same
   message.
4. The same comparisons with the list as `PREV_INTENDED`: a difference that is
   not listed and an entry without a difference fail; all pass.

## The list

`PREV_INTENDED` is these lines joined with `;`.

```
blitz2_compile_errors_blocks_prev:compile-errors-blocks
blitz2_const_point_whole_value_prev:const-point-whole-value
blitz2_const_point_whole_value_prev:const-point-whole-value-runerrs
blitz2_const_point_whole_value_prev:const-point-whole-value-runerrs-overflow
blitz2_debuginfo_constants_prev:debuginfo-constants
blitz2_debuginfo_constants_prev:debuginfo-constants-runerrs
blitz2_debuginfo_labels_prev:debuginfo-labels
blitz2_debuginfo_labels_prev:debuginfo-labels-runerrs
blitz2_expr_addrof_long_prev:expr-addrof-long
blitz2_expr_lookahead_prev:expr-lookahead
blitz2_expr_lookahead_prev:expr-lookahead-runerrs
blitz2_expr_nosave_prev:expr-nosave
blitz2_expr_nosave_prev:expr-nosave-runerrs
blitz2_expr_q48_paths_prev:expr-q48-paths
blitz2_expr_q48_to_float_prev:expr-q48-to-float
blitz2_expr_q48_to_float_prev:expr-q48-to-float-runerrs
blitz2_expr_tsr_compare_prev:expr-tsr-compare
blitz2_for_pop_prev:for-pop
blitz2_for_pop_prev:for-pop-runerrs
blitz2_literal_q48_const_whole_prev:literal-q48-const-whole
blitz2_offsets_fold_prev:offsets-fold
blitz2_runerrs_layout_prev:runerrs-layout-runerrs
blitz2_runerrs_off_prev:runerrs-off/other.bas
blitz2_runerrs_off_prev:runerrs-off/with.bas
blitz2_runerrs_off_prev:runerrs-off/without.bas
blitz2_select_calls_prev:select-calls
blitz2_select_calls_prev:select-calls-runerrs
blitz2_select_case_block_prev:select-case-block
blitz2_select_case_block_prev:select-case-block/legal.bas
blitz2_select_case_block_prev:select-case-block/legal.bas-runerrs
blitz2_select_case_block_prev:select-case-block-runerrs
blitz2_select_case_cmake_prev:select-case-cmake
blitz2_select_case_const_exact_prev:select-case-const-exact
blitz2_select_case_const_overflow_prev:select-case-const-overflow-runerrs-overflow
blitz2_select_case_const_prev:select-case-const
blitz2_select_case_exact_prev:select-case-exact
blitz2_select_case_exact_prev:select-case-exact-runerrs
blitz2_select_case_q48_fine_fraction_prev:select-case-q48-fine-fraction
blitz2_select_default_last_prev:select-default-last
blitz2_select_default_last_prev:select-default-last/legal.bas
blitz2_select_default_last_prev:select-default-last/legal.bas-runerrs
blitz2_select_default_last_prev:select-default-last-runerrs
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
blitz2_select_pop_prev:select-pop/toomany.bas
blitz2_select_pop_prev:select-pop/toomany.bas-runerrs
blitz2_select_stack_prev:select-stack
blitz2_select_stack_prev:select-stack-runerrs
bug_orig_compiler_decimal_calc_beyond_long_prev:compiler-decimal-calc-beyond-long
bug_orig_compiler_point_calc_whole_cmp_prev:compiler-point-calc-whole-cmp
bug_orig_compiler_point_calc_whole_cmp_prev:compiler-point-calc-whole-cmp/beyond-2e23.bas
bug_orig_compiler_popselect_twice_prev:compiler-popselect-twice
bug_orig_compiler_popselect_twice_prev:compiler-popselect-twice-runerrs
bug_orig_compiler_whole_cmp_beyond_long_prev:compiler-whole-cmp-beyond-long
bug_orig_compiler_whole_cmp_beyond_long_prev:compiler-whole-cmp-beyond-long/beyond-2e32.bas
corpus_cd_prev:BLITZ2_PDDISK_1/DEFENDER/DEFENDER.BB2
corpus_cd_prev:BLITZ2_PDDISK_3/CAFFEINEFREE/CAFFEINEFREE.BB
corpus_cd_prev:BLITZ2_PDDISK_3/STARTREK/STARTREK.BB2
corpus_cd_prev:BLITZ2_PDDISK_3/TURBOHOCKEY/TURBOHOCKEY.BB2
corpus_cd_prev:BUI4/TUTORIAL/TUTORIAL.BB2
corpus_cd_prev:BUI5/MAKEFILE/INCLUDES/BMAPHANDLER.BB
corpus_cd_prev:BUI6/PACKHAMEXPLAINSSOURCE/AREXXEXAMPLE.BB2
corpus_cd_prev:BUI7/KEVEXPLAINS/REQUESTERS.BB2
corpus_cd_prev:BUI7/LEEPACKHAM/SOURCES/MULTIGADS.BB2
corpus_cd_prev:BUI8/PGC/LINK/LINK.BB2
corpus_cd_prev:BUI8/PGC/PGC/PGC.BB
corpus_cd_prev:BUM10A/BLITZLIBS/VIEWLIBS.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/TEDSDEMOS/CHECKBOARD.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/USERCODE2/FUN_MATRIX.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO1.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO2.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO3.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/GORNY3DLIB.BB2
corpus_cd_prev:BUM9B/BLITZLIBS/VIEWLIBS.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE1.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE2.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE3.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE4AGA.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE4.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE5.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE6AGA.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE6.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE7AGA.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE9.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_MATRIX.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_OBJECTS.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/AGACHUNKYMESS.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/PSCYHO_C.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/TEDDEMOS/SNAKE_FRAC.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERGAME/BLITZMAN/BLITZMAN.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERGAME/WBSNAKE/WBSNAKE.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/BIO.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/CONVERTER.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/CONVERTH.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/GADGETS.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/NEWCLI.BB
corpus_cd_prev:EXAMPLES/AMIGAMODE/TERMINAL.BB
corpus_cd_prev:EXAMPLES/AMIGAMODE/TEXTVIEW.BB2
corpus_cd_prev:EXAMPLES/ANDREWSDEMOS/DUAL.BB
corpus_cd_prev:EXAMPLES/BLITZMODE/DISPLAY_TEST.BB
corpus_cd_prev:EXAMPLES/MARKSDEMOS/BSPREAD/BSPREAD.BB2
corpus_cd_prev:EXAMPLES/MARKSDEMOS/CCK/CCK.BB2
corpus_cd_prev:EXAMPLES/MARKSDEMOS/QUIKASM/QUIKASM.BB2
corpus_cd_prev:EXAMPLES/SIMONSDEMOS/DUNGEON.BB
corpus_cd_prev:EXAMPLES/SIMONSDEMOS/EDIT.BB
corpus_cd_prev:EXAMPLES/TOOLS/INTUITOOLS2.BB
corpus_cd_prev:EXAMPLES/TOOLS/INTUITOOLS.BB
corpus_cd_prev:EXAMPLES/TOOLS/SHAPESMAKER.BB
corpus_cd_prev:EXTRAS/LIBSDEV/ACIDLIBSRC/DEFAULTDBUG.BB2
corpus_cd_prev:EXTRAS/LIBSDEV/TOOLSSRC/VIEWLIBS.BB2
corpus_cd_prev:INTERNET/DUNGEN/DUNGEONEX.SRC/EXPLORER1.4.BB
corpus_cd_prev:INTERNET/GORNY/3DLIB.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/POP.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/SELECTCASE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/25.WINDOWS/EDITFROM.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/26.GADGETS/PROPGADGET.BB2
corpus_cd_prev:INTERNET/MUSIC.PREF.SRC/MUSIC.PREFS.BB
corpus_runerr:t06_flow
corpus_runerr:t100_iff
corpus_runerr:t14_select
corpus:t06_flow
corpus:t100_iff
corpus:t14_select
examples_a1200:errhandler
examples_a1200:gadgets
examples_a1200:menus
examples_a1200:textview
examples_a1200:wavegen
examples_a1200:windows
examples_a500:errhandler
examples_a500:gadgets
examples_a500:menus
examples_a500:textview
examples_a500:wavegen
examples_a500:windows
site_examples_run:page-compared-with-original-expressions-type-system-15
site_examples_run:page-compared-with-original-expressions-type-system-16
site_examples_run:page-compared-with-original-expressions-type-system-select-bits
site_examples_run:page-language-program-flow-1
site_examples_run:page-language-program-flow-2
site_examples_run:page-language-program-flow-3
site_examples_run:page-language-program-flow-4
site_examples_run:page-language-program-flow-5
site_examples_run:page-language-program-flow-6
ted_ab:29-cmp-t06_flow
```
