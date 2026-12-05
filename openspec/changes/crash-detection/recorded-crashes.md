# The recorded crashes (task 5.1)

The recording run of design D6: `ctest --preset bug-orig`, `originals` and
`all` (in that order, `-j8`) with `AMIGA_EMULATION_CRASH_CHECK=record` on the
worktree's commit e2cd8e9bb (Amiberry 8.5.0, 2026-12-05): every session with a
crash record (the `@stat` key `crash=`) and the end it had. The check only
recorded; every session ended as before. Results: `bug-orig` 19 of 26 failed
(the open bugs, as before), `originals` 1769 of 1769 passed, `all` 3190 of
3190 passed. The selftests `blitz2_selftest_model_crash` and `_crash_timeout`
(which force the mode on) are left out.

Columns: the ctest test, its session's config and machine, the end, the crash
(`V` vector, `A` alert code), `timed` and the limit (seconds), and the file
that declares the end.

## Figures

- all, end `timeout`: 9 sessions, 116 slot-s timed
- originals, end `done`: 11 sessions, 277 slot-s timed
- originals, end `halt`: 8 sessions, 79 slot-s timed
- originals, end `timeout`: 113 sessions, 1851 slot-s timed
- crashes by kind: V5 x34, V11 x27, V3 x24, V4 x22, A81000005 x12, A80000020 x8, V6 x7, A80000008 x4, A00000020 x2, A8000000E x1

**Sessions that end `done` after a crash: 11** (10 tests and the build fixture `rwe_refbuild`), more than the 10 of design D6: reported before the migration (task 5.2 not started).

## Sessions that end `done` after a crash (crash-check = "off" candidates): 11

| preset | test | config | machine | end | crash | timed | limit | declared in | in migration.md |
|---|---|---|---|---|---|---|---|---|---|
| originals | `bug_orig_compiler_wb_exit_permit__wb_exit_permit_originals` | s0 | a1200 | done | V4 | 6.42 | 90 | `tests/bug-orig/compiler/compiler-wb-exit-permit.test.toml` | no |
| originals | `bug_orig_record_ted_freeupa5_allocnull_dangling` | R5 | a1200 | done | A81000005 | 24.19 | 90 | `tests/bug-orig/ted/ted-freeupa5-allocnull-dangling.orig` | no |
| originals | `bug_orig_record_ted_makecop_allocmem` | R5 | a1200 | done | A8000000E | 22.37 | 90 | `tests/bug-orig/ted/ted-makecop-allocmem.orig` | no |
| originals | `bug_orig_record_ted_outmem_blitz2_init` | R5 | a1200 | done | V6 | 22.85 | 90 | `tests/bug-orig/ted/ted-outmem-blitz2-init.orig` | no |
| originals | `bug_orig_record_ted_outmem_blitz2_init_verreq` | R5 | a1200 | done | V6 | 22.89 | 90 | `tests/bug-orig/ted/ted-outmem-blitz2-init-verreq.orig` | no |
| originals | `bug_orig_record_ted_outmem_memstack_zero` | R5 | a1200 | done | V6 | 22.92 | 90 | `tests/bug-orig/ted/ted-outmem-memstack-zero.orig` | no |
| originals | `bug_orig_record_ted_outmem_startfile_freed` | R5 | a1200 | done | V6 | 22.82 | 90 | `tests/bug-orig/ted/ted-outmem-startfile-freed.orig` | no |
| originals | `bug_orig_record_ted_screenopen_cfail_a6` | R5 | a1200 | done | A80000008 | 22.27 | 90 | `tests/bug-orig/ted/ted-screenopen-cfail-a6.orig` | no |
| originals | `bug_orig_record_ted_tabstop_zero_divide` | R5 | a1200 | done | V5 | 24.84 | 90 | `tests/bug-orig/ted/ted-tabstop-zero-divide.orig` | no |
| originals | `bug_orig_record_ted_wb_exit_permit` | R5 | a1200 | done | V4 | 22.94 | 90 | `tests/bug-orig/ted/ted-wb-exit-permit.orig` | no |
| originals | `rwe_refbuild` | w0 | a1200 | done | A81000005 | 62.62 | 300 | the build fixture of the RWE references (`corpusrun cd`, `tests/corpus/runner/cd.c`; no declaration) | no |

## Sessions that end `halt` after a crash: 8

| preset | test | config | machine | end | crash | timed | limit | declared in | in migration.md |
|---|---|---|---|---|---|---|---|---|---|
| originals | `bug_orig_ciatrklib_load_no_libs__load_a6_originals` | s1 | a1200 | halt | V3 | 5.68 | 90 | `tests/bug-orig/rwe/ciatrklib-load-no-libs.test.toml` | yes |
| originals | `bug_orig_ciatrklib_waitevent_no_libs__wait_event_originals` | s1 | a1200 | halt | V3 | 5.82 | 90 | `tests/bug-orig/rwe/ciatrklib-waitevent-no-libs.test.toml` | yes |
| originals | `bug_orig_compiler_amigalib_a4a5__child_originals` | s1 | a1200 | halt | V3 | 6.65 | 90 | `tests/bug-orig/compiler/compiler-amigalib-a4a5.test.toml` | yes |
| originals | `bug_orig_compiler_fold_buffer_full__child_originals` | s1 | a1200 | halt | V3 | 6.72 | 90 | `tests/bug-orig/compiler/compiler-fold-buffer-full.test.toml` | yes |
| originals | `bug_orig_freqlib_node_allocfail__node_fails_originals` | s0 | a1200 | halt | V3 | 8.74 | 90 | `tests/bug-orig/libs/freqlib-node-allocfail.test.toml` | no |
| originals | `bug_orig_freqlib_node_allocfail__node_fails_originals` | s1 | a1200 | halt | V3 | 8.75 | 90 | `tests/bug-orig/libs/freqlib-node-allocfail.test.toml` | no |
| originals | `bug_orig_rifxlib_zoomxy_no_init__no_init_originals` | s1 | a1200 | halt | V11 | 8.78 | 90 | `tests/bug-orig/rwe/rifxlib-zoomxy-no-init.test.toml` | no |
| originals | `bug_orig_rimisclib_openfontprefs_alloc_unchecked__alloc_fails_originals` | s1 | a1200 | halt | V4 | 28.00 | 90 | `tests/bug-orig/rwe/rimisclib-openfontprefs-alloc-unchecked.test.toml` | no |

## Sessions that end `timeout` after a crash: 122

| preset | test | config | machine | end | crash | timed | limit | declared in | in migration.md |
|---|---|---|---|---|---|---|---|---|---|
| all | `blitz2_expr_tsr_div0_trap__byte` | s0 | a1200 | timeout | V5 | 12.81 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| all | `blitz2_expr_tsr_div0_trap__float` | s0 | a1200 | timeout | V5 | 12.92 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| all | `blitz2_expr_tsr_div0_trap__mod_byte` | s0 | a1200 | timeout | V5 | 12.84 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| all | `blitz2_expr_tsr_div0_trap__mod_quick` | s0 | a1200 | timeout | V5 | 12.85 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| all | `blitz2_expr_tsr_div0_trap__mod_wide` | s0 | a1200 | timeout | V5 | 12.85 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| all | `blitz2_expr_tsr_div0_trap__mod_word` | s0 | a1200 | timeout | V5 | 12.78 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| all | `blitz2_expr_tsr_div0_trap__whole_quotient_float` | s0 | a1200 | timeout | V5 | 12.88 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| all | `blitz2_expr_tsr_div0_trap__word` | s0 | a1200 | timeout | V5 | 12.82 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| all | `blitz2_expr_tsr_div0_trap__word_print` | s0 | a1200 | timeout | V5 | 13.37 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| originals | `blitz2_expr_tsr_div0_trap__byte_originals` | s0 | a1200 | timeout | V5 | 11.56 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| originals | `blitz2_expr_tsr_div0_trap__float_originals` | s0 | a1200 | timeout | V5 | 12.60 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| originals | `blitz2_expr_tsr_div0_trap__mod_byte_originals` | s0 | a1200 | timeout | V5 | 12.65 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| originals | `blitz2_expr_tsr_div0_trap__mod_quick_originals` | s0 | a1200 | timeout | V5 | 11.59 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| originals | `blitz2_expr_tsr_div0_trap__mod_wide_originals` | s0 | a1200 | timeout | V5 | 11.47 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| originals | `blitz2_expr_tsr_div0_trap__mod_word_originals` | s0 | a1200 | timeout | V5 | 11.62 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| originals | `blitz2_expr_tsr_div0_trap__whole_quotient_float_originals` | s0 | a1200 | timeout | V5 | 11.48 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| originals | `blitz2_expr_tsr_div0_trap__word_originals` | s0 | a1200 | timeout | V5 | 11.69 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| originals | `blitz2_expr_tsr_div0_trap__word_print_originals` | s0 | a1200 | timeout | V5 | 11.51 | 90 | `tests/blitz2/expr-tsr-div0-trap.test.toml` | yes |
| originals | `blitz2_expr_tsr_mod__fractions_originals` | s0 | a1200 | timeout | V5 | 12.71 | 90 | `tests/blitz2/expr-tsr-mod.test.toml` | no |
| originals | `blitz2_proc_string_endfunction__front_originals` | s0 | a1200 | timeout | A81000005 | 11.67 | 90 | `tests/blitz2/proc-string-endfunction.test.toml` | yes |
| originals | `bug_orig_2dlib_polyf_vertical_cut__vertical_cut_originals` | s0 | a1200 | timeout | V5 | 12.82 | 90 | `tests/bug-orig/libs/2dlib-polyf-vertical-cut.test.toml` | yes |
| originals | `bug_orig_2dlib_polyf_vertical_cut__vertical_cut_originals` | s1 | a1200 | timeout | V5 | 12.76 | 90 | `tests/bug-orig/libs/2dlib-polyf-vertical-cut.test.toml` | yes |
| originals | `bug_orig_animlib_freeanim_after_free__free_after_free_originals` | s0 | a1200 | timeout | A80000020 | 11.61 | 90 | `tests/bug-orig/libs/animlib-freeanim-after-free.test.toml` | yes |
| originals | `bug_orig_animlib_freeanim_after_free__free_after_free_originals` | s1 | a1200 | timeout | A80000020 | 11.78 | 90 | `tests/bug-orig/libs/animlib-freeanim-after-free.test.toml` | yes |
| originals | `bug_orig_blitzcoplib_maxslice_zero__no_slices_originals` | s1 | a1200 | timeout | V11 | 11.30 | 90 | `tests/bug-orig/libs/blitzcoplib-maxslice-zero.test.toml` | yes |
| originals | `bug_orig_blitzoslib_addbox_string_narrow__string_narrow_originals` | s0 | a1200 | timeout | V11 | 12.60 | 90 | `tests/bug-orig/libs/blitzoslib-addbox-string-narrow.test.toml` | no |
| originals | `bug_orig_ciatrklib_setciaint_icr_bit__cia_event_originals` | s1 | a500 | timeout | V3 | 12.41 | 90 | `tests/bug-orig/rwe/ciatrklib-setciaint-icr-bit.test.toml` | yes |
| originals | `bug_orig_ciatrklib_v36_calls__load_module_originals` | s3 | a500 | timeout | V3 | 11.53 | 30 | `tests/bug-orig/rwe/ciatrklib-v36-calls.test.toml` | yes |
| originals | `bug_orig_ciatrklib_v36_calls__load_module_originals` | s4 | a500-204 | timeout | V3 | 11.45 | 30 | `tests/bug-orig/rwe/ciatrklib-v36-calls.test.toml` | yes |
| originals | `bug_orig_compiler_constdiv_byte__constdiv_byte_originals` | s0 | a1200 | timeout | V5 | 31.82 | 30 | `tests/bug-orig/compiler/compiler-constdiv-byte.test.toml` | yes |
| originals | `bug_orig_compiler_constdiv_float__constdiv_float_originals` | s0 | a1200 | timeout | V5 | 31.76 | 30 | `tests/bug-orig/compiler/compiler-constdiv-float.test.toml` | yes |
| originals | `bug_orig_compiler_constdiv_mod_word__constdiv_mod_word_originals` | s0 | a1200 | timeout | V5 | 31.85 | 30 | `tests/bug-orig/compiler/compiler-constdiv-mod-word.test.toml` | yes |
| originals | `bug_orig_compiler_constdiv_word__constdiv_word_originals` | s0 | a1200 | timeout | V5 | 31.71 | 30 | `tests/bug-orig/compiler/compiler-constdiv-word.test.toml` | yes |
| originals | `bug_orig_compiler_constmod_quick_fraction__constmod_quick_fraction_originals` | s1 | a1200 | timeout | V5 | 31.78 | 30 | `tests/bug-orig/compiler/compiler-constmod-quick-fraction.test.toml` | yes |
| originals | `bug_orig_compiler_incbin_odd_end__child_originals` | s0 | a1200 | timeout | V3 | 12.65 | 90 | `tests/bug-orig/compiler/compiler-incbin-odd-end.test.toml` | yes |
| originals | `bug_orig_compiler_incdir_overflow__incdir_overflow_originals` | s0 | a1200 | timeout | V6 | 31.74 | 30 | `tests/bug-orig/compiler/compiler-incdir-overflow.test.toml` | yes |
| originals | `bug_orig_compiler_macro_textlen_max__longest_text_originals` | s1 | a1200 | timeout | A81000005 | 31.85 | 30 | `tests/bug-orig/compiler/compiler-macro-textlen-max.test.toml` | yes |
| originals | `bug_orig_compiler_macro_textlen_word__textlen_word_originals` | s1 | a1200 | timeout | A81000005 | 31.82 | 30 | `tests/bug-orig/compiler/compiler-macro-textlen-word.test.toml` | yes |
| originals | `bug_orig_compiler_macrobuff_freemem_large__macrobuf_freemem_large_originals` | s1 | a1200 | timeout | A81000005 | 31.76 | 30 | `tests/bug-orig/compiler/compiler-macrobuff-freemem-large.test.toml` | yes |
| originals | `bug_orig_compiler_macrobuff_size__macro_buffer_originals` | s1 | a1200 | timeout | A81000005 | 41.86 | 40 | `tests/bug-orig/compiler/compiler-macrobuff-size.test.toml` | yes |
| originals | `bug_orig_compiler_maxs_libjsr__ends_normally_originals` | s0 | a1200 | timeout | V11 | 14.80 | 90 | `tests/bug-orig/compiler/compiler-maxs-libjsr.test.toml` | no |
| originals | `bug_orig_compiler_mod_quick_below_one__mod_quick_below_one_originals` | s0 | a1200 | timeout | V5 | 12.81 | 90 | `tests/bug-orig/compiler/compiler-mod-quick-below-one.test.toml` | yes |
| originals | `bug_orig_compiler_mod_quick_below_one__mod_quick_below_one_zero_originals` | s0 | a1200 | timeout | V5 | 12.80 | 90 | `tests/bug-orig/compiler/compiler-mod-quick-below-one.test.toml` | yes |
| originals | `bug_orig_compiler_operand_beyond_d7_const__const7_originals` | s0 | a1200 | timeout | V4 | 31.79 | 30 | `tests/bug-orig/compiler/compiler-operand-beyond-d7-const.test.toml` | yes |
| originals | `bug_orig_compiler_operand_beyond_d7_word__word7_originals` | s1 | a1200 | timeout | V4 | 12.80 | 90 | `tests/bug-orig/compiler/compiler-operand-beyond-d7-word.test.toml` | yes |
| originals | `bug_orig_compiler_procend_kind_stateret__stateret_in_function_originals` | s0 | a1200 | timeout | V3 | 31.84 | 30 | `tests/bug-orig/compiler/compiler-procend-kind-stateret.test.toml` | yes |
| originals | `bug_orig_compiler_resmacs_textlen_max__macro_text_max_originals` | s1 | a1200 | timeout | A81000005 | 61.66 | 60 | `tests/bug-orig/compiler/compiler-resmacs-textlen-max.test.toml` | yes |
| originals | `bug_orig_compiler_resmacs_textlen_sign__macro_text_sign_originals` | s1 | a1200 | timeout | A81000005 | 61.67 | 60 | `tests/bug-orig/compiler/compiler-resmacs-textlen-sign.test.toml` | yes |
| originals | `bug_orig_compiler_stradd_arg7__string_addition_depth_originals` | s1 | a1200 | timeout | A80000020 | 11.76 | 90 | `tests/bug-orig/compiler/compiler-stradd-arg7.test.toml` | no |
| originals | `bug_orig_compiler_usepath_overflow__usepath_long_originals` | s0 | a1200 | timeout | A80000008 | 31.76 | 30 | `tests/bug-orig/compiler/compiler-usepath-overflow.test.toml` | yes |
| originals | `bug_orig_freqlib_64_lines__tall_screen_originals` | s0 | a1200 | timeout | V4 | 16.32 | 90 | `tests/bug-orig/libs/freqlib-64-lines.test.toml` | yes |
| originals | `bug_orig_freqlib_64_lines__tall_screen_originals` | s1 | a1200 | timeout | V11 | 14.59 | 90 | `tests/bug-orig/libs/freqlib-64-lines.test.toml` | yes |
| originals | `bug_orig_gtlib_freegadget_current__free_last_gadget_originals` | s0 | a1200 | timeout | A81000005 | 12.89 | 90 | `tests/bug-orig/libs/gtlib-freegadget-current.test.toml` | yes |
| originals | `bug_orig_iffmakelib_saveshape_depth_zero__depth_zero_originals` | s0 | a1200 | timeout | A80000008 | 11.85 | 90 | `tests/bug-orig/libs/iffmakelib-saveshape-depth-zero.test.toml` | yes |
| originals | `bug_orig_iffmakelib_saveshape_depth_zero__depth_zero_originals` | s1 | a1200 | timeout | A80000008 | 12.05 | 90 | `tests/bug-orig/libs/iffmakelib-saveshape-depth-zero.test.toml` | yes |
| originals | `bug_orig_multi_68010_vbr__moved_vbr_originals` | s0 | a500-68010 | timeout | A00000020 | 14.64 | 90 | `tests/bug-orig/libs/multi-68010-vbr.test.toml` | yes |
| originals | `bug_orig_multi_68010_vbr__moved_vbr_originals` | s1 | a500-68010 | timeout | A00000020 | 14.62 | 90 | `tests/bug-orig/libs/multi-68010-vbr.test.toml` | yes |
| originals | `bug_orig_palettelib_paletterange_one_colour__one_colour_originals` | s0 | a1200 | timeout | V5 | 13.01 | 90 | `tests/bug-orig/libs/palettelib-paletterange-one-colour.test.toml` | yes |
| originals | `bug_orig_palettelib_paletterange_one_colour__one_colour_originals` | s1 | a1200 | timeout | V5 | 12.87 | 90 | `tests/bug-orig/libs/palettelib-paletterange-one-colour.test.toml` | yes |
| originals | `bug_orig_palettelib_stopcycle_cycon__cycle_stop_cycle_originals` | s0 | a1200 | timeout | V4 | 11.38 | 90 | `tests/bug-orig/libs/palettelib-stopcycle-cycon.test.toml` | no |
| originals | `bug_orig_palettelib_stopcycle_cycon__cycle_stop_cycle_originals` | s1 | a1200 | timeout | V4 | 12.58 | 90 | `tests/bug-orig/libs/palettelib-stopcycle-cycon.test.toml` | no |
| originals | `bug_orig_polylib_vertical_cut__vertical_cut_originals` | s0 | a1200 | timeout | V5 | 13.04 | 90 | `tests/bug-orig/libs/polylib-vertical-cut.test.toml` | yes |
| originals | `bug_orig_polylib_vertical_cut__vertical_cut_originals` | s1 | a1200 | timeout | V5 | 12.88 | 90 | `tests/bug-orig/libs/polylib-vertical-cut.test.toml` | yes |
| originals | `bug_orig_popupwinlib_allocvec_unchecked__allocvec_fails_originals` | s1 | a1200 | timeout | V11 | 12.87 | 90 | `tests/bug-orig/rwe/popupwinlib-allocvec-unchecked.test.toml` | yes |
| originals | `bug_orig_popupwinlib_v36_calls__start_and_init_originals` | s3 | a500 | timeout | V11 | 11.45 | 90 | `tests/bug-orig/rwe/popupwinlib-v36-calls.test.toml` | yes |
| originals | `bug_orig_popupwinlib_v36_menu__menu_window_originals` | s3 | a500 | timeout | V11 | 11.59 | 90 | `tests/bug-orig/rwe/popupwinlib-v36-menu.test.toml` | yes |
| originals | `bug_orig_riamosfunclib_v36_caches__v36_caches_originals` | s0 | a500 | timeout | V11 | 11.37 | 90 | `tests/bug-orig/rwe/riamosfunclib-v36-caches.test.toml` | yes |
| originals | `bug_orig_riamosfunclib_v36_doslist__v36_doslist_originals` | s0 | a500 | timeout | V4 | 11.30 | 90 | `tests/bug-orig/rwe/riamosfunclib-v36-doslist.test.toml` | yes |
| originals | `bug_orig_rianimlib_anim7_odd_data_offset_68000__odd_data_offset_originals` | s1 | a600 | timeout | V3 | 41.88 | 40 | `tests/bug-orig/rwe/rianimlib-anim7-odd-data-offset-68000.test.toml` | yes |
| originals | `bug_orig_rianimlib_chunk_odd_address_68000__odd_address_originals` | s1 | a600 | timeout | V3 | 11.47 | 90 | `tests/bug-orig/rwe/rianimlib-chunk-odd-address-68000.test.toml` | yes |
| originals | `bug_orig_rianimlib_nextframe_odd_offset_anim7_68000__odd_offset_originals` | s1 | a600 | timeout | A80000020 | 11.44 | 90 | `tests/bug-orig/rwe/rianimlib-nextframe-odd-offset-anim7-68000.test.toml` | yes |
| originals | `bug_orig_rianimlib_nextframe_odd_x_anim7_68000__odd_x_originals` | s1 | a600 | timeout | A80000020 | 11.57 | 90 | `tests/bug-orig/rwe/rianimlib-nextframe-odd-x-anim7-68000.test.toml` | yes |
| originals | `bug_orig_riapplib_finit_slot_offset__slot_one_left_originals` | s0 | a600 | timeout | V3 | 12.43 | 90 | `tests/bug-orig/rwe/riapplib-finit-slot-offset.test.toml` | yes |
| originals | `bug_orig_riapplib_v36_calls__kickstart_13_originals` | s0 | a500 | timeout | V11 | 11.18 | 90 | `tests/bug-orig/rwe/riapplib-v36-calls.test.toml` | yes |
| originals | `bug_orig_riarexxlib_v36_calls__own_port_originals` | s0 | a500 | timeout | V11 | 12.40 | 90 | `tests/bug-orig/rwe/riarexxlib-v36-calls.test.toml` | yes |
| originals | `bug_orig_riarexxlib_v36_calls__own_port_originals` | s1 | a500-204 | timeout | V3 | 12.48 | 90 | `tests/bug-orig/rwe/riarexxlib-v36-calls.test.toml` | yes |
| originals | `bug_orig_ribbmaplib_odd_chunk_length_68000__odd_length_chunk_68000_originals` | s0 | a600 | timeout | V3 | 11.29 | 90 | `tests/bug-orig/rwe/ribbmaplib-odd-chunk-length-68000.test.toml` | yes |
| originals | `bug_orig_ricompactdisclib_cdstatus_cdinfo_short__cdinfo_originals` | s1 | a1200 | timeout | V11 | 11.44 | 90 | `tests/bug-orig/rwe/ricompactdisclib-cdstatus-cdinfo-short.test.toml` | no |
| originals | `bug_orig_ricompactdisclib_playtrack_scsi_odd__play_scsi_originals` | s1 | a600 | timeout | V3 | 11.41 | 90 | `tests/bug-orig/rwe/ricompactdisclib-playtrack-scsi-odd.test.toml` | yes |
| originals | `bug_orig_ricompactdisclib_v36_calls__open_fails_originals` | s1 | a500 | timeout | V11 | 11.43 | 90 | `tests/bug-orig/rwe/ricompactdisclib-v36-calls.test.toml` | yes |
| originals | `bug_orig_ridisasmlib_odd_a3_address_error__odd_target_originals` | s1 | a500 | timeout | V3 | 11.36 | 90 | `tests/bug-orig/rwe/ridisasmlib-odd-a3-address-error.test.toml` | yes |
| originals | `bug_orig_ridisplaylib_cmove_absolute_addresses_68000__moves_on_68000_originals` | s1 | a600 | timeout | V3 | 11.39 | 90 | `tests/bug-orig/rwe/ridisplaylib-cmove-absolute-addresses-68000.test.toml` | yes |
| originals | `bug_orig_ridoslib_v36_calls__kickstart_1_3_originals` | s1 | a500 | timeout | V11 | 11.40 | 90 | `tests/bug-orig/rwe/ridoslib-v36-calls.test.toml` | yes |
| originals | `bug_orig_rievallib_indirect_odd_long__odd_address_originals` | s1 | a600 | timeout | V3 | 11.43 | 90 | `tests/bug-orig/rwe/rievallib-indirect-odd-long.test.toml` | yes |
| originals | `bug_orig_rifastseriallib_divul_68000__init_on_68000_originals` | s1 | a600 | timeout | V4 | 11.41 | 90 | `tests/bug-orig/rwe/rifastseriallib-divul-68000.test.toml` | yes |
| originals | `bug_orig_rifastseriallib_serper_zero__serper_zero_originals` | s1 | a1200 | timeout | V5 | 14.51 | 90 | `tests/bug-orig/rwe/rifastseriallib-serper-zero.test.toml` | yes |
| originals | `bug_orig_rifnslib_print_no_bitmap_crash__no_output_originals` | s1 | a1200 | timeout | V6 | 12.71 | 90 | `tests/bug-orig/rwe/rifnslib-print-no-bitmap-crash.test.toml` | yes |
| originals | `bug_orig_rifxlib_depth_zero_derez__depth_zero_originals` | s1 | a1200 | timeout | V6 | 11.75 | 90 | `tests/bug-orig/rwe/rifxlib-depth-zero-derez.test.toml` | no |
| originals | `bug_orig_rilesdebuglib_findvolume_value__volumes_originals` | s2 | a500 | timeout | V4 | 11.46 | 90 | `tests/bug-orig/rwe/rilesdebuglib-findvolume-value.test.toml` | yes |
| originals | `bug_orig_rilesdebuglib_gethexadr_odd__odd_address_originals` | s1 | a500 | timeout | V3 | 11.41 | 90 | `tests/bug-orig/rwe/rilesdebuglib-gethexadr-odd.test.toml` | yes |
| originals | `bug_orig_rilesdebuglib_v36_calls__find_volume_originals` | s3 | a500 | timeout | V4 | 11.43 | 90 | `tests/bug-orig/rwe/rilesdebuglib-v36-calls.test.toml` | yes |
| originals | `bug_orig_rimapshapeslib_kick13_allocvec__kickstart_13_originals` | s0 | a500 | timeout | V11 | 11.21 | 90 | `tests/bug-orig/rwe/rimapshapeslib-kick13-allocvec.test.toml` | yes |
| originals | `bug_orig_rimisclib_v36_ezrequest__kickstart_13_originals` | s0 | a500 | timeout | V4 | 11.27 | 90 | `tests/bug-orig/rwe/rimisclib-v36-ezrequest.test.toml` | yes |
| originals | `bug_orig_rimisclib_v36_progpath__kickstart_13_originals` | s0 | a500 | timeout | V4 | 12.34 | 90 | `tests/bug-orig/rwe/rimisclib-v36-progpath.test.toml` | yes |
| originals | `bug_orig_ripacklib_unpackiff_zero_planes__no_planes_originals` | s1 | a1200 | timeout | V11 | 12.89 | 90 | `tests/bug-orig/rwe/ripacklib-unpackiff-zero-planes.test.toml` | yes |
| originals | `bug_orig_rishapeslib_cludgeshapes_size0__size0_originals` | s1 | a1200 | timeout | A80000020 | 11.80 | 90 | `tests/bug-orig/rwe/rishapeslib-cludgeshapes-size0.test.toml` | no |
| originals | `bug_orig_rishapeslib_lecludgeshapes_odd_cmap_68000__odd_cmap_originals` | s1 | a600 | timeout | V3 | 12.64 | 90 | `tests/bug-orig/rwe/rishapeslib-lecludgeshapes-odd-cmap-68000.test.toml` | yes |
| originals | `bug_orig_risortlib_priority_odd_read__odd_read_originals` | s1 | a600 | timeout | V3 | 11.56 | 90 | `tests/bug-orig/rwe/risortlib-priority-odd-read.test.toml` | yes |
| originals | `bug_orig_risoundlib2_v36_calls__start_and_open_originals` | s1 | a500 | timeout | V11 | 11.36 | 90 | `tests/bug-orig/rwe/risoundlib2-v36-calls.test.toml` | yes |
| originals | `bug_orig_ristonecrackerlib_v36_calls__stcload_v36_originals` | s3 | a500 | timeout | V4 | 11.56 | 90 | `tests/bug-orig/rwe/ristonecrackerlib-v36-calls.test.toml` | yes |
| originals | `bug_orig_ritooltypeslib_v36_calls__icons_originals` | s0 | a500 | timeout | V3 | 12.47 | 90 | `tests/bug-orig/rwe/ritooltypeslib-v36-calls.test.toml` | yes |
| originals | `bug_orig_ritrackdisklib_disk_bootprog__boot_block_originals` | s3 | a500 | timeout | V11 | 21.59 | 20 | `tests/bug-orig/rwe/ritrackdisklib-disk-bootprog.test.toml` | yes |
| originals | `bug_orig_ritrackdisklib_disk_flush__flush_originals` | s3 | a500 | timeout | V11 | 21.70 | 20 | `tests/bug-orig/rwe/ritrackdisklib-disk-flush.test.toml` | yes |
| originals | `bug_orig_ritrackdisklib_disk_formattrack__format_tracks_originals` | s3 | a500 | timeout | V11 | 21.67 | 20 | `tests/bug-orig/rwe/ritrackdisklib-disk-formattrack.test.toml` | yes |
| originals | `bug_orig_ritrackdisklib_disk_motor__motor_state_originals` | s3 | a500 | timeout | V11 | 21.58 | 20 | `tests/bug-orig/rwe/ritrackdisklib-disk-motor.test.toml` | yes |
| originals | `bug_orig_ritrackdisklib_disk_nonchip__non_chip_buffers_originals` | s3 | a500 | timeout | V11 | 21.59 | 20 | `tests/bug-orig/rwe/ritrackdisklib-disk-nonchip.test.toml` | yes |
| originals | `bug_orig_ritrackdisklib_disk_nonchip_nomem__no_chip_memory_originals` | s1 | a500 | timeout | V11 | 21.57 | 20 | `tests/bug-orig/rwe/ritrackdisklib-disk-nonchip-nomem.test.toml` | yes |
| originals | `bug_orig_ritrackdisklib_disk_writeboot_bootdata__bootdata_originals` | s3 | a500 | timeout | V11 | 21.56 | 20 | `tests/bug-orig/rwe/ritrackdisklib-disk-writeboot-bootdata.test.toml` | yes |
| originals | `bug_orig_ritrackdisklib_disk_writeboot_default__default_block_originals` | s3 | a500 | timeout | V11 | 21.66 | 20 | `tests/bug-orig/rwe/ritrackdisklib-disk-writeboot-default.test.toml` | yes |
| originals | `bug_orig_ritrackdisklib_v36_calls__runs_originals` | s1 | a500 | timeout | V11 | 11.37 | 90 | `tests/bug-orig/rwe/ritrackdisklib-v36-calls.test.toml` | yes |
| originals | `bug_orig_riwbspritelib_v39_calls__sprites_originals` | s0 | a500 | timeout | V4 | 12.41 | 30 | `tests/bug-orig/rwe/riwbspritelib-v39-calls.test.toml` | yes |
| originals | `bug_orig_riwbspritelib_v39_calls__sprites_originals` | s1 | a500-204 | timeout | V11 | 12.30 | 30 | `tests/bug-orig/rwe/riwbspritelib-v39-calls.test.toml` | yes |
| originals | `bug_orig_rundebuglib_setint_runtime_error__setint_error_originals` | s0 | a1200 | timeout | A80000020 | 12.85 | 90 | `tests/bug-orig/libs/rundebuglib-setint-runtime-error.test.toml` | yes |
| originals | `bug_orig_rundebuglib_setint_runtime_error__setint_error_originals` | s1 | a1200 | timeout | A80000020 | 11.65 | 90 | `tests/bug-orig/libs/rundebuglib-setint-runtime-error.test.toml` | yes |
| originals | `bug_orig_screenslib_freescreen_gfxbase__second_screen_originals` | s0 | a1200 | timeout | V4 | 12.74 | 90 | `tests/bug-orig/libs/screenslib-freescreen-gfxbase.test.toml` | yes |
| originals | `bug_orig_screenslib_freescreen_gfxbase__second_screen_originals` | s1 | a1200 | timeout | V4 | 12.74 | 90 | `tests/bug-orig/libs/screenslib-freescreen-gfxbase.test.toml` | yes |
| originals | `bug_orig_screenslib_screentags_taglist_overflow__taglist_overflow_originals` | s0 | a1200 | timeout | V4 | 13.54 | 90 | `tests/bug-orig/libs/screenslib-screentags-taglist-overflow.test.toml` | yes |
| originals | `bug_orig_screenslib_screentags_taglist_overflow__taglist_overflow_originals` | s1 | a1200 | timeout | V4 | 13.83 | 90 | `tests/bug-orig/libs/screenslib-screentags-taglist-overflow.test.toml` | yes |
| originals | `bug_orig_shapetrixlib_rotate_plane_64k__rotate_plane_64k_originals` | s0 | a1200 | timeout | A81000005 | 12.76 | 90 | `tests/bug-orig/libs/shapetrixlib-rotate-plane-64k.test.toml` | yes |
| originals | `bug_orig_shapetrixlib_rotate_plane_64k__rotate_plane_64k_originals` | s1 | a1200 | timeout | A81000005 | 11.82 | 90 | `tests/bug-orig/libs/shapetrixlib-rotate-plane-64k.test.toml` | yes |
| originals | `bug_orig_wbstartuplib_clistring_overflow__long_argument_originals` | s0 | a1200 | timeout | V4 | 12.77 | 90 | `tests/bug-orig/libs/wbstartuplib-clistring-overflow.test.toml` | yes |
| originals | `bug_orig_wbstartuplib_clistring_overflow__long_argument_originals` | s1 | a1200 | timeout | V4 | 12.73 | 90 | `tests/bug-orig/libs/wbstartuplib-clistring-overflow.test.toml` | yes |

## migration.md against the recording

Tests of migration.md without a crash record: `record_ted_outmem_in_blitz2_call`, `record_ted_screenopen2_ignored`, `record_ted_screenopen2_label_blitz2`, `ted_outmem_in_blitz2_call`. They are the group "recoverable alert, then waits": a recoverable alert is no crash without `end-on-alert` (decision 5, task 5.4).

Recorded, not in migration.md (22): `blitz2_expr_tsr_mod__fractions`, `blitzoslib_addbox_string_narrow__string_narrow`, `compiler_maxs_libjsr__ends_normally`, `compiler_stradd_arg7__string_addition_depth`, `compiler_wb_exit_permit__wb_exit_permit`, `freqlib_node_allocfail__node_fails`, `palettelib_stopcycle_cycon__cycle_stop_cycle`, `record_ted_freeupa5_allocnull_dangling`, `record_ted_makecop_allocmem`, `record_ted_outmem_blitz2_init`, `record_ted_outmem_blitz2_init_verreq`, `record_ted_outmem_memstack_zero`, `record_ted_outmem_startfile_freed`, `record_ted_screenopen_cfail_a6`, `record_ted_tabstop_zero_divide`, `record_ted_wb_exit_permit`, `ricompactdisclib_cdstatus_cdinfo_short__cdinfo`, `rifxlib_depth_zero_derez__depth_zero`, `rifxlib_zoomxy_no_init__no_init`, `rimisclib_openfontprefs_alloc_unchecked__alloc_fails`, `rishapeslib_cludgeshapes_size0__size0`, `rwe_refbuild`.


## The migration (tasks 5.2, 5.3)

Every file changed by the migration is in the column "declared in" above
(a TED record by its `ID.orig`, whose `ID.drv` got the directive): the
`session` declarations `== timeout` and `== halt` of the crashing cells
became `== crash` (75 lines in 72 tomls), the alternative `halts` of
`compiler-fold-buffer-full` became `crashes`, the comments that said how
the session ends follow; the sessions that end `done` got the check off
(`compiler-wb-exit-permit.test.toml`, nine `ted/*.drv`, and `corpusrun cd`
for `rwe_refbuild`). The tests without a `session` declaration of their own
(`[ends]` with `abnormal = ["any"]`, which takes `crash`, or none) needed no
change.

The check after the switch (default `on`, commit of 5.2/5.3): the 261 tests
of the recorded crashes, both sides, with the TED records and the model
selftests: 263 of 264 passed; the one failure,
`bug_orig_record_ted_freeupa5_allocnull_dangling`, runs without the check
and observed `OK` against the recorded `TIMEOUT` once in four runs (the
other three passed): the original's dangling pointer, not the check. The
crash sessions took 607 slot-s instead of 2057 in the recording run (1450
saved). The 41 a500/a600 and `ritrackdisklib_disk_*` tests passed two more
times; `bug-orig` failed the same 19 of 26 tests as in the recording run.
