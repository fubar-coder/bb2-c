# perf-fastpaths task 5.3: hand-off for the acceptance

The commits since the last pushed commit a1f97aae8 (`git log
a1f97aae8..HEAD`), the change's and the others merged with them, with
their PREV_INTENDED lists and the targeted checks each needs after its
merge (D-010, D-026: targeted checks per merge, `all`, `bug-orig` and
`originals` with a clean rebuild once for the batch, by the coordinator).
The combined list for the batch acceptance is
`prev-intended/batch-a1f97aae8.txt`.

## The commits

"prev" names the list of the commit's own prev comparison (against the
base its author measured); "none" means no compared result changes.

| Commit | Subject | prev | Targeted checks |
|---|---|---|---|
| a13036740 | perf: the loops of task 1.2 on the unchanged code | none (bench executables are not compared) | `ctest -R 'perf_(bmath\|bq48\|bcmp)'` (preset perf) |
| b3575363f | openspec: tick task 1.2 | none | - |
| 8b4f23446 | openspec: the liveness check of task 1.1 | none | - |
| a4c2fb2ed | ted-ab: restore the c/0 line of 02-type | none | `ted_ab` (case 02-type) |
| f436aaaff | openspec: the condition-branch analysis (4.1) | none | - |
| a798970de | openspec: the answers on 1.1 and 4.1 | none | - |
| 1bc828ebc | blitz2: End Function of a string Function leaves the empty string (#1240) | its message (64 entries; `decisions/tasks/1240-endfunction-prev-intended.md`) | fix-scope; `blitz2_proc_string_endfunction*`, `ab3_proc_string_endfunction*`, the corpus t05_proc |
| dea69acbd | site: the fixed bug of #1240 | none | the site build (`site_*`) |
| 904eea788 | blitz2: a call's arguments right of a 48.16 operand (#1241) | its message (5 entries) | `blitz2_expr_pair_call*`, `ab3_expr_pair_call_ab3*`, `blitz2_expr_q48_paths*` |
| f44d11b3e | tests: the Float rule in expr-pair-call's comment | none | `blitz2_expr_pair_call*` |
| 3016a726a | openspec: the condition-branch requirement (4.3) | none | `openspec validate perf-fastpaths --strict` |
| b4ee13bb0 | tests: runerrs{} without a $4E41 literal | in the batch list (the six sources' compiles) | the twelve `blitz2_*` tests of the six sources, `ab3_bb2_equivalence_runerr` |
| 18e9a99c1 | tests: the condition tests of group 3 | none (new tests; their compiles by the older compiler are in the batch list) | `blitz2_cond_branch*`, `ab3_cond_branch*` |
| 8b12fb4cc | perf: the condition loops of task 4.4 | none | `ctest -R perf_bcmp` (preset perf) |
| 777cbe2d8 | perf: branch on a condition's comparison (4.5, 4.6) | `ON` (`prev-intended/4.5-condbranch.txt`: counts only) | `blitz2_cond_branch*`, `ab3_cond_branch*`, `blitz2_*`, `ab3_*`, the corpus, `ctest -R perf_bcmp` |
| 3c92a6e4c | perf: domodword's floor fix-up (3.1) | `prev-intended/3.1-wmod.txt` (111) | `libs_emulator` (modlib cases), `ctest -R perf_bmath` |
| 26b12f23c | perf: copstring's short path (3.2) | `prev-intended/3.2-copstring.txt` (455) | `libs_emulator`, `ctest -R 'perf_(bstr\|bproc\|bgfx)'` |
| c2d32a086 | perf: Cvi in assembler (3.3) | `prev-intended/3.3-cvi.txt` (56) | `libs_emulator` (stringfunclib's Cvi cases), `ctest -R perf_bstr` |
| e4031f24e | perf: the empty string assignment not copied (3.4) | `prev-intended/3.4-astring.txt` (77) | `libs_emulator`, `ctest -R 'perf_(bstr\|binput)'` |
| 9a26c084f | perf: compilerlib's entries without the save (2.1) | `prev-intended/2.1-nosave.txt` (580) | `libtest_compilerlib` (libs_tests), `blitz2_expr_tsr_qmul*`, `blitz2_expr_nosave*`, `ctest -R 'perf_(bmath\|bq48)'` |
| 30917c71c | perf: qmx/qmw paths for a whole factor (2.2) | `prev-intended/2.2-qmx-whole.txt` (580) | the same |
| 67fc2091c | perf: Mod by a constant power of two (2.3) | `prev-intended/2.3-modpow2.txt` (28) | `blitz2_expr_modpow2*`, `ab3_expr_modpow2_ab3*`, `blitz2_expr_constmod_*`, the `mod-*` matrix cells, `ab3_bb2_equivalence`, `bug_orig_modlib_word_min_mod` (REPRODUCED), `ctest -R perf_bmath` |
| 492a86409 | perf: qqmult's core (2.4) | `prev-intended/2.4-qqmult.txt` (583) | `libtest_compilerlib`, the qqmult host case (#1221), `blitz2_expr_nosave*`, `ctest -R 'perf_(bmath\|bq48)'` |
| 00f76d4f9 | perf: the quick Mod's lane without signs (2.5) | `prev-intended/2.5-qmod-lane.txt` (80) | `blitz2_expr_constmod_*`, the `mod-*` cells, `blitz2_expr_tsr_div0_trap*`, `ctest -R 'perf_(bmath\|bq48)'` |
| 6a833ea84 | openspec: the dropped q16mod steps (2.6) | none | - |
| 9911ed686 | docs: TODO entry of a library named but not called | none | - |
| 19d99d776 | docs: the fast paths (5.1) | none (comments and documents) | the build's doc checks (`ctest --preset host`) |
| 8c19046ae | tests/perf: bcmp.until (5.2) | `prev-intended/5.2-until.txt` | `ctest -R perf_bcmp` (preset perf) |
| f0d6e5c06 | openspec: the cost table, budgets (5.2) | none | `ctest -R 'perf_(bcmp\|bq48\|bstr)'` (preset perf) |
| this commit | openspec: this report and the batch list (5.3) | none | - |

`ctest --preset host` belongs to every commit. Every step list of groups
1 and 2 was measured against its own base: group 1 (2.1-2.5) on its
branch from 904eea788, without groups 2 and 3; group 2 (3.1-3.4) on bases
before group 3 (b3575363f, d8030aa79, e49562c16, f24a93418). They are no
lists for main's order; the batch list below is.

## The batch list

`prev-intended/batch-a1f97aae8.txt` (one line, `;`-separated, sorted):
the results of HEAD that differ from those of a1f97aae8, 1456 entries:

| Comparison | Entries |
|---|---|
| library files (`prev_results`): `blitz2/acidlibs`, modlib, stringfunclib, strings1lib, strings2lib (and their 20 variants), compilerlib | 26 |
| `corpus_cd_prev`, `corpus_cd_ab3_prev` (CD sources) | 237 + 237 |
| `corpus`, `corpus_runerr`, `corpus_req`, `corpus_serial`, `corpus_serial_runerr` | 73, 137, 3, 1, 1 |
| `ab3_*_prev` (tests/ab3/model) and `ab3_cli_prev` | 157 + 15 |
| `blitz2_*_prev` | 128 |
| `bug_orig_*_prev` | 205 |
| `regression_*_prev` | 25 |
| `corpus_exprmatrix_*_prev` | 94 |
| `site_examples_run`, `_compile`, `_compile_rwe_1999`, `_compile_rwe_1999_ahi`, `_run_rwe_1999`, `_run_rwe_1999_eval` | 38, 28, 27, 1, 8, 1 |
| `ted_ab` (`Cc-Pc`) | 14 |

How it was made: a prev build of a1f97aae8 with `PREV_INTENDED=ON`,
`ctest --preset all -V -R 'prev|^corpus|^site_examples_|^ted_ab$'` (829
tests, all passed); the entries of every test's `prev differs in:` line,
the library files from `prev_results`' `DIFFERS ... (intended)` lines,
and the CD sources of `corpus_cd_prev` and `corpus_cd_ab3_prev` from their
`DIFFERS` rows (their `prev differs in:` lines, over 4 KB, are cut in the
output of `ctest -V`; 237 rows each, as their summaries count). Left out:
the entries the tests with broken input print about themselves
(`compiler_selftest_*`, `corpus_cd_prev_check`,
`blitz2_selftest_model_{differs,intended,local_data_differs}_prev`,
`ab3_cli_prev_{differs,intended}`); `blitz2_selftest_model_local_data_prev`
is a real comparison and stays.

Every entry of the step lists (2.1-2.5, 3.1-3.4, and the lists of
1bc828ebc and 904eea788 in their messages; 894 entries together) is in
the batch list. The 562 entries in none of them are those of group 3 (its
step was run with `ON`) and of the two test commits b4ee13bb0 and
18e9a99c1 (compiled by a1f97aae8's compiler as well): 97 CD sources in
each mode, 56 corpus and 120 corpus_runerr sources, 3 corpus_req, 99
model and ab3_cli compiles, the site examples and 7 ted_ab cases. Group
3's own list is not separated from them: an entry that group 3 shares
with another step cannot be told apart in a run against a1f97aae8, and
the batch acceptance needs only the union.

## The check of the list

A prev build of a1f97aae8 with `-DPREV_INTENDED=` the list (HEAD f0d6e5c06),
`ctest --preset all -V -R 'prev|^corpus|^site_examples_|^ted_ab$'`: 829
tests, all passed; no stale entry (the STALE lines of the output are
those of the tests with broken input); `prev_results`: 794 library files,
26 differ, 0 not intended; `corpus_cd_prev` and `corpus_cd_ab3_prev`:
237 different, 237 intended each. For the coordinator: configure the prev
build with `-DBLITZ2_PREV=a1f97aae8 -DPREV_INTENDED="$(cat
openspec/changes/perf-fastpaths/prev-intended/batch-a1f97aae8.txt)"` (a
commit after f0d6e5c06 that changes a compared result adds its own
entries).
