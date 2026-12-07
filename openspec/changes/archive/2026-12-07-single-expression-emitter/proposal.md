# Proposal

## Why

blitz2 has two code generators for numeric expressions: the build (the
original's operator code, recorded as actions while the expression is
read) and the typing pass (`exprtyping.c` and the `p5*` functions of
`eval.c`), whose code replaces the build's where the two decide
differently (`p5same`). The analysis of 2026-12-06 (decisions repository,
`tasks/single-emitter-analysis.md`) measured what one emitter saves and
where the pass's code is worse today. The user decided (rounds/first-release,
"2026-12-06 Single emitter before 2.10-c1, optimising; &var fix; the
stale type word", rule (1)): all slices before 2.10-c1, and the new
emitter must optimise at least as well as today's code ("die
Laufzeit-Konvertierung (`q=0.9`), überflüssige Library-Calls
(`MOD 256`), etc... muss der neue Emitter optimieren können"). The
change is a lever for the memory criterion (rounds/first-release, "Memory:
criterion ...", rule (1)), which is projected to miss by about 23-28 KB
after compiling (acidlibs-on-demand design.md, "Expected saving").

## What Changes

- **Gate first.** A benchmark program `tests/perf/bench/bexpr.bas` (from the
  analyst's `bse.bas`, plus the forms where the pass is better) with
  budgets measured before any emitter change, and a size gate on the
  prev comparison (an executable larger than prev's fails unless listed).
- **Slice 1 (the pass's code reaches the build's forms).** W1 and W2:
  a constant converted to its consumer when the program is compiled,
  from the value the run-time conversion would take (no `f2q`, `q2f`,
  `SPFix` or `SPNeg` at run time; `l=1.9` and `f=-2.5` too, which both
  emitters convert at run time today); W3: `Mod` by a constant 2^k as
  `andi` in the pass; W4: a later array index keeps its Word operations;
  W5: a left operand's library conversion written at the end of the
  operand.
- **Slice 2.** `p5same` and its helpers removed: the pass's code is written
  for every evaluation the pass types (about 600 compared executables
  change, named per slice).
- **Slice 3 (constants).** Constant folding by the pass in C instead of
  running generated code: inside an expression (`constfold`, `foldnote`,
  `divzerobuild`, `divzerochk` go) and for constant evaluations (`#const`,
  `CNIF`, `Data`, sizes, inline-assembler operands); Float folds call
  the mathffp.library the run code calls today, folds whose value depends
  on the loaded library call that library's routine; every value and
  error as before.
- **Slice 4 (every numeric evaluation).** The pass takes trees of any
  length (its walks loop along the left operands), any nesting, the
  evaluations asked for an address or of unknown type, a string
  comparison as a leaf; the build records no numeric operator code; the
  libraries are used by the pass's decisions, the build's checks keep the
  errors and their order.
- Strings stay on their one path (the build's string code); no second
  string emitter exists to remove.
- Documentation: `docs/blitz2/expression-tree.md` (a step "one emitter"),
  `docs/blitz2/expression-types.md` ("Where the rules are in the code"),
  `tests/README.md` (the benchmark program, the size gate).

Not in scope: the `&var` typing (#1271, slice 0, fixed separately before
this change); the stale type word of a printed string comparison
(round entry rule (3): its analysis and issue; an original bug found
there is fixed by its own issue, rule 4); string code; any library
(`acidlibs`, `deflibs` and every library file stay byte-identical); TED.

No original bug is fixed by this change. Should a slice turn an open
bug-orig test from REPRODUCED to FIXED, the slice stops and the bug goes
through the fix workflow of `docs/development.md` ("Fixing an original
bug") as its own issue.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: a constant is converted to its consumer
  when the program is compiled; a constant evaluation gives the values
  and errors of the previous compiler.
- `compiler/expression-limits`: a chain of any length is typed and
  emitted without stack in proportion to its length (the pass now takes
  it).
- `compiler/fast-paths`: the expression forms of the emitter have
  benchmark loops and are no slower than before the change.
- `testing/previous-commit`: the prev comparison can refuse an executable
  that grew.

## Impact

- Code: `programs/blitz2/src/eval.c` (most of it), `exprtyping.c`,
  `exprfold.c`, `exprarith.c`, `exprtype.c` (errors only), `exprtree.c`/`.h`
  (marks, if moved to the arena), `libcall.c` (`evalconst2`, `consttype2`),
  `asmlibs.c` (`asmfixer`), `main.c` (the constant code buffer), `data.c`;
  host tests `programs/blitz2/tests/host/test_exprtyping.cpp`,
  `test_exprfold`/`test_exprarith`; the corpus runner and `cdcmp` (the size
  gate, `tests/corpus/runner/`), `cmake/prev.cmake`.
- Tests: `tests/perf/bench/bexpr.bas`, `tests/perf/budgets.txt`; new tests
  of constant evaluation where none exists (values and errors, before
  slice 3); every prev comparison (corpus passes, `corpus_cd_prev`,
  `corpus_cd_ab3_prev`, `compiler_prev`, the `*_prev` tests of the BASIC
  test model, `corpus_exprmatrix_*_prev`, `ab3_*_prev`, `ab3_cli_prev`,
  `site_examples_*`, `ted_ab` `Cc-Pc`).
- Results that change (rule 3): the executables blitz2 and blitz2-ab3
  write, about 600 compared ones by the analysis (slice 2), more with
  slices 3 and 4; the outputs, errors, runtime-error messages and line
  info and `Data` values stay. The libraries and the files TED writes do
  not change. Each slice's list: `prev-intended/sliceN.txt` in this
  change and the commit message.
- Programs: `blitz2`, `blitz2-ab3` (after compiler-static-library: the
  compiler library, `ted`, `blitz2-compiler`) change and get smaller.
- Saving (blitz2, LTO, measured as upper bounds by the analysis): S1
  -1,480 bytes, the fold -2,764, mixed -1,360, small -756, together at
  most -6,580; minus the code the slices add (E1: 1.5-3.5 KB), plus about
  2 KB of data (`foldnotes` 1,024 bytes in the a4 area, the constant code
  buffer of 1,024 bytes). Against the gap of 23-28 KB: about 3-5.5 KB of
  code and 2 KB of data, 15-25 % (design.md, "Saving").
- Order against the other changes of the first release: the user's
  (design.md D10, question Q1).
