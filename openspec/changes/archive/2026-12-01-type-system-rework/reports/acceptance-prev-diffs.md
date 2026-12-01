# Acceptance run: the 66 results that differ from 520ea3a5b and are named nowhere

The acceptance run of the change (HEAD d21ca50a5 against a prev build of
520ea3a5b, `PREV_INTENDED=ON`) left 66 entries that no list in
`prev-intended/`, no commit message and no changed test source explains.
This report names, for each of them, every commit of 520ea3a5b..HEAD that
changed the result, and judges the change.

Verdict: **no unintended change.** 63 entries change by six commits, each by
the mechanism its commit message describes; 3 entries are the fabricated
differences of selftests and no result at all. One observation (not a
defect) is at the end.

## Method

* blitz2, blitz2-ab3, ab3cli, deflibs, acidlibs and ted of 520ea3a5b and of
  the 44 commits of the range that change a source file below `programs/`,
  `shared/` or `libs/` (not tests, not documents) were built in a private
  clone outside the checkout. The build of 520ea3a5b is byte-identical to
  the acceptance run's `build/amiga/prev/blitz2/*`, the build of 2d489e8b8
  (the last such commit) to `build/amiga/blitz2/*`. 39 of the 45 builds
  differ in the compiler or the libraries (b0bc27b0c, 5a23d6012, a151076d3,
  965ec8ca1, 1483f0ead, 3d4dffb96 give the binaries of the commit before).
  `ted` is the same file in all 45.
* The sources were compiled by every one of the 39 builds in Amiberry and
  each executable compared with the one of the build before it:
  * corpus sources, the model drivers (runtime error checking off and on,
    with testlib; racing-stripe-wide with its include files) and the data
    sources of divzero-next-compile and expr-fold-full: `corpusrun pass`
    with `run=off` and 39 configurations, each `exe:` the one before
    (the trap blocks masked as in the tests);
  * the six ab3_cli cases: `tests/ab3/cli.cmake` with `COMPILE_ONLY` per
    build, compared by `results exe-same` and the compiler's output by cmp;
  * the three AB3 model tests: `corpusrun case --prev`, each build against
    the build before.
* The sizes at 520ea3a5b and at HEAD are those of the acceptance log
  (`prev.log`) for every entry of a model test (the log gives no sizes for
  the corpus and ab3_cli entries): the reproduction compiles what the tests
  compile.
* For each commit a sample of the changed executables was disassembled and
  compared (below).

## The commits and their mechanisms

| | commit | mechanism, as its message states it | confirmed in |
|---|---|---|---|
| A | cb94ca9ae compilerlib: the conversions of type-system-rework (task 4.3) | compilerlib is linked whole: "each such program grows by the 176 bytes of the new code" (q48sat, f2l, f2q) | every A entry grows by exactly 176 bytes |
| B | ccb170a4b blitz2: whole-number operations one step wider (4.1) | a whole operation "is computed in the narrowest whole type that holds the value ... a minus sign wider than its operand" | t143_colls: `neg.w d0`, type 2 -> `ext.l d0; neg.l d0`, type 3 (twice); t12_util: after `sub.w d1,d0` of two Bytes the type code passed on is 2, before 1 (read as Word and Byte; 2 bytes of the file) |
| C | 7f4bf51a5 blitz2: every Quick operation in 48.16, the conversion to a Quick saturated (4.2) | "every executable with a Quick operation or a conversion of a Long or Float to a Quick"; "One + or - of two 16.16 values at the top under a wanted Quick stays the 16.16 operation, with BVC around the saturation" | t21_val, t30_date, setint, incguard, serial_read, dotlabel-runerrs, racing-stripe-wide (77 times): `bvc.s; add.l d0,d0; subx.l d0,d0; bchg #31,d0` behind `add.l d1,d0`; t52_bank (`Poke.b Bank(0)+i,i*3`): the factor is the whole 3, no longer 3.0 as a Quick, the product a 48.16 one, the program grows by 1740 bytes (read as: compilerlib is now linked; not checked further) |
| D | 959c9c4c1 Mod: the floor Mod in modlib, compilerlib and the compiler's code (#1197, #1198) | "modlib.obj ..., blitz2/acidlibs, compilerlib.obj; the executables of every program with a Mod (modlib's code, compilerlib's q16mod/q48mod ...)" | t100_iff, expr-fold-full/child.bas: modlib's routines get the sign test (`beq.s; move.w d0,d2; eor.w d1,d2; bpl.s`) instead of `bge.s`; +20 bytes with modlib, +12 with compilerlib, +32 with both |
| E | b75b29694 blitz2: division and Mod by a run-time 0 raise the division trap (4.7) | "the compiled code tests the divisor first (tst.l / bne.s / divu.w, 6 bytes ...)"; compilerlib's 48.16 divisions "trap on a divisor 0 themselves", q48divq and q48divb merged | t130_blit, compilersignals, inc_longlong (16 times), opt-020-runerrs (3 times): `tst.l dN; bne.s; divu.w dN,dN` before the call; t04_arr: compilerlib's division loses its code for the divisor 0 (-60 bytes with compilerlib) |
| F | 4e085fd03 blitz2: the typing pass without rule P+, constants read by their classes (3.1, 3.2) | constants are read by their classes | compiler-expr-1179-refused, -1188-refused: `move.w #-1,d2; ext.l d2` -> `move.l #-1,d2` (same value, same size, 3 bytes of the file) |
| S | none | the difference is made by a selftest of the comparison, not by a compiler or library | see "Selftests" |

All six are changes of code generation or of a linked library that the
commit's topic is; none is a side effect in another area.

## The entries

Sizes in bytes of the executable before -> after the commit ("same size":
the bytes differ, the size does not).

| entry | commits that change it (in order) | mechanism | intended |
|---|---|---|---|
| `ab3_cli_prev:atoi` | none | S | yes (no change of a result) |
| `ab3_cli_prev:compilersignals` | b75b29694 (15472->15476) | E | yes |
| `ab3_cli_prev:incguard` | 7f4bf51a5 (10700->10712) | C | yes |
| `ab3_cli_prev:inc_longlong` | b75b29694 (20352->20448) | E | yes |
| `ab3_cli_prev:kick13` | 7f4bf51a5 (81156->82892), 959c9c4c1 (82892->82904), b75b29694 (82904->82844) | C+D+E | yes |
| `ab3_cli_prev:serial_read` | 7f4bf51a5 (42292->42300) | C | yes |
| `ab3_cli_prev:setint` | 7f4bf51a5 (11460->11468) | C | yes |
| `ab3_dotlabel_prev:dotlabel-runerrs` | 7f4bf51a5 (19092->19100) | C | yes |
| `ab3_label_ns_prev:label-ns-runerrs` | 7f4bf51a5 (19200->19208) | C | yes |
| `ab3_opt_020_prev:opt-020-runerrs` | b75b29694 (23452->23468) | E | yes |
| `blitz2_array_index_code_prev:array-index-code` | b75b29694 (16012->16048) | E | yes |
| `blitz2_array_index_code_prev:array-index-code-runerrs` | b75b29694 (21256->21292) | E | yes |
| `blitz2_divzero_next_compile_prev:divzero-next-compile/sum.bas` | 959c9c4c1 (8160->8180), b75b29694 (8180->8192) | D+E | yes |
| `blitz2_expr_arrays_prev:expr-arrays` | 7f4bf51a5 (21944->21952) | C | yes |
| `blitz2_expr_arrays_prev:expr-arrays-runerrs` | 7f4bf51a5 (31704->31712) | C | yes |
| `blitz2_expr_calls_prev:expr-calls` | cb94ca9ae (28012->28188), 7f4bf51a5 (28188->28252), 959c9c4c1 (28252->28264), b75b29694 (28264->28204) | A+C+D+E | yes |
| `blitz2_expr_calls_prev:expr-calls-runerrs` | cb94ca9ae (32736->32912), 7f4bf51a5 (32912->32968), 959c9c4c1 (32968->32980), b75b29694 (32980->32920) | A+C+D+E | yes |
| `blitz2_expr_fold_full_prev:expr-fold-full/child.bas` | 959c9c4c1 (11320->11340) | D | yes |
| `blitz2_expr_pairs_prev:expr-pairs` | cb94ca9ae (14452->14628), 959c9c4c1 (14628->14640), b75b29694 (14640->14580) | A+D+E | yes |
| `bug_orig_compiler_calcvar_listoff_prev:compiler-calcvar-listoff` | b75b29694 (13612->13620) | E | yes |
| `bug_orig_compiler_expr_1178_db_a_01_prev:compiler-expr-1178-db-a-01` | cb94ca9ae (14364->14540), 7f4bf51a5 (14540->14476), 959c9c4c1 (14476->14488), b75b29694 (14488->14428) | A+C+D+E | yes |
| `bug_orig_compiler_expr_1178_db_b_01_prev:compiler-expr-1178-db-b-01` | cb94ca9ae (14372->14548), 7f4bf51a5 (14548->14484), 959c9c4c1 (14484->14496), b75b29694 (14496->14436) | A+C+D+E | yes |
| `bug_orig_compiler_expr_1178_dw_a_01_prev:compiler-expr-1178-dw-a-01` | cb94ca9ae (14344->14520), 7f4bf51a5 (14520->14456), 959c9c4c1 (14456->14468), b75b29694 (14468->14408) | A+C+D+E | yes |
| `bug_orig_compiler_expr_1178_dw_b_01_prev:compiler-expr-1178-dw-b-01` | cb94ca9ae (14352->14528), 7f4bf51a5 (14528->14464), 959c9c4c1 (14464->14476), b75b29694 (14476->14416) | A+C+D+E | yes |
| `bug_orig_compiler_expr_1178_i2_i_u_01_prev:compiler-expr-1178-i2-i-u-01` | cb94ca9ae (14948->15124), 7f4bf51a5 (15124->15172), 959c9c4c1 (15172->15184), b75b29694 (15184->15096) | A+C+D+E | yes |
| `bug_orig_compiler_expr_1178_i2_j_u_01_prev:compiler-expr-1178-i2-j-u-01` | cb94ca9ae (14868->15044), 7f4bf51a5 (15044->15092), 959c9c4c1 (15092->15104), b75b29694 (15104->15016) | A+C+D+E | yes |
| `bug_orig_compiler_expr_1178_pw_a_01_prev:compiler-expr-1178-pw-a-01` | cb94ca9ae (14440->14616), 7f4bf51a5 (14616->14552), 959c9c4c1 (14552->14564), b75b29694 (14564->14504) | A+C+D+E | yes |
| `bug_orig_compiler_expr_1178_pw_b_01_prev:compiler-expr-1178-pw-b-01` | cb94ca9ae (14448->14624), 7f4bf51a5 (14624->14560), 959c9c4c1 (14560->14572), b75b29694 (14572->14512) | A+C+D+E | yes |
| `bug_orig_compiler_expr_1179_refused_prev:compiler-expr-1179-refused` | 4e085fd03 (same size) | F | yes |
| `bug_orig_compiler_expr_1188_refused_prev:compiler-expr-1188-refused` | 4e085fd03 (same size) | F | yes |
| `bug_orig_compiler_fold_mod_relocs_prev:compiler-fold-mod-relocs` | 959c9c4c1 (14332->14352), b75b29694 (14352->14360) | D+E | yes |
| `bug_orig_compiler_macro_call_blank_prev:compiler-macro-call-blank` | 959c9c4c1 (13400->13420), b75b29694 (13420->13428) | D+E | yes |
| `bug_orig_compiler_macro_last_token_colon_prev:compiler-macro-last-token-colon` | 959c9c4c1 (22072->22092), b75b29694 (22092->22096) | D+E | yes |
| `bug_orig_compiler_quick_compare_prev:compiler-quick-compare` | 7f4bf51a5 (23456->22980) | C | yes |
| `bug_orig_compiler_racing_stripe_wide_prev:compiler-racing-stripe-wide` | 7f4bf51a5 (13808->14780) | C | yes |
| `corpus_cd_prev_check_prev:BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2` | none | S | yes (no change of a result) |
| `corpus_cd_prev_check_prev:OTHER/SOURCE.BB2` | none | S | yes (no change of a result) |
| `corpus:t04_arr` | cb94ca9ae (12004->12180), 7f4bf51a5 (12180->12192), 959c9c4c1 (12192->12204), b75b29694 (12204->12144) | A+C+D+E | yes |
| `corpus:t100_iff` | 959c9c4c1 (55528->55548), b75b29694 (55548->55564) | D+E | yes |
| `corpus:t101_brexx` | 959c9c4c1 (22424->22444), b75b29694 (22444->22452) | D+E | yes |
| `corpus:t112_med` | 959c9c4c1 (31040->31060), b75b29694 (31060->31072) | D+E | yes |
| `corpus:t12_util` | ccb170a4b (same size) | B | yes |
| `corpus:t130_blit` | b75b29694 (35280->35284) | E | yes |
| `corpus:t131_bblit` | b75b29694 (35616->35624) | E | yes |
| `corpus:t132_qblit` | b75b29694 (35724->35736) | E | yes |
| `corpus:t133_stencil` | b75b29694 (33016->33024) | E | yes |
| `corpus:t134_blitzblit` | b75b29694 (38660->38664) | E | yes |
| `corpus:t140_shapes` | b75b29694 (48752->48760) | E | yes |
| `corpus:t141_shapetrix` | b75b29694 (37724->37736) | E | yes |
| `corpus:t142_sprites` | b75b29694 (39012->39020) | E | yes |
| `corpus:t143_colls` | ccb170a4b (33868->33872) | B | yes |
| `corpus:t150_scroll` | b75b29694 (26564->26576) | E | yes |
| `corpus:t155_clipblit` | b75b29694 (39524->39528) | E | yes |
| `corpus:t158_2dfuzz` | 959c9c4c1 (40424->40444), b75b29694 (40444->40456) | D+E | yes |
| `corpus:t159_polyfuzz` | 959c9c4c1 (42924->42944), b75b29694 (42944->42964) | D+E | yes |
| `corpus:t160_gameio` | b75b29694 (9876->9884) | E | yes |
| `corpus:t163_blitzcop` | b75b29694 (31876->31884) | E | yes |
| `corpus:t164_display` | 7f4bf51a5 (42916->44720), 959c9c4c1 (44720->44732), b75b29694 (44732->44676) | C+D+E | yes |
| `corpus:t21_val` | 7f4bf51a5 (25840->25880) | C | yes |
| `corpus:t30_date` | 7f4bf51a5 (16088->16108) | C | yes |
| `corpus:t52_bank` | 7f4bf51a5 (15348->17088), 959c9c4c1 (17088->17100), b75b29694 (17100->17040) | C+D+E | yes |
| `corpus:t53_fileran` | 7f4bf51a5 (14192->15972), 959c9c4c1 (15972->15984), b75b29694 (15984->15924) | C+D+E | yes |
| `corpus:t60_crunch` | cb94ca9ae (24788->24964), 7f4bf51a5 (same size), 959c9c4c1 (24964->24996), b75b29694 (24996->24952) | A+C+D+E | yes |
| `regression_compiler_constdiv_nonzero_prev:compiler-constdiv-nonzero` | 959c9c4c1 (13332->13352), b75b29694 (13352->13356) | D+E | yes |
| `ted_ab:29-cmp-t04_arr:Cc-Pc` | as corpus: cb94ca9ae (12004->12180), 7f4bf51a5 (12180->12192), 959c9c4c1 (12192->12204), b75b29694 (12204->12144) | A+C+D+E | yes |
| `ted_ab:29-cmp-t12_util:Cc-Pc` | as corpus: ccb170a4b (same size) | B | yes |

By mechanism: A 14 entries (always together with later ones), B 3, C 28,
D 29, E 46, F 2, S 3 (an entry with several commits counts for each).

The two `ted_ab` entries are the executables TED's compile step writes for
t04_arr and t12_util (`file work.t04_arr differs`); `ted` itself is
byte-identical in all builds, so they change with the compiler as the
corpus entries of the same sources do. They were not compiled through TED
again.

## Selftests (3 entries, no result changed)

* `ab3_cli_prev:atoi` is printed by `ab3_cli_prev_differs` and
  `ab3_cli_prev_intended` (tests/ab3/cli-prev-test.cmake): their "prev"
  blitz2-ab3 is deliberately another program (ab3cli), so that the one case
  atoi differs. In the real comparison (`ab3_cli_prev_1`, `_2`) atoi does
  not differ.
* `corpus_cd_prev_check_prev:BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2` and
  `corpus_cd_prev_check_prev:OTHER/SOURCE.BB2` are printed by
  `corpus_cd_prev_check` (tests/corpus/cd-prev-check.cmake, "no prev build
  needed"): tables made from this build's own compile with the first digit
  of the hash changed, resp. the row renamed to OTHER/SOURCE.BB2.

They belong to the class "the selftest tests differ on purpose" and should
be filtered with it.

## Unintended or unexplained

None.

## Observation (for the coordinator, no defect)

t130_blit's `k/5` compiles since b75b29694 to
`move.l #5,d4; tst.l d4; bne.s; divu.w d4,d4` before ldivlib's division:
the run-time test of the divisor 0 is also emitted for a literal divisor
that cannot be 0. The commit message reads "the compiled code tests the
divisor first ... except for a constant divisor whose register is not 0
(p5nonzero)"; p5nonzero is used on the typing pass's path only
(programs/blitz2/src/eval.c:7791), not in dodivl/dodivq. The code is
correct, 6 bytes and three instructions longer than needed per such
division. Whether that path should skip the test too is a question of
its own, not of this acceptance.

## Limits

* Commits that change no source file below `programs/`, `shared/` or
  `libs/` were not built (they cannot change these results; the six built
  commits without a changed binary confirm the filter on its edge).
* Only the 66 entries were bisected, not the 394 named ones.
* The working data (binaries of the 45 builds, the pass reports, the
  per-entry chains `summary-chains.txt`, the scripts) are local in
  `~/.local/share/bb2-c-work/acc66/`; the build trees and the run
  directories with the executables are removed.

## Task 8.1: the acceptance run (coordinator, 2026-11-30)

Main d21ca50a5, configured with `-DBLITZ2_PREV=520ea3a5b -DPREV_INTENDED=ON`,
`--target clean` and a full build:

* Build: no warnings.
* `ctest --preset all`: 2930 of 2931 passed; `libs_emulator` failed under
  the load of the run and passed on its own (1 of 1).
* `ctest --preset bug-orig`: 22 of 29 failed as open original bugs do
  (REPRODUCED); the 7 that pass are library tests the change does not touch
  (crunchlib, sortlib, debuglib, bundle_50).
* `ctest --preset originals`: 1666 of 1666 passed.
* The prev comparisons again with `-V` (`-R '_prev($|_)|prev_results|^ted_ab'`):
  673 of 673 passed; 460 results differ from 520ea3a5b. 394 are named in
  `prev-intended/*.txt` or in a commit message of 520ea3a5b..HEAD, are
  selftests of the comparison, or are tests whose sources changed since
  520ea3a5b; the other 66 are the table above.
* Host tests with `-DHOST_SANITIZE=ON` (separate build directory, the host
  preset's filter): 239 of 239 passed, no sanitizer report.

### The constant-divisor fix (5af706d85) and the run after it

The analysis of the 66 entries showed that b75b29694's exception (no divisor
test before the division routines for a constant divisor that is not 0) was
taken only on the typing pass's path; `operate` (the older path, e.g. the
`k/5` in t130_blit) and the mixed Long/Quick division always tested.
5af706d85 applies the exception there too (`divconst`, `p5bin` ETY_MIXED);
`c/0` beside a variable still traps. Its 163 changed results are listed in
`prev-intended/divconst.txt`.

Main 5af706d85, configured with `-DBLITZ2_PREV=8a6e3b5d0
-DPREV_INTENDED="$(cat prev-intended/divconst.txt)"`, `--clean-first`:

* Build: no warnings.
* `ctest --preset all`: 2938 of 2938 passed; nothing the list names is
  stale, nothing outside it differs.
* `ctest --preset bug-orig`: 22 of 29 failed as open original bugs do, the
  same 22 as before.
* `ctest --preset originals`: 1671 of 1672 passed;
  `bug_orig_utillib_taskname_a6__a6_kept_originals` timed out under the
  load of the run and passed on its own (2 of 2 with its setup).
* Host tests (the agent, in its worktree): 239 of 239 passed.

### The batch after review 1 and review 2 (f56d769b4 to e6b66502f)

Main 7a5a5c50e (the Float-to-Quick cut, the `^` cells, options A, E, C and
F, the division by a run-time 0 and the Quick packages P1, P4, P3+P2,
P5a+P5b), configured with `-DBLITZ2_PREV=bb19bc34a` and the union of the
lists f2q-trunc, perf-a-cmpconst, perf-c-neg, perf-e-wordmod,
perf-f-qutofl, div0-values, p1-chain-wrap, p4-pow2, p3-p2-qmul and
p5-sum-compare (905 distinct entries; q10-way1 is empty), `--clean-first`:

* Build: no warnings.
* `ctest --preset all`: 2992 of 2996 passed.
  * `corpus_exprmatrix_df_i_base_01_prev`, `corpus_exprmatrix_df_j_base_01_prev`
    and `bug_orig_compiler_expr_1189_df_j_01_prev` differ from the prev
    build and are in no list. The cause is option F (0e3c041dc), found
    with prev builds of 4bbd9f3e4, 216ff4cb2, 92ea45bf1 and 0e3c041dc.
    The new qutofl is 40 bytes longer (floatquicklib.obj 288 -> 328
    bytes), and so are these executables (the result line's number is the
    executable's size). All 162 checks give the same values with both
    routines (`test.res` byte identical). F's list was made before the
    three tests of 4bbd9f3e4 existed; e6b66502f adds them. With it, the
    three pass.
  * `ab3_cli_prev_1`: `ab3_cli_prev:atoi` is stale. The lists of A, C, E
    and F name it, but its executable is the same at bb19bc34a,
    4bbd9f3e4 and the batch's end. It is left in the lists: it is
    harmless, and which commit's run produced it was not traced.
* `ctest --preset bug-orig`: 22 of 29 failed as open original bugs do, the
  same 22 as before.
* `ctest --preset originals`: 1702 of 1703 passed;
  `bug_orig_compiler_reloc32_one_block__reloc_block_originals` timed out
  under the load of the run and passed on its own (2 of 2 with its setup).
* Host tests with `-DHOST_SANITIZE=ON` (separate build directory,
  `ctest --test-dir BUILD/host`): 295 of 295 passed, no sanitizer report.
* After the run, the site texts for the division by 0 and the Quick chain
  (4727acdb4, 8e0082c08) and their two new examples (d0db2d76f):
  `site_examples_*` passes against a prev build of 7a5a5c50e (the batch's
  compiler, without the new examples). Against bb19bc34a the division
  example stops at the "Software Failure" requester of that compiler and
  the prev session times out (the two examples are in the lists of P1 and
  the division by 0, c1ffb1fef).
* t01_int's `c/0` is back (283ab8214): `corpus`, `corpus_originals`,
  `corpus_runerr`, `corpus_runerr_originals` and the unjudged checks pass;
  `ctest --preset host` 239 of 239.
