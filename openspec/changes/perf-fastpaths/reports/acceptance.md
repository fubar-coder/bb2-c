# perf-fastpaths task 5.3: hand-off for the acceptance

The commits since the last pushed commit 1a955fe7d (`git log
1a955fe7d..HEAD`), the change's and the others merged with them, with
their PREV_INTENDED lists and the targeted checks each needs after its
merge (D-010, D-026: targeted checks per merge, `all`, `bug-orig` and
`originals` with a clean rebuild once for the batch, by the coordinator).
The combined list for the batch acceptance is
`prev-intended/batch-1a955fe7d.txt`.

## The commits

"prev" names the list of the commit's own prev comparison (against the
base its author measured); "none" means no compared result changes.

| Commit | Subject | prev | Targeted checks |
|---|---|---|---|
| b786571a1 | perf: the loops of task 1.2 on the unchanged code | none (bench executables are not compared) | `ctest -R 'perf_(bmath\|bq48\|bcmp)'` (preset perf) |
| 4894dcf32 | openspec: tick task 1.2 | none | - |
| 262c91754 | openspec: the liveness check of task 1.1 | none | - |
| 2a337549b | ted-ab: restore the c/0 line of 02-type | none | `ted_ab` (case 02-type) |
| 8017b5f3c | openspec: the condition-branch analysis (4.1) | none | - |
| cbe87df9e | openspec: the answers on 1.1 and 4.1 | none | - |
| e4aad437b | blitz2: End Function of a string Function leaves the empty string (#1240) | its message (64 entries; `decisions/tasks/1240-endfunction-prev-intended.md`) | fix-scope; `blitz2_proc_string_endfunction*`, `ab3_proc_string_endfunction*`, the corpus t05_proc |
| 2624a6cce | site: the fixed bug of #1240 | none | the site build (`site_*`) |
| ca7f532f9 | blitz2: a call's arguments right of a 48.16 operand (#1241) | its message (5 entries) | `blitz2_expr_pair_call*`, `ab3_expr_pair_call_ab3*`, `blitz2_expr_q48_paths*` |
| ecacd42b1 | tests: the Float rule in expr-pair-call's comment | none | `blitz2_expr_pair_call*` |
| a6521f0f9 | openspec: the condition-branch requirement (4.3) | none | `openspec validate perf-fastpaths --strict` |
| 3a3fc941b | tests: runerrs{} without a $4E41 literal | in the batch list (the six sources' compiles) | the twelve `blitz2_*` tests of the six sources, `ab3_bb2_equivalence_runerr` |
| badafcf5e | tests: the condition tests of group 3 | none (new tests; their compiles by the older compiler are in the batch list) | `blitz2_cond_branch*`, `ab3_cond_branch*` |
| 6876d440f | perf: the condition loops of task 4.4 | none | `ctest -R perf_bcmp` (preset perf) |
| cb15ebc9b | perf: branch on a condition's comparison (4.5, 4.6) | `ON` (`prev-intended/4.5-condbranch.txt`: counts only) | `blitz2_cond_branch*`, `ab3_cond_branch*`, `blitz2_*`, `ab3_*`, the corpus, `ctest -R perf_bcmp` |
| 4a7c8d8c9 | perf: domodword's floor fix-up (3.1) | `prev-intended/3.1-wmod.txt` (111) | `libs_emulator` (modlib cases), `ctest -R perf_bmath` |
| 3151b0600 | perf: copstring's short path (3.2) | `prev-intended/3.2-copstring.txt` (455) | `libs_emulator`, `ctest -R 'perf_(bstr\|bproc\|bgfx)'` |
| b16a58c93 | perf: Cvi in assembler (3.3) | `prev-intended/3.3-cvi.txt` (56) | `libs_emulator` (stringfunclib's Cvi cases), `ctest -R perf_bstr` |
| 366bcd1a2 | perf: the empty string assignment not copied (3.4) | `prev-intended/3.4-astring.txt` (77) | `libs_emulator`, `ctest -R 'perf_(bstr\|binput)'` |
| 1083df379 | perf: compilerlib's entries without the save (2.1) | `prev-intended/2.1-nosave.txt` (580) | `libtest_compilerlib` (libs_tests), `blitz2_expr_tsr_qmul*`, `blitz2_expr_nosave*`, `ctest -R 'perf_(bmath\|bq48)'` |
| 3209db7e4 | perf: qmx/qmw paths for a whole factor (2.2) | `prev-intended/2.2-qmx-whole.txt` (580) | the same |
| 1a0a1fe3b | perf: Mod by a constant power of two (2.3) | `prev-intended/2.3-modpow2.txt` (28) | `blitz2_expr_modpow2*`, `ab3_expr_modpow2_ab3*`, `blitz2_expr_constmod_*`, the `mod-*` matrix cells, `ab3_bb2_equivalence`, `bug_orig_modlib_word_min_mod` (REPRODUCED), `ctest -R perf_bmath` |
| 9510dc49f | perf: qqmult's core (2.4) | `prev-intended/2.4-qqmult.txt` (583) | `libtest_compilerlib`, the qqmult host case (#1221), `blitz2_expr_nosave*`, `ctest -R 'perf_(bmath\|bq48)'` |
| 7c5bb1815 | perf: the quick Mod's lane without signs (2.5) | `prev-intended/2.5-qmod-lane.txt` (80) | `blitz2_expr_constmod_*`, the `mod-*` cells, `blitz2_expr_tsr_div0_trap*`, `ctest -R 'perf_(bmath\|bq48)'` |
| ffc2e03f8 | openspec: the dropped q16mod steps (2.6) | none | - |
| a0d6d597c | docs: TODO entry of a library named but not called | none | - |
| 87976d8b0 | docs: the fast paths (5.1) | none (comments and documents) | the build's doc checks (`ctest --preset host`) |
| 2e5a29056 | tests/perf: bcmp.until (5.2) | `prev-intended/5.2-until.txt` | `ctest -R perf_bcmp` (preset perf) |
| db96393e5 | openspec: the cost table, budgets (5.2) | none | `ctest -R 'perf_(bcmp\|bq48\|bstr)'` (preset perf) |
| this commit | openspec: this report and the batch list (5.3) | none | - |

`ctest --preset host` belongs to every commit. Every step list of groups
1 and 2 was measured against its own base: group 1 (2.1-2.5) on its
branch from ca7f532f9, without groups 2 and 3; group 2 (3.1-3.4) on bases
before group 3 (4894dcf32, d8030aa79, e49562c16, f24a93418). They are no
lists for main's order; the batch list below is.

## The batch list

`prev-intended/batch-1a955fe7d.txt` (one line, `;`-separated, sorted):
the results of HEAD that differ from those of 1a955fe7d, 1456 entries:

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

How it was made: a prev build of 1a955fe7d with `PREV_INTENDED=ON`,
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
e4aad437b and ca7f532f9 in their messages; 894 entries together) is in
the batch list. The 562 entries in none of them are those of group 3 (its
step was run with `ON`) and of the two test commits 3a3fc941b and
badafcf5e (compiled by 1a955fe7d's compiler as well): 97 CD sources in
each mode, 56 corpus and 120 corpus_runerr sources, 3 corpus_req, 99
model and ab3_cli compiles, the site examples and 7 ted_ab cases. Group
3's own list is not separated from them: an entry that group 3 shares
with another step cannot be told apart in a run against 1a955fe7d, and
the batch acceptance needs only the union.

## The check of the list

A prev build of 1a955fe7d with `-DPREV_INTENDED=` the list (HEAD db96393e5),
`ctest --preset all -V -R 'prev|^corpus|^site_examples_|^ted_ab$'`: 829
tests, all passed; no stale entry (the STALE lines of the output are
those of the tests with broken input); `prev_results`: 794 library files,
26 differ, 0 not intended; `corpus_cd_prev` and `corpus_cd_ab3_prev`:
237 different, 237 intended each. For the coordinator: configure the prev
build with `-DBLITZ2_PREV=1a955fe7d -DPREV_INTENDED="$(cat
openspec/changes/perf-fastpaths/prev-intended/batch-1a955fe7d.txt)"` (a
commit after db96393e5 that changes a compared result adds its own
entries).
