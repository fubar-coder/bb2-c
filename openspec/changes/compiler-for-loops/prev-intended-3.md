# The changed results of task group 3

The For loops of programs compiled with runtime error checking, gosublib's new
routine and debuglib. Compared with 379edfa59 (`-DBLITZ2_PREV=379edfa59`),
383 entries of `PREV_INTENDED`; they hold for the two commits of the tasks 3.1
to 3.5 together. With the first one alone the library files are only
`gosublib.obj`.

## The rule

- No executable compiled without runtime error checking changes.
- An executable compiled with runtime error checking changes when its source,
  the included files with it, has
  - a For (the new loop), or
  - a Return or Pop Gosub in a checked section: gosublib is linked whole and is
    64 bytes longer (`nextchk` and its text), or
  - with the port's `acidlibs`, a statement that uses debuglib (BLITZ, AMIGA,
    QAMIGA, Stop): debuglib is 8 bytes longer.
- `gosublib.obj`, and with task 3.5 `acidlibs` and the debuglib objects,
  change; no other library file.
- No output of a compared program changes, and no source that compiled is
  refused.

## How it was checked

1. The comparisons without a list: `prev_results`, every test `*_prev`,
   `corpus`, `corpus_runerr`, `corpus_req`, `corpus_serial`,
   `corpus_serial_runerr`, `corpus_cd`, `corpus_cd_prev`, `site_examples_*`,
   `examples_a1200`, `examples_a500`, `ted_ab` (845 tests). Each names its
   differences; the list below is their sum. No line "OUTPUT DIFFERS" in any
   pass. `corpus`, `corpus_serial`, the site examples and `ted_ab`, all without
   runtime error checking, have no difference.
2. Each source against the rule, not only each entry (comments and strings
   left out):
   - `corpus_cd_prev`: 496 sources compile. The 91 with runtime error checking
     off (the first switch word of the `.xtra`) are identical. Of the 405 with
     it on 157 have a For and 8 a Return and no For; these 165 differ, and 3
     more whose For stands in a file they include (`G3D_DEMO1`,
     `FUN_EXAMPLE1`, `FUN_EXAMPLE5`); the other 237 are identical. The 168
     together are 6,405,252 bytes instead of 6,407,928.
   - `corpus_runerr`: 138 sources, 61 with a For and 1 with a Return only; these
     62 differ, and `t74_mouse`, which has BLITZ and AMIGA and neither: 8 bytes
     more, the length debuglib gained. `corpus_serial_runerr`: its one source.
     `corpus_req`: 3 sources without a For, identical.
   - `examples_a1200`: the 14 of 17 with a For; `examples_a500`: 13 of 16.
   - the tests of the BASIC test model: every compile with runtime error
     checking (`-runerrs`) of a driver differs, since the driver calls its cases
     with Gosub; of the data sources compiled with it those without For and
     Return are identical. No compile without runtime error checking differs;
     the one entry without `-runerrs`, `compiler-data-pad-byte`, has a
     Compile/Run job, which always has runtime error checking.
3. The same comparisons with the list as `PREV_INTENDED`: a difference that is
   not listed and an entry without a difference fail; all pass.

## The list

`PREV_INTENDED` is these lines joined with `;`.

```
blitz2/acidlibs
blitz2_array_index_code_prev:array-index-code-runerrs
blitz2_array_index_div0_prev:array-index-div0-runerrs
blitz2_cond_branch_prev:cond-branch-runerrs
blitz2_const_point_fold_word_prev:const-point-fold-word-runerrs
blitz2_const_point_fold_word_prev:const-point-fold-word-runerrs-overflow
blitz2_const_point_whole_value_prev:const-point-whole-value-runerrs
blitz2_const_point_whole_value_prev:const-point-whole-value-runerrs-overflow
blitz2_const_shift_q48_value_prev:const-shift-q48-value-runerrs
blitz2_const_shift_q48_value_prev:const-shift-q48-value-runerrs-overflow
blitz2_debuginfo_constants_prev:debuginfo-constants/consts.bas-runerrs-debuginfo
blitz2_debuginfo_constants_prev:debuginfo-constants-runerrs
blitz2_debuginfo_labels_prev:debuginfo-labels/consts.bas-runerrs-debuginfo
blitz2_debuginfo_labels_prev:debuginfo-labels-runerrs
blitz2_debug_on_prev:debug-on-runerrs
blitz2_defaultdbug_kept_prev:defaultdbug-kept-runerrs
blitz2_defaultdbug_restored_prev:defaultdbug-restored-runerrs
blitz2_defaultdbug_unloaded_prev:defaultdbug-unloaded-runerrs
blitz2_directmode_libcode_prev:directmode-libcode-runerrs
blitz2_directmode_lines_prev:directmode-lines-runerrs
blitz2_directmode_stack_prev:directmode-stack-runerrs
blitz2_expr_arrays_prev:expr-arrays-runerrs
blitz2_expr_bitops_const_left_prev:expr-bitops-const-left-runerrs
blitz2_expr_bitops_const_wide_checked_prev:expr-bitops-const-wide-checked-runerrs
blitz2_expr_bitops_const_wide_checked_prev:expr-bitops-const-wide-checked-runerrs-overflow
blitz2_expr_build_prev:expr-build-runerrs
blitz2_expr_calls_prev:expr-calls-runerrs
blitz2_expr_divpow2_prev:expr-divpow2-runerrs
blitz2_expr_leaves_prev:expr-leaves-runerrs
blitz2_expr_libcalls_prev:expr-libcalls-runerrs
blitz2_expr_libs_many_prev:expr-libs-many-runerrs
blitz2_expr_lookahead_prev:expr-lookahead-runerrs
blitz2_expr_modpow2_prev:expr-modpow2-runerrs
blitz2_expr_nosave_prev:expr-nosave-runerrs
blitz2_expr_print_cmp_typeword_prev:expr-print-cmp-typeword-runerrs
blitz2_expr_q48_to_float_prev:expr-q48-to-float-runerrs
blitz2_expr_strings_prev:expr-strings-runerrs
blitz2_expr_tsr_array_index_prev:expr-tsr-array-index-runerrs
blitz2_expr_tsr_div0_checked_prev:expr-tsr-div0-checked-runerrs
blitz2_expr_tsr_intrinsic_checked_prev:expr-tsr-intrinsic-checked-runerrs
blitz2_expr_tsr_intrinsic_checked_prev:expr-tsr-intrinsic-checked-runerrs-overflow
blitz2_expr_tsr_shift_top_const_prev:expr-tsr-shift-top-const-runerrs
blitz2_expr_tsr_shift_top_const_prev:expr-tsr-shift-top-const-runerrs-overflow
blitz2_for_checks_prev:for-checks-runerrs
blitz2_for_entry_prev:for-entry-runerrs
blitz2_for_leave_prev:for-leave-runerrs
blitz2_for_list_prev:for-list-runerrs
blitz2_for_overflow_prev:for-overflow-runerrs-overflow
blitz2_for_pop_prev:for-pop-runerrs
blitz2_for_values_prev:for-values-runerrs
blitz2_frac_string_prev:frac-string-runerrs
blitz2_frames_ctrlc_prev:frames-ctrlc-runerrs
blitz2_frames_end_prev:frames-end-runerrs
blitz2_frames_gosub_prev:frames-gosub-runerrs
blitz2_frames_procedures_prev:frames-procedures-runerrs
blitz2_frames_setint_error_prev:frames-setint-error-runerrs
blitz2_frames_setint_seterr_prev:frames-setint-seterr-runerrs
blitz2_frames_start_cli_prev:frames-start-cli-runerrs
blitz2_frames_start_editor_prev:frames-start-editor-runerrs
blitz2_frames_start_wb_prev:frames-start-wb-runerrs
blitz2_intrinsic_asc_prev:intrinsic-asc-runerrs
blitz2_intrinsic_frac_lib_prev:intrinsic-frac-lib-runerrs
blitz2_intrinsic_frac_prev:intrinsic-frac-runerrs
blitz2_intrinsic_int_lib_prev:intrinsic-int-lib-runerrs
blitz2_intrinsic_int_prev:intrinsic-int-runerrs
blitz2_intrinsic_len_lib_prev:intrinsic-len-lib-runerrs
blitz2_intrinsic_len_prev:intrinsic-len-runerrs
blitz2_proc_string_endfunction_prev:proc-string-endfunction-runerrs
blitz2_runerrs_calls_prev:runerrs-calls-runerrs
blitz2_runerrs_inline_prev:runerrs-inline-runerrs
blitz2_runerrs_layout_prev:runerrs-layout-runerrs
blitz2_runerrs_modes_prev:runerrs-modes-runerrs
blitz2_runerrs_procedures_prev:runerrs-procedures-runerrs
blitz2_runerrs_setint_prev:runerrs-setint-runerrs
blitz2_select_case_const_overflow_prev:select-case-const-overflow-runerrs-overflow
blitz2_select_case_exact_prev:select-case-exact-runerrs
blitz2_select_fraction_runerr_prev:select-fraction-runerr-runerrs
blitz2_selftest_model_local_data_prev:model-local-data-runerrs
bug_orig_compiler_data_pad_byte_prev:compiler-data-pad-byte
bug_orig_compiler_directmode_empty_statement_colons_prev:compiler-directmode-empty-statement-colons-runerrs
bug_orig_compiler_directmode_empty_statement_prev:compiler-directmode-empty-statement-runerrs
bug_orig_compiler_even_pad_byte_code_prev:compiler-even-pad-byte-code-runerrs
bug_orig_compiler_even_pad_byte_prev:compiler-even-pad-byte-runerrs
bug_orig_compiler_expr_1178_1189_i1_j_c_01_prev:compiler-expr-1178-1189-i1-j-c-01-runerrs
bug_orig_compiler_expr_1178_1189_i2_j_c_01_prev:compiler-expr-1178-1189-i2-j-c-01-runerrs
bug_orig_compiler_expr_1178_i1_i_c_01_prev:compiler-expr-1178-i1-i-c-01-runerrs
bug_orig_compiler_expr_1178_i1_j_c_01_prev:compiler-expr-1178-i1-j-c-01-runerrs
bug_orig_compiler_expr_1178_i2_i_c_01_prev:compiler-expr-1178-i2-i-c-01-runerrs
bug_orig_compiler_expr_1178_i2_j_c_01_prev:compiler-expr-1178-i2-j-c-01-runerrs
bug_orig_compiler_expr_1189_i1_j_c_01_prev:compiler-expr-1189-i1-j-c-01-runerrs
bug_orig_compiler_expr_1189_i2_j_c_01_prev:compiler-expr-1189-i2-j-c-01-runerrs
bug_orig_compiler_expr_1235_i1_i_c_01_prev:compiler-expr-1235-i1-i-c-01-runerrs
bug_orig_compiler_expr_1235_i1_i_now_c_01_prev:compiler-expr-1235-i1-i-now-c-01-runerrs
bug_orig_compiler_expr_1235_i1_j_c_01_prev:compiler-expr-1235-i1-j-c-01-runerrs
bug_orig_compiler_expr_1235_i1_j_now_c_01_prev:compiler-expr-1235-i1-j-now-c-01-runerrs
bug_orig_compiler_expr_1235_i2_i_c_01_prev:compiler-expr-1235-i2-i-c-01-runerrs
bug_orig_compiler_expr_1235_i2_i_now_c_01_prev:compiler-expr-1235-i2-i-now-c-01-runerrs
bug_orig_compiler_expr_1235_i2_j_c_01_prev:compiler-expr-1235-i2-j-c-01-runerrs
bug_orig_compiler_expr_1235_i2_j_now_c_01_prev:compiler-expr-1235-i2-j-now-c-01-runerrs
bug_orig_compiler_func_noparam_stackchk_prev:compiler-func-noparam-stackchk-runerrs
bug_orig_compiler_let_left_a3_prev:compiler-let-left-a3-runerrs
bug_orig_compiler_let_left_string_prev:compiler-let-left-string-runerrs
bug_orig_compiler_run_after_loaddmod_prev:compiler-run-after-loaddmod-runerrs
bug_orig_compiler_runerrs_lib_checks_prev:compiler-runerrs-lib-checks-runerrs
corpus_cd_prev:BSS3/REDMAPEDITOR/EXAMPLES/EXAMPLE_MAP/EXAMPLE.BB
corpus_cd_prev:BUI4/DAVES_CODE/ANIMATION/ANIM.BB2
corpus_cd_prev:BUI4/DAVES_CODE/HIGH_SCORE/HIGH_SCORE.BB2
corpus_cd_prev:BUI4/DAVES_CODE/TEXT_PLOT/PLOT_SOME_TEXT.BB2
corpus_cd_prev:BUI4/TUTORIAL/TUTORIAL.BB2
corpus_cd_prev:BUI5/FADING/AGA_FADE.BB2
corpus_cd_prev:BUI5/FLAG/FLAG_WITH_TEXT.BB2
corpus_cd_prev:BUI5/MAKEFILE/INCLUDES/BMAPHANDLER.BB
corpus_cd_prev:BUI5/MAKEFILE/INCLUDES/BOLT/GETLINK_ADDR.BB
corpus_cd_prev:BUI5/MAKEFILE/INCLUDES/BOLT/GETLINK_NAME.BB
corpus_cd_prev:BUI5/MAKEFILE/INCLUDES/STRING/EQUALS.BB
corpus_cd_prev:BUI5/MAKEFILE/INCLUDES/STRING/SPACESORT.BB
corpus_cd_prev:BUI5/MAPS/PROGRAM.BB2
corpus_cd_prev:BUI6/DAVES_CODE/ANIMATION/ANIM.BB2
corpus_cd_prev:BUI6/DAVES_CODE/TEXT_PLOT/PLOT_SOME_TEXT.BB2
corpus_cd_prev:BUI6/PACKHAMEXPLAINSSOURCE/AREXXEXAMPLE.BB2
corpus_cd_prev:BUI7/DAVE_W/SCROLL_TEXT/SCROLL_TEXT.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/ABALL2.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/CATHWHEEL.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/CHECKS.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/CUBERENDER.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/RCANDLE.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/SCROLL.BB2
corpus_cd_prev:BUI7/MARBLES/SOURCE/TOWERGEN.BB2
corpus_cd_prev:BUI8/PGC/LINK/LINK.BB2
corpus_cd_prev:BUI8/PGC/LOADMAP/LOADMAP.BB2
corpus_cd_prev:BUI8/PGC/PGC/PGC.BB
corpus_cd_prev:BUI8/PGC/PGC/SIN.BB
corpus_cd_prev:BUI8/SHED/SHAPE-ED/SHAPEFORMAT.BB
corpus_cd_prev:BUI9/PROJECTBUI/MAPMAKER.BB
corpus_cd_prev:BUI9/SHED/SHAPE-ED/SHAPEFORMAT.BB
corpus_cd_prev:BUM10A/BLITZLIBS/VIEWLIBS.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/TEDSDEMOS/BRESENHAM.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/TEDSDEMOS/DISPCONTROL.BB2
corpus_cd_prev:BUM10A/BUM10EXAMPLES2/USERCODE2/FUN_MATRIX.BB2
corpus_cd_prev:BUM10B/BUM10EXAMPLES1/USERCODE1/INCBIN.BB2
corpus_cd_prev:BUM10B/BUM10EXAMPLES1/USERCODE1/KEYMON.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO1.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO2.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/G3D_DEMO3.BB2
corpus_cd_prev:BUM9A/BUM9EXAMPLES2/GORNY_3D/GORNY3DLIB.BB2
corpus_cd_prev:BUM9B/BLITZLIBS/VIEWLIBS.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE0.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE1.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE2.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE3.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE4.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE5.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE9.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_MATRIX.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_OBJECTS.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/BEZIER1.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/DYNALIST.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/GT_DEMO.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/KEYBOARD.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/SQUIRT.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERCODE/TOONA12.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERGAME/BLITZMAN/BLITZMAN.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERGAME/BLITZMAN/BMMAKEPATHS.BB2
corpus_cd_prev:BUM9B/BUM9EXAMPLES1/USERGAME/WBSNAKE/WBSNAKE.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/AMIGAABALLS.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/BIO.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/CLOCK.BB
corpus_cd_prev:EXAMPLES/AMIGAMODE/CONVERTH.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/MEDPLAYER.BB
corpus_cd_prev:EXAMPLES/AMIGAMODE/NEWCLI.BB
corpus_cd_prev:EXAMPLES/AMIGAMODE/PALETTE.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/STICKERS.BB
corpus_cd_prev:EXAMPLES/AMIGAMODE/TEXTVIEW.BB2
corpus_cd_prev:EXAMPLES/AMIGAMODE/WRITE3D.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/BBLITS.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/BLITZBALLS.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/DBSCROLLING.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/DISPLAY1.BB
corpus_cd_prev:EXAMPLES/BLITZMODE/DISPLAY2.BB
corpus_cd_prev:EXAMPLES/BLITZMODE/DISPLAY_TEST.BB
corpus_cd_prev:EXAMPLES/BLITZMODE/DUALPF.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/DUALPLAYFIELD.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/SCROLLER.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/SCROLLING.BB2
corpus_cd_prev:EXAMPLES/BLITZMODE/SMOOTHSCROLLING.BB2
corpus_cd_prev:EXAMPLES/MARKSDEMOS/BSPREAD/BSPREAD.BB2
corpus_cd_prev:EXAMPLES/MARKSDEMOS/CCK/CCK.BB2
corpus_cd_prev:EXAMPLES/MARKSDEMOS/QUIKASM/QUIKASM.BB2
corpus_cd_prev:EXAMPLES/SIMONSDEMOS/DUNGEON.BB
corpus_cd_prev:EXAMPLES/SIMONSDEMOS/EDIT.BB
corpus_cd_prev:EXAMPLES/SIMONSDEMOS/ISOBLASTER.BB
corpus_cd_prev:EXAMPLES/SIMONSDEMOS/ISORENDER.BB
corpus_cd_prev:EXAMPLES/TEDSDEMOS/BENDY.BB2
corpus_cd_prev:EXAMPLES/TEDSDEMOS/PSCYHOC.BB2
corpus_cd_prev:EXAMPLES/TEDSDEMOS/TRIPLANES.BB2
corpus_cd_prev:EXAMPLES/TOOLS/INTUITOOLS2.BB
corpus_cd_prev:EXAMPLES/TOOLS/INTUITOOLS.BB
corpus_cd_prev:EXAMPLES/TOOLS/SHAPEGRABBER.BB
corpus_cd_prev:EXAMPLES/TOOLS/SHAPESMAKER.BB
corpus_cd_prev:INTERNET/GORNY/3DLIB.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/GOSUB.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/NESTEDFORNEXT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/ONGOSUB.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/POP.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/SETERR.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/ARRAY.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/02.VARIABLE_HANDLING/SORT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/03.PROCEDURES/FUNCTIONRETURN.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/03.PROCEDURES/SHARED.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/03.PROCEDURES/STATEMENTRETURN.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/ABS.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/COS.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/FRAC.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/INT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/QABS.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/QFRAC.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/RND.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/SIN.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/05.NUMERIC_FUNCTIONS/TAN.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/07.FILE_ACCESS/EOF.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/08.COMPILER_DIRECTIVES/CNIF.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/10.MEMORY_ACCESS/CALL.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/11.PROGRAM_STARTUP/NUMPARS.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/12.OBJECT_HANDLING/USE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/14.SHAPES/GETASHAPE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/14.SHAPES/ROTATE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/14.SHAPES/SCALE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/BOX.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/BOXF.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/CIRCLE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/CIRCLEF.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/LINE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/PLOT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/POINT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/16.2D_DRAWING/SCROLL.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/17.PAL_FADES_CYCLING/FADEIN.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/18.SOUND/INITSOUND.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/18.SOUND/SOUNDDATA.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/18.SOUND/VOLUME.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/COLSPLIT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/COPLOC.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/CUSTOMCOP.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/SHOW.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/SHOWB.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/19.SLICES/SHOWF.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/20.SPRITES/GETASPRITE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/20.SPRITES/INFRONT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/20.SPRITES/INFRONTF_INFRONTB.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/BBLIT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/BLITMODE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/BUFFER.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/QUEUE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/SBLIT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/STENCIL.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/21.BLITTING/UNQUEUE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/22.COLLISIONS/SETCOLL.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/23.BLITZ_IO/COLOUR.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/23.BLITZ_IO/CURSXY.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/23.BLITZ_IO/LOCATEXY.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/25.WINDOWS/EDITFROM.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/25.WINDOWS/WBOX.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/25.WINDOWS/WCIRCLE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/25.WINDOWS/WCOLOUR.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/25.WINDOWS/WCURSXY.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/25.WINDOWS/WELLIPSE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/25.WINDOWS/WMOVE.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/25.WINDOWS/WPLOT.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/26.GADGETS/PROPGADGET.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/26.GADGETS/SHAPEGADGET.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/27.MENUS/SHAPEITEM.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/28.BREXX/CLICKBUTTON.BB2
corpus_cd_prev:INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/28.BREXX/RELMOUSE.BB2
corpus_exprmatrix_i1_i_c_agree_01_prev:i1-i-c-agree-01-runerrs
corpus_exprmatrix_i1_i_c_base_01_prev:i1-i-c-base-01-runerrs
corpus_exprmatrix_i1_i_c_fix1177_01_prev:i1-i-c-fix1177-01-runerrs
corpus_exprmatrix_i1_j_c_agree_01_prev:i1-j-c-agree-01-runerrs
corpus_exprmatrix_i1_j_c_base_01_prev:i1-j-c-base-01-runerrs
corpus_exprmatrix_i1_j_c_fix1177_01_prev:i1-j-c-fix1177-01-runerrs
corpus_exprmatrix_i2_i_c_agree_01_prev:i2-i-c-agree-01-runerrs
corpus_exprmatrix_i2_i_c_base_01_prev:i2-i-c-base-01-runerrs
corpus_exprmatrix_i2_i_c_fix1177_01_prev:i2-i-c-fix1177-01-runerrs
corpus_exprmatrix_i2_j_c_agree_01_prev:i2-j-c-agree-01-runerrs
corpus_exprmatrix_i2_j_c_base_01_prev:i2-j-c-base-01-runerrs
corpus_exprmatrix_i2_j_c_fix1177_01_prev:i2-j-c-fix1177-01-runerrs
corpus_runerr:t03_str
corpus_runerr:t04_arr
corpus_runerr:t05_proc
corpus_runerr:t06_flow
corpus_runerr:t09_memacc
corpus_runerr:t100_iff
corpus_runerr:t101_brexx
corpus_runerr:t10_sort
corpus_runerr:t110_audio
corpus_runerr:t111_tracker
corpus_runerr:t112_med
corpus_runerr:t11_math
corpus_runerr:t120_bitmap
corpus_runerr:t121_palette
corpus_runerr:t122_palscreen
corpus_runerr:t123_blitzfade
corpus_runerr:t130_blit
corpus_runerr:t131_bblit
corpus_runerr:t132_qblit
corpus_runerr:t133_stencil
corpus_runerr:t134_blitzblit
corpus_runerr:t140_shapes
corpus_runerr:t141_shapetrix
corpus_runerr:t142_sprites
corpus_runerr:t143_colls
corpus_runerr:t144_anim
corpus_runerr:t14_select
corpus_runerr:t150_scroll
corpus_runerr:t151_line
corpus_runerr:t152_poly
corpus_runerr:t153_circle
corpus_runerr:t154_fill
corpus_runerr:t155_clipblit
corpus_runerr:t156_bmpoly
corpus_runerr:t157_chunky
corpus_runerr:t158_2dfuzz
corpus_runerr:t159_polyfuzz
corpus_runerr:t160_gameio
corpus_runerr:t161_blitzkeys
corpus_runerr:t162_anim
corpus_runerr:t163_blitzcop
corpus_runerr:t164_display
corpus_runerr:t20_strfunc
corpus_runerr:t21_val
corpus_runerr:t22_latin1
corpus_runerr:t30_date
corpus_runerr:t31_list
corpus_runerr:t41_io
corpus_runerr:t50_fileio
corpus_runerr:t51_cliargs
corpus_runerr:t52_bank
corpus_runerr:t53_fileran
corpus_runerr:t60_crunch
corpus_runerr:t61_arexx
corpus_runerr:t62_serial
corpus_runerr:t70_window
corpus_runerr:t71_wevents
corpus_runerr:t72_wedit
corpus_runerr:t73_menus
corpus_runerr:t74_mouse
corpus_runerr:t81_screen
corpus_runerr:t82_font
corpus_runerr:t90_gadgets
corpus_serial_runerr:t64_serialrx
examples_a1200:blits
examples_a1200:colorcycle
examples_a1200:display
examples_a1200:doublebuffer
examples_a1200:hello
examples_a1200:mydir
examples_a1200:newtype
examples_a1200:scrolling
examples_a1200:showfile
examples_a1200:sprites
examples_a1200:strings
examples_a1200:textview
examples_a1200:wavegen
examples_a1200:windows
examples_a500:blits
examples_a500:colorcycle
examples_a500:display
examples_a500:doublebuffer
examples_a500:mydir
examples_a500:newtype
examples_a500:scrolling
examples_a500:showfile
examples_a500:sprites
examples_a500:strings
examples_a500:textview
examples_a500:wavegen
examples_a500:windows
libs/acidlibs/debuglib.obj
libs/acidlibs/variants/rwe-1999-ahi-debuglib.obj
libs/acidlibs/variants/rwe-1999-debuglib.obj
libs/acidlibs/variants/rwe-1999-eval-debuglib.obj
libs/acidlibs/variants/selftest-renumbered-debuglib.obj
libs/acidlibs/variants/selftest-same-debuglib.obj
libs/gosublib/gosublib.obj
regression_compiler_tokecode_stub_debug_prev:compiler-tokecode-stub-debug-runerrs
```
