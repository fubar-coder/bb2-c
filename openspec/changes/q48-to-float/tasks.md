# Tasks

Issue #1289, a bug of the port. Decided 2026-12-09 (round `first-release`,
entries "#1289: an OpenSpec change; fix A or B asked back" and "#1289 fix
A; #1298 extent leaning to C"): an OpenSpec change of its own, a compilerlib
routine `q48tof`. The plan assumes option A of design.md Q1; the user's
answer comes before task 1.1's commit. The prev build of every task is the
commit before it. Each task runs its targeted tests and `ctest --preset host`
(in the foreground, output in a log); the one batch run is task 6.1. The
words "fix", "fixes", "fixed" with `#1289` appear in a commit message only
in the line `Fixes #1289` of the fix commit.

## 1. The rule and the model

- [x] 1.1 `exprarith_q48_ffp(int64_t v)` in `programs/blitz2/src/exprarith.c`/`.h` (design D1, D5; function head per `docs/development.md`, "Function comments"); `libs/tests/host/test_qutofl.cpp` links `exprarith.c` (`libs/tests/host/CMakeLists.txt`, `EXPRARITH_DIR`) and checks it against `new_qutofl` and `ref_qutofl` for all 2^32 Quick values sign-extended, and for wide values against an independent reference of the rule (design D6: edges of every bit length of the whole part, midpoints, the band, -2^47, 2^47 - 2^-16, pseudo random values); `test_exprarith` gets the values of the spec delta's scenarios. Nothing calls the model yet. Commit `blitz2: model of the conversion of a 48.16 value to a float` (no result changes). Verify: `ctest --preset host -R 'libs_qutofl|exprarith'` passes, also with `-DHOST_SANITIZE=ON`; build without warnings; `ctest --preset all -R 'compiler_prev|corpus_cd_prev'` with an empty `PREV_INTENDED`.
- [x] 1.2 Before 1.1's commit: the user's answer to design.md Q1 (the coordinator records it in the round's decisions file). Verify: the answer is recorded; on A nothing changes.
- [x] 1.3 On another answer than A: adapt design D1, D5, the spec delta and the tests of 1.1 and 3.1 to it (`openspec-update-change`). Verify: `openspec validate q48-to-float --strict` passes.

## 2. Measurement (a decision point)

- [x] 2.1 In a scratch build (not committed): `q48tof` (design D3), the call sites (D4) and the fold (D5) as in task 3.1; then `ctest --preset all -R 'prev|corpus|compiler_|site_examples|ted_ab'` against the prev build of the branch's base with `-DPREV_NOTLARGER=ON`. Write `openspec/changes/q48-to-float/reports/measurement.md`: the count per set (the tests, the corpus, the CD in each mode, the site examples, `ted_ab`, the library files), how many executables only grow by the routine (compilerlib copied whole, same output), how many now link compilerlib and grow by all of it (with five examples and their sources), how many change at a conversion site (with five examples: the line, the old and new bits), the folded constants that move in the band, the size of compilerlib (with and without runtime error checking) and of `blitz2-compiler` before and after, the routine's size, and a first `ctest --preset perf -R bq48` with the cycles of the conversion before and after. Verify: the report.
- [x] 2.2 Decision point (design D2, D7): the report goes to the coordinator, who takes it to the user when the count or the growth is larger than the proposal's "Impact" says or an option comes up the user did not see (for example the routine in another library to spare programs that link compilerlib only for it); task 3.1 starts on a "go" or when the coordinator finds nothing to ask (named in the coordinator-decisions file). Verify: the coordinator's answer. Answered 2026-12-09 (round `first-release`, entry "q48-to-float after its measurement: fix as measured; the page text"): "So umsetzen (Recommended)" - 3.1 as measured, the growth named as intended (PREV_GROW); on the page text of type-system #8: "Ja, Text anpassen (Recommended)" - the page and its site example corrected with the fix, no fix-overview row.

## 3. The fix

- [x] 3.1 Before the change, add the model test `tests/blitz2/expr-q48-to-float.test.bas`/`.test.toml` (design D6; port cell only, with and without runtime error checking) without its key and run it: the issue's cases fail as the issue's table says (note the result in the report; the test is committed only with the fix). Then: compilerlib `q48tof` at `$D61B`, header `$d600,$d61c`, the token list and contracts in the header comment and in `libs/compilerlib/CMakeLists.txt`; `libtest_q48` runs it against `exprarith_q48_ffp` with the kept-register check (design D6); `eval.c`: `#define q48tof 0xd61b`, `p5q48tof` through `domylib` (D4), the prep marks (`p5q48tof`'s prep branch, `evalexit`'s Float form of an untyped parameter: keep `getffpbase` only where the intrinsic's Float path needs it), `p5encode`'s `case T_FLOAT` for a Quick-class value (D5); the function heads. The test gets `fixed = 1289`. Write the prev list to `openspec/changes/q48-to-float/prev-intended/3.1.txt` and the grown executables to `PREV_GROW`. Commit `blitz2: convert a 48.16 value to a float through compilerlib's q48tof` with the changed results (`PREV_INTENDED=...`, the size of compilerlib and the growth) and the line `Fixes #1289` (design D8). Verify: build without warnings, also `blitzlib check` and `blitzlib numbers`; `ctest --preset host`; `libtest compilerlib` (`ctest --preset all -R 'libs_emulator'` or the target the libtest runs under); `ctest --preset all -R 'expr_q48_to_float|expr_q48|expr_tsr_quick_to_float|select|const_fold'` passed/FIXED; prev against 1.1's commit with `-DPREV_NOTLARGER=ON`, the list and `PREV_GROW`: `ctest --preset all -R 'prev|corpus|compiler_|site_examples|ted_ab'` passes, every listed result differs, nothing else differs or grows, and the list agrees with 2.1's report (design D7: a larger difference stops the task); `cmake --build --preset amiga --target fix-scope` (result in the report).

## 4. Speed

- [x] 4.1 `tests/perf`: a loop `bq48.fqdivbaddf` (`f=q/b+f0`, a 48.16 quotient below a Float sum) in the `bq48` program, its budget, and the budgets the fix lowers (`bq48.wwmulhaddz` and any other loop whose cycles drop beyond its noise), with the cycles of two runs in the comment of `tests/perf/budgets.txt` (design D10). Commit `perf: a 48.16 quotient converted to a float`. Verify: `ctest --preset perf` passes twice; the new loop's executable is the only new result (`ctest --preset all -R 'perf'`).

## 5. Documents

- [x] 5.1 `docs/libs/bb2-readme.md` (compilerlib: the token range `$D600`-`$D61B`, `q48tof` and its contract, the size), `docs/blitz2/expression-types.md` (the conversion of a 48.16 value to a Float: the rule of Q1, the fold), `docs/blitz2/deviations.md` (the compilerlib row beside `f2l`, `f2q`, `q48sat`), `tests/README.md` where it lists compilerlib's tokens (`bcompilerlib`), `docs/blitz2/expression-tree.md` if it describes `p5q48tof`. Commit `docs: the conversion of a 48.16 value to a float through q48tof`. Verify: the docs checks of the build; `ctest --preset host`; results byte-identical (`ctest --preset all -R 'compiler_prev|corpus_cd_prev'` with an empty list).

## 6. Batch

- [x] 6.1 One batch run against the prev build of the commit before 1.1, with the lists of 3.1 and 4.1 and a clean rebuild: `ctest --preset all`, `ctest --preset bug-orig`, `ctest --preset originals` (CLAUDE.md rule 5, D-047); the results, the union of the prev lists and the sizes of compilerlib and `blitz2-compiler` before and after in `openspec/changes/q48-to-float/reports/batch.md`. Verify: all three presets pass (bug-orig: the open tests REPRODUCED, none newly FIXED); the prev differences are exactly the listed ones.
  Done 2026-12-09 by the coordinator as one batch for all work since the push b3c76c378 (#1300, #1299/#1304, #1303, #1295 tests, word-const-compare, q48-to-float), at main 8bf0793c5: clean rebuild without warnings; `ctest --preset all` 3026/3026 (the lists of every task united; the site examples renumbered by the site commit of word-const-compare need their new names in the lists, and the grow entry of compiler-word-const-compare from q48-to-float 3.1 is stale against b3c76c378, where the test is smaller); `bug-orig` 19 of 26 fail on purpose, the same as before; `originals` 1808/1808; `perf` 25/25; `site` 20/20.

## Workflow follow-up

- Coordinator: fix-scope again before the merge; the label `fixed-in-port` and the check after the user's push; #1289 closed by `Fixes #1289`; whether #1289 gets a website row (asked, see the report).
- The user is asked whether to sync the delta into `openspec/specs/` and archive the change.
