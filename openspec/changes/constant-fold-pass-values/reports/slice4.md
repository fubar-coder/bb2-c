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

## Task 5.2

### Sizes of the programs

| Program | 49776febb (5.1) | task 5.2 | Difference |
|---|---|---|---|
| `blitz2` (`blitz2-compiler`) | 214,152 | 213,872 | -280 |
| `tedstub-c` | 184,340 | 183,984 | -356 |
| `ted` | 248,456 | 248,164 | -292 |

Removed: `p5today`, the field `tt`, the flag `P5F_RAW`, `exprfold.c`
and `exprfold.h` (the register fold, the FFP table type) with the host
test `blitz2_exprfold`. Added: `p5leaft` (a lone constant's leaf type),
the Quick conversion of the fallback in `p5ffpfall`.

### Tests

prev (1,591 tests): no entry (the list is empty); only
`bug_orig_compiler_panic_remtask__lock_after_panic` fails on purpose.
The tests of 5.1 and `compiler-constmod-quick-fraction`,
`expr-tsr-const-point` (81 tests, without the originals' cells): pass.
`ctest --preset host`: 243 of 243; the host side with
`-DHOST_SANITIZE=ON` (a separate build directory, removed after):
`blitz2_exprarith`, `blitz2_exprtyping`, `blitz2_exprtype`,
`blitz2_exprtree`, `blitz2_div64`, `blitz2_libhdr`, `blitz2_libcode`
pass. A clean rebuild has no warnings.

The slice batch (`all`, `bug-orig`, `originals`, `perf` with a clean
rebuild) is not run in this slice: slice batch moved to 6.2 by the user
(2026-12-07, the coordinator's message).

## Against the design's size table

| Step | `blitz2-compiler` | Difference |
|---|---|---|
| before task 2.3 (ab0c81107) | 218,296 | |
| task 2.3 (slice 1) | 219,684 | +1,388 |
| task 3.1 (slice 2) | 219,256 | -428 |
| task 4.1 (slice 3) | 220,228 | +972 |
| task 5.1 | 214,152 | -6,076 |
| task 5.2 | 213,872 | -280 |
| change so far | | -4,424 |

The design's net estimate was -5.5 to -6.5 KB (low confidence): the
block's closure (-7,748 at the analysis) came out as expected in slice 4
(-6,356 in its two tasks, after slice 2's -428), but the parts added
cost more than estimated: D2f, R1 and the fallback +1,388 (estimate +350
to +800), D5 A1 +972 (estimate +150 to +300).
