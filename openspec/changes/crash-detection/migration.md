# The tests that wait because of a crash (starting list of the migration)

Source: the analysis of round test-runtime, 2026-12-05
(`~/.local/share/bb2-c-work/decisions/tasks/crash-detection-analysis.md`,
"The grouped list"), measured on main d21730f8e with Amiberry 8.5.0. Only
its groups with a crash or a recoverable alert are listed; each test with
the file that declares its end (`ID.test.toml`, or the recorded `ID.orig`
of a TED bug-orig test). 87 files; 78 of them declare `session == timeout`
or `halt` (or `TIMEOUT`/`HALT` in an `.orig`), the other 9 declare no
session end of their own (the general abnormal end, `[ends]`, or no
`session` assertion) and may need nothing.

This list is where the migration (tasks.md, group 5) starts, not what it
ends with: the recording run of task 5.1 gives the final list, and the
`originals`, `bug-orig` and `all` runs check it. A test of the groups
"recoverable alert" is migrated by opting it in with `end-on-alert = "any"` (proposal,
decision 5; task 5.4).

### all | ends by hang-check | snap | crash (untrapped exception): 9 sessions, 104 slot-s, 76 s saved with detection + 2 s

- `blitz2_expr_tsr_div0_trap__byte` (a1200, 12 s, vector 5) -> `tests/blitz2/expr-tsr-div0-trap.test.toml`
- `blitz2_expr_tsr_div0_trap__float` (a1200, 12 s, vector 5) -> `tests/blitz2/expr-tsr-div0-trap.test.toml`
- `blitz2_expr_tsr_div0_trap__mod_byte` (a1200, 12 s, vector 5) -> `tests/blitz2/expr-tsr-div0-trap.test.toml`
- `blitz2_expr_tsr_div0_trap__mod_quick` (a1200, 12 s, vector 5) -> `tests/blitz2/expr-tsr-div0-trap.test.toml`
- `blitz2_expr_tsr_div0_trap__mod_wide` (a1200, 11 s, vector 5) -> `tests/blitz2/expr-tsr-div0-trap.test.toml`
- `blitz2_expr_tsr_div0_trap__mod_word` (a1200, 11 s, vector 5) -> `tests/blitz2/expr-tsr-div0-trap.test.toml`
- `blitz2_expr_tsr_div0_trap__whole_quotient_float` (a1200, 12 s, vector 5) -> `tests/blitz2/expr-tsr-div0-trap.test.toml`
- `blitz2_expr_tsr_div0_trap__word` (a1200, 11 s, vector 5) -> `tests/blitz2/expr-tsr-div0-trap.test.toml`
- `blitz2_expr_tsr_div0_trap__word_print` (a1200, 11 s, vector 5) -> `tests/blitz2/expr-tsr-div0-trap.test.toml`

### originals | ends by halt | snap | crash (untrapped exception): 4 sessions, 23 slot-s, 10 s saved with detection + 2 s

- `ciatrklib_load_no_libs__load_a6` (a1200, 6 s, vector 3) -> `tests/bug-orig/rwe/ciatrklib-load-no-libs.test.toml`
- `ciatrklib_waitevent_no_libs__wait_event` (a1200, 6 s, vector 3) -> `tests/bug-orig/rwe/ciatrklib-waitevent-no-libs.test.toml`
- `compiler_amigalib_a4a5__child` (a1200, 6 s, vector 3) -> `tests/bug-orig/compiler/compiler-amigalib-a4a5.test.toml`
- `compiler_fold_buffer_full__child` (a1200, 6 s, vector 3) -> `tests/bug-orig/compiler/compiler-fold-buffer-full.test.toml`

### originals | ends by hang-check | snap | crash (dead-end alert only: vector 8/32+, exec alert): 12 sessions, 147 slot-s, 102 s saved with detection + 2 s

- `animlib_freeanim_after_free__free_after_free` (a1200 x2, 12 s, 80000020) -> `tests/bug-orig/libs/animlib-freeanim-after-free.test.toml`
- `blitz2_proc_string_endfunction__front` (a1200, 12 s, 81000005) -> `tests/blitz2/proc-string-endfunction.test.toml`
- `gtlib_freegadget_current__free_last_gadget` (a1200, 12 s, 81000005) -> `tests/bug-orig/libs/gtlib-freegadget-current.test.toml`
- `iffmakelib_saveshape_depth_zero__depth_zero` (a1200 x2, 12 s, 80000008) -> `tests/bug-orig/libs/iffmakelib-saveshape-depth-zero.test.toml`
- `multi_68010_vbr__moved_vbr` (a500-68010 x2, 14 s, 00000020) -> `tests/bug-orig/libs/multi-68010-vbr.test.toml`
- `rundebuglib_setint_runtime_error__setint_error` (a1200 x2, 11 s, 80000020) -> `tests/bug-orig/libs/rundebuglib-setint-runtime-error.test.toml`
- `shapetrixlib_rotate_plane_64k__rotate_plane_64k` (a1200 x2, 13 s, 81000005) -> `tests/bug-orig/libs/shapetrixlib-rotate-plane-64k.test.toml`

### originals | ends by hang-check | snap | crash (untrapped exception): 60 sessions, 744 slot-s, 516 s saved with detection + 2 s

- `2dlib_polyf_vertical_cut__vertical_cut` (a1200 x2, 19 s, vector 5) -> `tests/bug-orig/libs/2dlib-polyf-vertical-cut.test.toml`
- `blitz2_expr_tsr_div0_trap__mod_byte` (a1200, 12 s, vector 5) -> `tests/blitz2/expr-tsr-div0-trap.test.toml`
- `blitzcoplib_maxslice_zero__no_slices` (a1200, 14 s, vector 11) -> `tests/bug-orig/libs/blitzcoplib-maxslice-zero.test.toml`
- `ciatrklib_setciaint_icr_bit__cia_event` (a500, 12 s, vector 3) -> `tests/bug-orig/rwe/ciatrklib-setciaint-icr-bit.test.toml`
- `ciatrklib_v36_calls__load_module` (a500/a500-204 x2, 11 s, vector 3) -> `tests/bug-orig/rwe/ciatrklib-v36-calls.test.toml`
- `compiler_incbin_odd_end__child` (a1200, 12 s, vector 3) -> `tests/bug-orig/compiler/compiler-incbin-odd-end.test.toml`
- `compiler_mod_quick_below_one__mod_quick_below_one` (a1200, 12 s, vector 5) -> `tests/bug-orig/compiler/compiler-mod-quick-below-one.test.toml`
- `compiler_mod_quick_below_one__mod_quick_below_one_zero` (a1200, 12 s, vector 5) -> `tests/bug-orig/compiler/compiler-mod-quick-below-one.test.toml`
- `compiler_operand_beyond_d7_word__word7` (a1200, 12 s, vector 4) -> `tests/bug-orig/compiler/compiler-operand-beyond-d7-word.test.toml`
- `freqlib_64_lines__tall_screen` (a1200 x2, 16 s, vector 10) -> `tests/bug-orig/libs/freqlib-64-lines.test.toml`
- `palettelib_paletterange_one_colour__one_colour` (a1200 x2, 11 s, vector 5) -> `tests/bug-orig/libs/palettelib-paletterange-one-colour.test.toml`
- `polylib_vertical_cut__vertical_cut` (a1200 x2, 13 s, vector 5) -> `tests/bug-orig/libs/polylib-vertical-cut.test.toml`
- `popupwinlib_allocvec_unchecked__allocvec_fails` (a1200, 12 s, vector 11) -> `tests/bug-orig/rwe/popupwinlib-allocvec-unchecked.test.toml`
- `popupwinlib_v36_calls__start_and_init` (a500, 16 s, vector 11) -> `tests/bug-orig/rwe/popupwinlib-v36-calls.test.toml`
- `popupwinlib_v36_menu__menu_window` (a500, 16 s, vector 11) -> `tests/bug-orig/rwe/popupwinlib-v36-menu.test.toml`
- `riamosfunclib_v36_caches__v36_caches` (a500, 11 s, vector 11) -> `tests/bug-orig/rwe/riamosfunclib-v36-caches.test.toml`
- `riamosfunclib_v36_doslist__v36_doslist` (a500, 12 s, vector 4) -> `tests/bug-orig/rwe/riamosfunclib-v36-doslist.test.toml`
- `rianimlib_chunk_odd_address_68000__odd_address` (a600, 11 s, vector 3) -> `tests/bug-orig/rwe/rianimlib-chunk-odd-address-68000.test.toml`
- `rianimlib_nextframe_odd_offset_anim7_68000__odd_offset` (a600, 11 s, vector 4) -> `tests/bug-orig/rwe/rianimlib-nextframe-odd-offset-anim7-68000.test.toml`
- `rianimlib_nextframe_odd_x_anim7_68000__odd_x` (a600, 12 s, vector 4) -> `tests/bug-orig/rwe/rianimlib-nextframe-odd-x-anim7-68000.test.toml`
- `riapplib_finit_slot_offset__slot_one_left` (a600, 12 s, vector 3) -> `tests/bug-orig/rwe/riapplib-finit-slot-offset.test.toml`
- `riapplib_v36_calls__kickstart_13` (a500, 11 s, vector 11) -> `tests/bug-orig/rwe/riapplib-v36-calls.test.toml`
- `riarexxlib_v36_calls__own_port` (a500/a500-204 x2, 12 s, vector 11) -> `tests/bug-orig/rwe/riarexxlib-v36-calls.test.toml`
- `ribbmaplib_odd_chunk_length_68000__odd_length_chunk_68000` (a600, 14 s, vector 3) -> `tests/bug-orig/rwe/ribbmaplib-odd-chunk-length-68000.test.toml`
- `ricompactdisclib_playtrack_scsi_odd__play_scsi` (a600, 14 s, vector 3) -> `tests/bug-orig/rwe/ricompactdisclib-playtrack-scsi-odd.test.toml`
- `ricompactdisclib_v36_calls__open_fails` (a500, 11 s, vector 11) -> `tests/bug-orig/rwe/ricompactdisclib-v36-calls.test.toml`
- `ridisasmlib_odd_a3_address_error__odd_target` (a500, 12 s, vector 3) -> `tests/bug-orig/rwe/ridisasmlib-odd-a3-address-error.test.toml`
- `ridisplaylib_cmove_absolute_addresses_68000__moves_on_68000` (a600, 12 s, vector 3) -> `tests/bug-orig/rwe/ridisplaylib-cmove-absolute-addresses-68000.test.toml`
- `ridoslib_v36_calls__kickstart_1_3` (a500, 11 s, vector 11) -> `tests/bug-orig/rwe/ridoslib-v36-calls.test.toml`
- `rievallib_indirect_odd_long__odd_address` (a600, 11 s, vector 3) -> `tests/bug-orig/rwe/rievallib-indirect-odd-long.test.toml`
- `rifastseriallib_divul_68000__init_on_68000` (a600, 14 s, vector 4) -> `tests/bug-orig/rwe/rifastseriallib-divul-68000.test.toml`
- `rifastseriallib_serper_zero__serper_zero` (a1200, 15 s, vector 5) -> `tests/bug-orig/rwe/rifastseriallib-serper-zero.test.toml`
- `rifnslib_print_no_bitmap_crash__no_output` (a1200, 12 s, vector 6) -> `tests/bug-orig/rwe/rifnslib-print-no-bitmap-crash.test.toml`
- `rilesdebuglib_findvolume_value__volumes` (a500, 11 s, vector 4) -> `tests/bug-orig/rwe/rilesdebuglib-findvolume-value.test.toml`
- `rilesdebuglib_gethexadr_odd__odd_address` (a500, 11 s, vector 3) -> `tests/bug-orig/rwe/rilesdebuglib-gethexadr-odd.test.toml`
- `rilesdebuglib_v36_calls__find_volume` (a500, 11 s, vector 4) -> `tests/bug-orig/rwe/rilesdebuglib-v36-calls.test.toml`
- `rimapshapeslib_kick13_allocvec__kickstart_13` (a500, 11 s, vector 11) -> `tests/bug-orig/rwe/rimapshapeslib-kick13-allocvec.test.toml`
- `rimisclib_v36_ezrequest__kickstart_13` (a500, 16 s, vector 4) -> `tests/bug-orig/rwe/rimisclib-v36-ezrequest.test.toml`
- `rimisclib_v36_progpath__kickstart_13` (a500, 12 s, vector 4) -> `tests/bug-orig/rwe/rimisclib-v36-progpath.test.toml`
- `ripacklib_unpackiff_zero_planes__no_planes` (a1200, 11 s, vector 11) -> `tests/bug-orig/rwe/ripacklib-unpackiff-zero-planes.test.toml`
- `rishapeslib_lecludgeshapes_odd_cmap_68000__odd_cmap` (a600, 11 s, vector 3) -> `tests/bug-orig/rwe/rishapeslib-lecludgeshapes-odd-cmap-68000.test.toml`
- `risortlib_priority_odd_read__odd_read` (a600, 11 s, vector 3) -> `tests/bug-orig/rwe/risortlib-priority-odd-read.test.toml`
- `risoundlib2_v36_calls__start_and_open` (a500, 12 s, vector 11) -> `tests/bug-orig/rwe/risoundlib2-v36-calls.test.toml`
- `ristonecrackerlib_v36_calls__stcload_v36` (a500, 11 s, vector 4) -> `tests/bug-orig/rwe/ristonecrackerlib-v36-calls.test.toml`
- `ritooltypeslib_v36_calls__icons` (a500, 11 s, vector 3) -> `tests/bug-orig/rwe/ritooltypeslib-v36-calls.test.toml`
- `ritrackdisklib_v36_calls__runs` (a500, 12 s, vector 11) -> `tests/bug-orig/rwe/ritrackdisklib-v36-calls.test.toml`
- `riwbspritelib_v39_calls__sprites` (a500/a500-204 x2, 11 s, vector 11) -> `tests/bug-orig/rwe/riwbspritelib-v39-calls.test.toml`
- `screenslib_freescreen_gfxbase__second_screen` (a1200 x2, 12 s, vector 4) -> `tests/bug-orig/libs/screenslib-freescreen-gfxbase.test.toml`
- `screenslib_screentags_taglist_overflow__taglist_overflow` (a1200 x2, 12 s, vector 4) -> `tests/bug-orig/libs/screenslib-screentags-taglist-overflow.test.toml`
- `wbstartuplib_clistring_overflow__long_argument` (a1200 x2, 12 s, vector 4) -> `tests/bug-orig/libs/wbstartuplib-clistring-overflow.test.toml`

### originals | ends by limit | cold | crash (untrapped exception): 8 sessions, 493 slot-s, 432 s saved with detection + 2 s

- `ritrackdisklib_disk_bootprog__boot_block` (a500, 62 s, vector 11) -> `tests/bug-orig/rwe/ritrackdisklib-disk-bootprog.test.toml`
- `ritrackdisklib_disk_flush__flush` (a500, 62 s, vector 11) -> `tests/bug-orig/rwe/ritrackdisklib-disk-flush.test.toml`
- `ritrackdisklib_disk_formattrack__format_tracks` (a500, 62 s, vector 11) -> `tests/bug-orig/rwe/ritrackdisklib-disk-formattrack.test.toml`
- `ritrackdisklib_disk_motor__motor_state` (a500, 62 s, vector 11) -> `tests/bug-orig/rwe/ritrackdisklib-disk-motor.test.toml`
- `ritrackdisklib_disk_nonchip__non_chip_buffers` (a500, 62 s, vector 11) -> `tests/bug-orig/rwe/ritrackdisklib-disk-nonchip.test.toml`
- `ritrackdisklib_disk_nonchip_nomem__no_chip_memory` (a500, 62 s, vector 11) -> `tests/bug-orig/rwe/ritrackdisklib-disk-nonchip-nomem.test.toml`
- `ritrackdisklib_disk_writeboot_bootdata__bootdata` (a500, 62 s, vector 11) -> `tests/bug-orig/rwe/ritrackdisklib-disk-writeboot-bootdata.test.toml`
- `ritrackdisklib_disk_writeboot_default__default_block` (a500, 62 s, vector 11) -> `tests/bug-orig/rwe/ritrackdisklib-disk-writeboot-default.test.toml`

### originals | ends by limit | snap | crash (dead-end alert only: vector 8/32+, exec alert): 5 sessions, 169 slot-s, 154 s saved with detection + 2 s

- `compiler_macro_textlen_max__longest_text` (a1200, 32 s, 81000005) -> `tests/bug-orig/compiler/compiler-macro-textlen-max.test.toml`
- `compiler_macro_textlen_word__textlen_word` (a1200, 32 s, 81000005) -> `tests/bug-orig/compiler/compiler-macro-textlen-word.test.toml`
- `compiler_macrobuff_freemem_large__macrobuf_freemem_large` (a1200, 32 s, 81000005) -> `tests/bug-orig/compiler/compiler-macrobuff-freemem-large.test.toml`
- `compiler_macrobuff_size__macro_buffer` (a1200, 42 s, 81000005) -> `tests/bug-orig/compiler/compiler-macrobuff-size.test.toml`
- `compiler_usepath_overflow__usepath_long` (a1200, 32 s, 80000008) -> `tests/bug-orig/compiler/compiler-usepath-overflow.test.toml`

### originals | ends by limit | snap | crash (untrapped exception): 9 sessions, 296 slot-s, 268 s saved with detection + 2 s

- `compiler_constdiv_byte__constdiv_byte` (a1200, 32 s, vector 5) -> `tests/bug-orig/compiler/compiler-constdiv-byte.test.toml`
- `compiler_constdiv_float__constdiv_float` (a1200, 32 s, vector 5) -> `tests/bug-orig/compiler/compiler-constdiv-float.test.toml`
- `compiler_constdiv_mod_word__constdiv_mod_word` (a1200, 32 s, vector 5) -> `tests/bug-orig/compiler/compiler-constdiv-mod-word.test.toml`
- `compiler_constdiv_word__constdiv_word` (a1200, 32 s, vector 5) -> `tests/bug-orig/compiler/compiler-constdiv-word.test.toml`
- `compiler_constmod_quick_fraction__constmod_quick_fraction` (a1200, 32 s, vector 5) -> `tests/bug-orig/compiler/compiler-constmod-quick-fraction.test.toml`
- `compiler_incdir_overflow__incdir_overflow` (a1200, 32 s, vector 6) -> `tests/bug-orig/compiler/compiler-incdir-overflow.test.toml`
- `compiler_operand_beyond_d7_const__const7` (a1200, 32 s, vector 4) -> `tests/bug-orig/compiler/compiler-operand-beyond-d7-const.test.toml`
- `compiler_procend_kind_stateret__stateret_in_function` (a1200, 32 s, vector 3) -> `tests/bug-orig/compiler/compiler-procend-kind-stateret.test.toml`
- `rianimlib_anim7_odd_data_offset_68000__odd_data_offset` (a600, 42 s, vector 3) -> `tests/bug-orig/rwe/rianimlib-anim7-odd-data-offset-68000.test.toml`

### originals | ends by limit | snap | recoverable alert, then waits: 6 sessions, 490 slot-s, 435 s saved with detection + 2 s

- `compiler_resmacs_textlen_max__macro_text_max` (a1200, 62 s, 0100000F) -> `tests/bug-orig/compiler/compiler-resmacs-textlen-max.test.toml`
- `compiler_resmacs_textlen_sign__macro_text_sign` (a1200, 62 s, 0100000F) -> `tests/bug-orig/compiler/compiler-resmacs-textlen-sign.test.toml`
- `record_ted_outmem_in_blitz2_call` (a1200, 92 s, 0100000F) -> `tests/bug-orig/ted/ted-outmem-in-blitz2-call.orig`
- `record_ted_screenopen2_ignored` (a1200, 92 s, 0100000C) -> `tests/bug-orig/ted/ted-screenopen2-ignored.orig`
- `record_ted_screenopen2_label_blitz2` (a1200, 92 s, 0100000C) -> `tests/bug-orig/ted/ted-screenopen2-label-blitz2.orig`
- `ted_outmem_in_blitz2_call` (a1200, 92 s, 0100000F) -> `tests/bug-orig/ted/ted-outmem-in-blitz2-call.orig`
