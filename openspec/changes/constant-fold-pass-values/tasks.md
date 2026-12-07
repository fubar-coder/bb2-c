# Tasks

Start after `single-expression-emitter` is merged to main and its spec
deltas are synced (design D9), with the user's answers to design.md's
questions (a), (b), (d); the tasks are written for the recommended options
(A1, B1, D2a) and name what changes with another answer. Every task: a
clean rebuild without warnings, `ctest --preset host` (with
`-DHOST_SANITIZE=ON` where it touches a host-tested module), the tests it
names, in a worktree, never in the main checkout. "prev" means `cmake
--preset amiga -DBLITZ2_PREV=<commit before the task> -DPREV_NOTLARGER=ON`
and every prev comparison (`ctest -R
'prev|corpus|compiler_|site_examples|ted_ab'`); "the list" is the
`PREV_INTENDED` the run prints, written to
`openspec/changes/constant-fold-pass-values/prev-intended/TASK.txt` and
quoted in the commit message (CLAUDE.md rule 3); never
`PREV_INTENDED=ON`, no `PREV_GROW` (a larger executable stops the task).
Libraries and the files TED writes never differ (`prev_results` without
entries). An open bug-orig test that turns FIXED or REGRESSED stops the
task. Stop rule (design D1): a value that moves by more than one bit and is
not of the analysis' groups (a) or (b), or any value of a constant
evaluation, stops the task and goes to the coordinator. Each slice's
report: `reports/sliceN.md` (the size of `blitz2-compiler` before and
after, the bench values, the changed values with their forms).

## 1. Slice 0: tests and inventory first (no value change)

- [ ] 1.0 Re-read the code after the predecessor's merge: the line numbers of design.md's Context, the callers of every routine of D8 (`grep`), and whether 5.4's remaining tasks of the predecessor removed or added a user of the block; differences into `reports/slice0.md`. Verify: the report.
- [ ] 1.1 Value tests (BASIC test model; extend `tests/blitz2/const-fold` or a new `const-fold-values`): every form of the analysis' tables 2(a)-(d), the overflow forms (`0.1*0.1*0.1`, `0.001*0.001`, `5000000000000000000.0+1`), `f=1.0/3.0/7.0`, `Pi` in a fold and `#p=Pi`, `If 0.1*3=0.3`, each printed beside its variable form; the expectation is today's value, the target value (the variable form) named per cell in a comment. Verify: pass on this commit; the originals' cells recorded (`bug-orig-record` where the test model needs `ID.orig`).
- [ ] 1.2 Error tests (`const-eval-errors`, `compiler/expression-limits` first-* cases): a divisor that is 0 only in its type before and after a second error (`a.l=1/(1/2)+nofunc{}` and similar; the spec delta's scenario checked: its form must be a divisor that is 0 only by its type, else the example is corrected), `1/(2-2)`, a whole divisor with an intermediate beyond -128..127 (`1/(100+28-128)`), an assembler operand's division by 0. Verify: pass on this commit (today's errors); a list of which of them A1 moves, in the report.
- [ ] 1.3 Inventory with a debug counter (not committed, as `single-expression-emitter` 5.1): over `ctest --preset all`, `bug-orig` and the CD how often each part of the block decides (each reason of `p5constkeep`, `p5constbuild`, `p5litbuild`, `p5pifold`, `p5foldbuild`, `p5constresult`'s refused branch, `p5divzero`'s values, the pass's "not known" constants), and how often a numeric tree deeper than `P5DEPTH` is refused (design D6: expected 0); one example source each. Also a scratch build with the assembler operands by the classes (D6): every differing operand value listed. Verify: `reports/inventory.md`; a refused deep numeric tree, or a differing assembler value, goes to the coordinator before slice 2.
- [ ] 1.4 The ROM reference data: a C tool in `tools/` turns the tester's output (decisions repository `tasks/ffp-rom-reference/rom-out.txt.gz`) into `tests/data/ffp-rom-reference.*` (design D4); an emulator test (`amiga_run`, the tester's `t.c` as a test program) regenerates the ROM's results and compares them with the file; a host test runs the matrix model's `em_ffp_*` against the file and reports its differences (expected to fail until 2.1: registered as a test only in 2.1, its count in the report). Verify: the emulator test passes; `tools/tests` test of the converter with a broken input line.

## 2. Slice 1: FFP in C and the Float-class fold (D4 B1, D2a)

- [ ] 2.1 A C FFP for the 68000 (64-bit integers, no `__int128`; in `shared/` or `programs/blitz2/src/`, D4): add, subtract, multiply, divide, negate, `SPFlt`, `SPFix`, the conversions of D3; first step: its size compiled for the 68000 with `-Os` (`nm -S`) in the report (raises D4's E1; more than +1,200 bytes goes to the coordinator). The matrix model's `em_ffp_*` use it (one FFP for compiler and model). Verify: host test against `tests/data/ffp-rom-reference.*`: every result bit-identical (also sanitized); the matrix model's host tests; an emulator test of further random operands against the ROM. With answer B2: this task is dropped and 2.2 keeps `p5mathffp`.
- [ ] 2.2 The Float-class fold in FFP (D2a, D3): the value written for a node of Float class comes from the FFP walk in the classes' order (the classes keep their rationals); the "not known" constants of Float class are folded (spec delta: "A constant beyond the exact arithmetic is still folded"); `p5ffpbuild`, `p5pifold`, `p5hasflt`, `p5mathffp` removed (no `MathBase` call left in the fold); a Float-class constant whose value moves only through this step gets its new expectation in 1.1's tests. Verify: 1.1's tests (the target values of group (b) and of the overflow forms); the expression matrix; `const-eval`; prev with the list; `perf`; size in `reports/slice1.md`. With answer D2b: the FFP walk only where the rational is "not known"; with D2c or D2f: the task is rewritten (`openspec-update-change`) before it starts.

## 3. Slice 2: the values follow the pass (D1)

- [ ] 3.1 The value decision removed: `p5constkeep`, `p5constsame`, `p5consteq`, `p5constlowered`, `p5constmodfrac`, `p5raised`, `p5constbuild`, `p5litbuild` (if 1.3 shows it decides nothing the pass does not give, else its case to the coordinator). The expectations of 1.1's group (a) forms, `tests/blitz2/const-fold` q1-q3 and f9, `tests/bug-orig/compiler/compiler-quick-literal-wrap` `l_one_minus` ($80010000; its deviation at the toml goes) change in this commit; the differences to the originals declared in each test's toml; `docs/blitz2/deviations.md`: the #1070 row's `1-32767.9999` value, kind-B rows for the folded constants a user meets (CHECKBOARD's form, `q=0.7*10`); `corpus_cd` rows unchanged in result (only executables differ). Verify: 1.1's tests; the matrix; `corpus_cd_prev` with CHECKBOARD.BB2 and LINE_TORUS1-6 in the list; prev with the list, none larger; `bug-orig`; `perf`.
- [ ] 3.2 Contradiction 1 of design.md settled by the coordinator before 3.1 is committed (`q=30000.3+0` -> $75304D00 under #1250's entry); if the user wants #1250's digits for it, 3.1 stops and the plan is updated.
- [ ] 3.3 Cross-reduction in `rq_op` (design D2, the coordinator's point (1)): gcd(a.n, b.d) and gcd(b.n, a.d) before the cross products. Verify: host tests of `exprtyping` with forms that overflowed before and fold now; prev with the list (subtrees that become known; none larger); 1.1's tests.

## 4. Slice 3: Division by Zero from the pass (D5)

- [ ] 4.1 `p5divzero` on the pass's tree (A1): at `binopbuild` for a divisor of whole constants with operators that cannot cut and intermediates in -128..127; otherwise at `p5end` from the classes' value in the division's class, before any code is written. The `compiler/expression-limits` delta's scenarios; the first-* tests 1.2 listed as moving get their new expectation in this commit, all others unchanged. Verify: `const-eval-errors`, `expr-div0-notree`, `expr-errors`, 1.2's tests; each new check shown to fail with its `divzeroerr` disabled in a scratch build (named in the commit); prev with the list (expected empty). With answer A2: every check at `p5end`, and every first-* test whose order changes gets its expectation and a declared deviation.

## 5. Slice 4: refused trees, Pi, the rest of the block (D6-D8)

- [ ] 5.1 The assembler operand's value by the classes (`p5constresult`); a numeric tree deeper than `P5DEPTH` is "Expression too Complex"; `p5foldbuild`, `p5foldchain`, `p5known` removed; `#p=Pi` by D7. Verify: `const-eval` (assembler, cnif_and_tilde, sizes), `const-eval-errors`, `libs/lmullib-cross-swap`, `compiler-copyconst-limit`, `asm-short-*`, a new test of the deep-tree error (a generated source with 66 levels of right nesting, if one can be written without "Precedence Stack Overflow"; else the report says why none can); prev with the list (expected empty).
- [ ] 5.2 `p5buildval`, `p5buildval1`, `p5today`, `p5todaybin`, the node fields only they use, `exprfold.c`'s register fold (D8: what nothing else uses; `exprfold.c` and its host test reduced or removed, `docs/structure.md`). Verify: host tests (also sanitized); prev with the list (expected empty); `ctest --preset all`, `bug-orig`, `originals`, `perf` with a clean rebuild (the slice batch); `reports/slice4.md` with the sizes against the design's table.

## 6. Documentation and integration

- [ ] 6.1 `docs/blitz2/expression-types.md` ("Constant expressions": the values by the classes, the FFP fold, Division by Zero's moment), `docs/blitz2/expression-tree.md` (the removed routines), `docs/structure.md`, `tests/README.md` (the reference data, the new tests), the function heads of the changed functions (`docs/development.md`, "Function comments"); the website's expressions page if it shows a changed value (then `ctest --preset site`). Verify: the docs checks of the build.
- [ ] 6.2 Integration: clean rebuild without warnings; `ctest --preset all`, `bug-orig`, `originals`, `perf` against the prev build of the commit before task 2.1 with the union of the lists. Verify: `reports/integration.md` with the size per slice against the analysis' -5 to -6 KB.

## Workflow follow-up

- Sync the delta specs and archive the change after 6.2.
