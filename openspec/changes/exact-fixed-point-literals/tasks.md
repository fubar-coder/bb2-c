# Tasks

## 1. Measurements and the literals affected

- [ ] 1.1 Find which literals of the scan (decisions repository `rounds/literals/1250-facts.md` §4: 16 in `tests/`, 2 in `tests/corpus`) are read as a Quick, a 48.16 value, a Byte test or by `Data.q`/`Data.b`, and which values change; measure on the emulator with blitz2 2.10 and the port (handoff "Measuring the original") the original's value of `Data.b 2.99999999`, `Data.b 2.5`, `b.b=2.5` and `Data.q 30000.3` (design.md, Open Questions). Write the list and the values to `openspec/changes/exact-fixed-point-literals/reports/literals.md`. Verify: the report names each literal with source:line, its reading and its old and new value; the open question of design.md is answered there.

## 2. The reader

- [ ] 2.1 Extend `fetchdec`/`dothee` (`programs/blitz2/src/libcall.c`) to record the whole part (`uint64_t`, flag beyond 2^47) and the first 16 fraction digits after the exponent (design.md decision 1), beside the existing Long and `decsig`. Verify: a clean rebuild without warnings; the prev comparison (`ctest --preset all -R '_prev|^corpus|ted_ab$|prev_results'`) shows no difference (nothing reads the new fields yet).
- [ ] 2.2 Add `exprarith_dec_q48` (design.md decision 2) with its documentation and host cases in `programs/blitz2/tests/host/test_exprarith.cpp`: 30000.3 (`$75304CCC`), 13333.2, 128.1, 0.1 (`$1999`), 32767.9999 (`$7FFFFFF9`), 32767.99998, 32767+65535/65536 written with 21 digits, a literal with more than 16 fraction digits, 1e-5, 5368709117, 5368709117.5, 2^47-1 and 2^47 (`EXA_OVF`), the "not exact in 16.16" flag. Verify: `ctest --preset host -R exprarith` passes, also with `-DHOST_SANITIZE=ON`.

## 3. #1250: the exact readings and the 48.16 constants (one fix commit)

- [ ] 3.1 `quickconst`/`consttype2` and `fetchdata` (`Data.q`, `Data.b`) and the #1188 Byte sizing take the exact value; the saturation of a value beyond the Quick range under a Quick destination replaces the #1070 clamp (design.md decision 3); `Fixed (#1250)` comments. Verify: the bug-orig test of #1250 (task 3.5) for these readings passes; `compiler-quick-literal-wrap` and `-data` (#1070) pass with their changed values.
- [ ] 3.2 The carrier of the exact 48.16 value in the typing pass (`p5constleaf`, `cls_val`, `p5encode`, folding; design.md decision 4) and `litinexact` from the same digits. Verify: `ctest --preset host` (test_exprtyping, test_exprfold with the changed literal values), the scenario `y.q=q2+30000.3` gives `$75314CCC`.
- [ ] 3.3 48.16 constants (design.md decision 5): `cls_pcfits` for a point literal of 32768 and more and a whole literal beyond the Long range in the spec's contexts, `p5constapply` (check its division for a negative inexact pair), `p5caseconst` for a pair `Case`; `2147483648..4294967295` their written value there. Verify: the extension tests of task 3.5 pass; `expr-q48-bigconst` and `expr-constmod-exact` pass (the latter with its changed class of `100000.5`).
- [ ] 3.4 The matrix model (`tools/lib/exprmatrix/model.c`) follows the rule; `tools/tests/test_exprmatrix_model.cpp` changed values. Verify: the model's host test passes; the generated matrix tests are unchanged except the literals of task 1.1.
- [ ] 3.5 Tests: a bug-orig test `tests/bug-orig/compiler/compiler-quick-literal-exact` (`fixed-orig = 1250`, the original's values as `[deviations."compiler=orig195"]`), extension tests `tests/blitz2/literal-q48-const*` (`extension = 1250`, the spec scenarios of the 48.16 constants, the saturation, `r.l=q*5368709117`, a negative 48.16 constant), the pinned tests changed (design.md decision 9), `expr-q48-paths` `sel_big` with the written constants and a new check `sel_big_hit` (`Case 5368709117.5`). Verify: `ctest --preset all -R 'quick_literal|literal_q48|expr_q48|expr_tsr_const_point|constmod_exact'` passes; the same tests in AB3 mode where they exist; `ctest --preset oracle -R` limited to the `tests/ab3` tests the change touches or whose literals are in the report of 1.1 shows no unexpected value (decision of 2026-12-03: no full oracle run).
- [ ] 3.6 Docs: kind-F entry of #1250 in `docs/blitz2/deviations.md` (the Quick reading; the old values; the #1070 entry updated), the extension in `docs/blitz2/expression-types.md` (lines near 189 and 203), a row in `docs/ab3/variant.md`. Verify: every value in the entries matches the tests.
- [ ] 3.7 fix-scope and the commit: a normal `git cherry-pick` of the agent's commit, then fix-scope with `-DFIX_SCOPE_BASE=HEAD~1`; one commit with `Fixes #1250`, the changed results (blitz2/blitz2-ab3 as programs, the executables of task 1.1 and the changed tests) in `-DPREV_INTENDED` and the message. Verify: fix-scope reports only the cases of #1250's tests; `git show --stat` lists only this topic's files.

## 4. #1248: a whole literal that does not fit a Long (one fix commit)

- [ ] 4.1 The bug-orig tests of #1248 (design.md decision 9; one literal per file; REPRODUCED against the current port), in a commit of their own before the fix (`docs/development.md`, "Fixing an original bug"). Verify: `ctest --preset bug-orig -R whole_literal_wrap` lists them REPRODUCED.
- [ ] 4.2 The fix (design.md decision 6): the pass refuses a leaf that does not fit a Long outside a 48.16 context; the reader refuses it at once where the pass is off or fails; `2147483648..4294967295` stay the bit pattern; `Fixed (#1248)` comments, the `BUG(orig)` comments gone. A regression test of what keeps compiling (`2147483647`, `-2147483648`, `4294967295`, `$FFFFFFFF`). Verify: the tests of 4.1 come out FIXED (`fixed-orig = 1248`), the regression test and the #1250 tests pass, in BB2 and AB3 mode.
- [ ] 4.3 Docs: kind-F entry of #1248 in `docs/blitz2/deviations.md`; the `docs/ab3/variant.md` row names the AB3 deviation. Verify: the entries match the tests.
- [ ] 4.4 fix-scope (as 3.7) and one commit with `Fixes #1248` and its PREV_INTENDED list. Verify: fix-scope reports only #1248's cases.

## 5. Coordinator steps

- [ ] 5.1 Site rows and `site/data/fixoverview.yaml` rows for #1250 and #1248 (severities proposed by the implementer), labels `fixed-in-port` after the push.
- [ ] 5.2 Archive this change after the acceptance.
- [ ] 5.3 Targeted acceptance for #1239, #1250 and #1248 (decision of 2026-12-03; the full acceptance comes before a push): clean rebuild, the prev comparison of every compiled result (`ctest --preset all -R '_prev|^corpus|ted_ab$|prev_results'`), the tests of the three issues, `ctest --preset bug-orig` and `ctest --preset host`. After it #1239 is closed by hand with a comment naming bc5c2b6c6 and its PREV_INTENDED list, and labelled. Verify: all green, the PREV_INTENDED union matches the commit messages.

## Workflow follow-up

- The proposal of a table for the older entries of `tasks/decisions.md` in the decisions repository (decision of 2026-12-03), outside this change.
