# The changed results of task group 2

The For loops of programs compiled without runtime error checking, and Pop
For in both kinds of programs. Compared with afe5d3e0b
(`-DBLITZ2_PREV=afe5d3e0b`), 171 entries of `PREV_INTENDED`; they hold for
the commits of the tasks 2.1 to 2.4 together.

## The rule

- Every executable compiled without runtime error checking whose source has a
  For changes, and no other one of them (tasks 2.1 to 2.3).
- An executable compiled with runtime error checking changes only when a
  block of its source has several Pop For in a row and the loops they remove
  differ in size (a Byte or Word counter and another one; task 2.4). No
  compared source did before; the new test `for-pop` does.
- A source with more Pop For in a row than open loops is refused (the data
  source `toomany.bas` of `for-pop`).
- No library changes.
- No output of a compared program changes.

## How it was checked

1. The comparisons without a list: `prev_results`, every test `*_prev`,
   `corpus`, `corpus_runerr`, `corpus_req`, `corpus_serial`,
   `corpus_serial_runerr`, `corpus_cd`, `corpus_cd_prev`, `site_examples_*`,
   `examples_a1200`, `examples_a500` (844 tests). Each names its differences;
   the list below is their sum. `prev_results`, the passes with runtime error
   checking and both passes of the examples have none. In no pass does an
   output differ. `ted_ab` runs only when `corpus` passes, so its three
   entries come from the run of step 3 without them.
2. Each source against the rule, not only each entry: is there a For in the
   source (comments and strings left out), is runtime error checking off, and
   is it in the list?
   - `corpus_cd_prev`: 496 sources compile, 91 of them with runtime error
     checking off (the first switch word of the `.xtra`), 43 of the 91 have a
     For; exactly these 43 differ. Together they are 1,900,276 bytes instead
     of 1,916,332.
   - `corpus`: 74 sources, 61 with a For, the same 61 differ;
     `corpus_serial`: its one source; the site examples: 7 of 140 have a For,
     the same 7 differ.
   - `ted_ab`: only the executables the editor makes of three corpus sources
     with a For (runtime error checking off) differ; all else TED writes and
     shows is the same.
   - the tests of the BASIC test model, by source and data source: each
     compile without runtime error checking and with a For differs, except
     those that end with the same compile error in both.
3. The same comparisons with the list as `PREV_INTENDED`, and `ted_ab`: a
   difference that is not listed and an entry without a difference fail; all
   pass.

## The list

`PREV_INTENDED` is these lines joined with `;`.

```
blitz2_compile_errors_blocks_prev:compile-errors-blocks
blitz2_expr_arrays_prev:expr-arrays
blitz2_expr_divpow2_prev:expr-divpow2
blitz2_expr_limits_prev:expr-limits
blitz2_expr_modpow2_prev:expr-modpow2
blitz2_expr_nosave_prev:expr-nosave
blitz2_expr_q48_paths_prev:expr-q48-paths
blitz2_expr_tsr_div0_value_prev:expr-tsr-div0-value
blitz2_expr_tsr_quick_to_float_prev:expr-tsr-quick-to-float
blitz2_for_leave_prev:for-leave
blitz2_for_pop_prev:for-pop
blitz2_for_pop_prev:for-pop-runerrs
blitz2_for_pop_prev:for-pop/toomany.bas
blitz2_for_pop_prev:for-pop/toomany.bas-runerrs
blitz2_for_stack_prev:for-stack
blitz2_for_values_prev:for-values
blitz2_intrinsic_frac_prev:intrinsic-frac
blitz2_intrinsic_int_prev:intrinsic-int
blitz2_literal_strings_prev:literal-strings
blitz2_model_numbering_prev:model-numbering
blitz2_original_products_prev:original-products
blitz2_runerrs_off_prev:runerrs-off
blitz2_runerrs_off_prev:runerrs-off/other.bas
blitz2_runerrs_off_prev:runerrs-off/with.bas
blitz2_runerrs_off_prev:runerrs-off/without.bas
bug_orig_compiler_array_later_index_prev:compiler-array-later-index
bug_orig_compiler_calcvar_listoff_prev:compiler-calcvar-listoff
bug_orig_compiler_eval_eqlt_operator_prev:compiler-eval-eqlt-operator
bug_orig_compiler_exe_pad_word_prev:compiler-exe-pad-word
bug_orig_compiler_expr_1178_i1_i_u_01_prev:compiler-expr-1178-i1-i-u-01
bug_orig_compiler_expr_1178_i1_j_u_01_prev:compiler-expr-1178-i1-j-u-01
bug_orig_compiler_expr_1178_i2_i_u_01_prev:compiler-expr-1178-i2-i-u-01
bug_orig_compiler_expr_1178_i2_j_u_01_prev:compiler-expr-1178-i2-j-u-01
bug_orig_compiler_expr_1235_i1_i_now_u_01_prev:compiler-expr-1235-i1-i-now-u-01
bug_orig_compiler_expr_1235_i1_i_u_01_prev:compiler-expr-1235-i1-i-u-01
bug_orig_compiler_expr_1235_i1_j_now_u_01_prev:compiler-expr-1235-i1-j-now-u-01
bug_orig_compiler_expr_1235_i2_i_now_u_01_prev:compiler-expr-1235-i2-i-now-u-01
bug_orig_compiler_expr_1235_i2_i_u_01_prev:compiler-expr-1235-i2-i-u-01
bug_orig_compiler_expr_1235_i2_j_now_u_01_prev:compiler-expr-1235-i2-j-now-u-01
bug_orig_compiler_fold_mod_relocs_prev:compiler-fold-mod-relocs
bug_orig_compiler_let_left_a3_prev:compiler-let-left-a3
bug_orig_compiler_let_left_string_prev:compiler-let-left-string
bug_orig_compiler_muld1_x256_prev:compiler-muld1-x256
bug_orig_compiler_resident_stale_bytes_prev:compiler-resident-stale-bytes
bug_orig_compiler_tokecode_stub_release_prev:compiler-tokecode-stub-release
corpus:t03_str
corpus:t04_arr
corpus:t05_proc
corpus:t06_flow
corpus:t09_memacc
corpus:t100_iff
corpus:t101_brexx
corpus:t10_sort
corpus:t110_audio
corpus:t111_tracker
corpus:t112_med
corpus:t11_math
corpus:t120_bitmap
corpus:t121_palette
corpus:t122_palscreen
corpus:t123_blitzfade
corpus:t130_blit
corpus:t131_bblit
corpus:t132_qblit
corpus:t133_stencil
corpus:t134_blitzblit
corpus:t140_shapes
corpus:t141_shapetrix
corpus:t142_sprites
corpus:t143_colls
corpus:t144_anim
corpus:t14_select
corpus:t150_scroll
corpus:t151_line
corpus:t152_poly
corpus:t153_circle
corpus:t154_fill
corpus:t155_clipblit
corpus:t156_bmpoly
corpus:t157_chunky
corpus:t158_2dfuzz
corpus:t159_polyfuzz
corpus:t160_gameio
corpus:t161_blitzkeys
corpus:t162_anim
corpus:t163_blitzcop
corpus:t164_display
corpus:t20_strfunc
corpus:t21_val
corpus:t22_latin1
corpus:t30_date
corpus:t31_list
corpus:t41_io
corpus:t50_fileio
corpus:t51_cliargs
corpus:t52_bank
corpus:t53_fileran
corpus:t60_crunch
corpus:t61_arexx
corpus:t62_serial
corpus:t70_window
corpus:t71_wevents
corpus:t72_wedit
corpus:t81_screen
corpus:t82_font
corpus:t90_gadgets
corpus_cd_prev:BLITZ2_PDDISK_1/DEFENDER/DEFENDER.BB2
corpus_cd_prev:BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2
corpus_cd_prev:BLITZ2_PDDISK_3/CAFFEINEFREE/CAFFEINEFREE.BB
corpus_cd_prev:BLITZ2_PDDISK_3/STARTREK/STARTREK.BB2
corpus_cd_prev:BLITZ2_PDDISK_3/TURBOHOCKEY/TURBOHOCKEY.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/TEDSDEMOS/CHECKBOARD.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/TEDSDEMOS/LINE_TORUS6.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/USERCODE2/CHECKERSCAPE.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/USERCODE2/STARFIELD2.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/USERCODE2/T-MAPPING.BB2
corpus_cd_prev:BUM10B/BUM10EXAMPLES1/USERCODE1/ALIENWINDOW.BB2
corpus_cd_prev:BUM10B/BUM10EXAMPLES1/USERCODE1/HIGH_SCORE.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE4AGA.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE6.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE6AGA.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE7AGA.BB2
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
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/SPHERE.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/GREP.BB
corpus_cd_prev:EXAMPLES/ANDREWSDEMOS/3DLAND.BB2
corpus_cd_prev:EXAMPLES/ANDREWSDEMOS/ART5.BB
corpus_cd_prev:EXAMPLES/ANDREWSDEMOS/DUAL.BB
corpus_cd_prev:EXAMPLES/ANDREWSDEMOS/SCRATCH.BB
corpus_cd_prev:EXAMPLES/TEDSDEMOS/LAVALAMP.BB2
corpus_cd_prev:EXTRAS/LIBSDEV/TOOLSSRC/FDCONVERT.BB2
corpus_cd_prev:EXTRAS/LIBSDEV/TOOLSSRC/VIEWLIBS.BB2
corpus_cd_prev:INTERNET/DUNGEN/DUNGEONEX.SRC/EXPL.EDITOR1.1.BB
corpus_cd_prev:INTERNET/DUNGEN/DUNGEONEX.SRC/EXPLORER1.4.BB
corpus_exprmatrix_i1_a_u_agree_01_prev:i1-a-u-agree-01
corpus_exprmatrix_i1_i_u_agree_01_prev:i1-i-u-agree-01
corpus_exprmatrix_i1_i_u_base_01_prev:i1-i-u-base-01
corpus_exprmatrix_i1_j_u_agree_01_prev:i1-j-u-agree-01
corpus_exprmatrix_i1_j_u_base_01_prev:i1-j-u-base-01
corpus_exprmatrix_i2_a_u_agree_01_prev:i2-a-u-agree-01
corpus_exprmatrix_i2_i_u_agree_01_prev:i2-i-u-agree-01
corpus_exprmatrix_i2_i_u_base_01_prev:i2-i-u-base-01
corpus_exprmatrix_i2_j_u_agree_01_prev:i2-j-u-agree-01
corpus_exprmatrix_i2_j_u_base_01_prev:i2-j-u-base-01
corpus_serial:t64_serialrx
regression_compiler_expr_depth_prev:compiler-expr-depth
site_examples_compile:banklib-1
site_examples_compile_rwe_1999:riapplib-1
site_examples_compile_rwe_1999:ridebuglib-1
site_examples_compile_rwe_1999:ridisasmlib-1
site_examples_compile_rwe_1999:rigfxlib-1
site_examples_run:cliargslib-1
site_examples_run_rwe_1999:rithreadlib-1
ted_ab:29-cmp-t03_str:Cc-Pc
ted_ab:29-cmp-t06_flow:Cc-Pc
ted_ab:29-cmp-t11_math:Cc-Pc
```
