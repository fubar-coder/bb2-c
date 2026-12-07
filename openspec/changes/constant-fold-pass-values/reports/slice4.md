# Slice 4: refused trees, Pi, the rest of the block (tasks 5.1, 5.2)

Base main 38fc0648c; prev of each task = the commit before it with
`PREV_NOTLARGER=ON`, no `PREV_GROW`. The lists: `prev-intended/5.1.txt`,
`prev-intended/5.2.txt`. The findings: design.md, "Findings of task 5.1"
(D6) and "Findings of task 5.2" (D8).

## Task 5.1

### Sizes of the programs

| Program | 38fc0648c | task 5.1 | Difference |
|---|---|---|---|
| `blitz2` (`blitz2-compiler`) | 220,228 | 214,152 | -6,076 |
| `tedstub-c` | 190,372 | 184,340 | -6,032 |
| `ted` | 254,640 | 248,456 | -6,184 |

Removed: `p5foldbuild`, `p5foldchain`, `p5known`, `p5buildvalue`, the
refused branch of `p5constresult`, `p5divbuild` and the `div0` field, and
with them (no caller left) `p5buildval`, `p5buildval1`, `p5ffpbuild`,
`p5ffpbuild1`, `p5todaybin` and the fields `bvr`, `bvf`, `bvk`; the
`exprfold` register fold is no longer called (its object stays linked for
`exprfold_ffpfrom` until task 5.2). Added: the classes of an assembler
operand (`exprtyping_classify` under a Long, `p5encode` in its class), the
per-division classes of a tree with a string, the depth error.

### The values and errors

- No executable, library or file TED writes changed; no assembler operand
  value moved (`const-eval`, `asm-short-*`, `compiler-copyconst-limit`,
  `lmullib-cross-swap`, the corpus and the CD through `corpus_cd_prev`).
- New: `expr-limits` case `nesting_64` (64 levels compile, the prev
  compiler's executable) and data source `nesting65` ("Expression too
  Complex"; the prev compiler compiles it: the list's one entry).
- The divisors the build's value decided before (design.md, "Findings of
  task 5.1"): an assembler operand by the classes; a tree with a string by
  the classes per division (no source reaches it before "Type Mismatch");
  a shifted constant with a point unchecked, as before (`x.f=1/(0.5 LSL 1
  - 1)`: the classes give 0, the program and its variable form stop at
  run time with the CPU's division trap).
- `#p=Pi` (D7): 3, unchanged (`const-fold-values-pi`, and a probe).

### Tests

`const-eval*`, `const-fold*`, `const-pi`, `expr-limits`,
`expr-div0-notree`, `expr-errors`, `asm-short-*`, `copyconst-limit`,
`lmullib-cross-swap` (67 tests, the cells without the originals): pass.
prev (1,591 tests): only `blitz2_expr_limits_prev` differs, by the list
(passes with it), and `bug_orig_compiler_panic_remtask__lock_after_panic`
fails on purpose (an open bug-orig test). `ctest --preset host`: 243 of
243. The changed module (`eval.c`) has no host test, so no sanitized run.
