# Proposal

## Why

Issue #1289 (a bug of the port): a 48.16 value converted to a Float (a
Quick-class subtree below a Float operation, a Float `Select`, the Float
form of an untyped parameter) loses bit 0 of its 16.16 value and is rounded
twice. The inline code of `p5q48tof` (`programs/blitz2/src/eval.c`)
computes `SPFlt(high)*65536 + SPFlt(low >> 1)*2^-15` on the magnitude: the
shift drops bit 0, and SPFlt and SPAdd round separately. Measured on the
a1200 (the issue's analysis of 2026-12-09, `q1.q=1.0`, `b3.b=3`, `f0.f=0`,
`qn.q=-2`, `qa` = 3/65536, `qb.q=1`):

| Line | Port | Expected |
|---|---|---|
| `x.f=q1/b3+q1/b3` | $AAA80040 | $AAAA0040 |
| `x.f=q1/b3+f0` | $AAA8003F | $AAAA003F |
| `x.f=qn/b3+f0` | $AAAA00C0 | $AAAB00C0 |
| `x.f=qa*qb+f0` | $80000032 (2/65536) | $C0000032 |
| `x.f=1.0/3+f0` (folded) | $AAAA003F | $AAAA003F |

A value of 1/65536 or -1/65536 becomes 0.0; a value of more than 24
significant bits is rounded differently from the conversion of a Quick
variable (`qutofl`, `libs/acidlibs/floatquicklib.c`); and the folded
constant form of an expression differs from its variable form.

Decided by the user (round `first-release`, its decisions file):

- 2026-12-09, entry "#1289: an OpenSpec change; fix A or B asked back":
  "Eigener OpenSpec-Change (Recommended)" - the rule recorded with it: a
  spec delta on the rounding of a 48.16 value to Float, the rule beyond the
  Quick range, the fold giving the same bits.
- 2026-12-09, entry "#1289 fix A; #1298 extent leaning to C": "A: Routine
  in compilerlib (Recommended)" - the rule recorded with it: a compilerlib
  routine `q48tof` that rounds once as `qutofl`.

## What Changes

- **A model of the conversion.** `exprarith` (`programs/blitz2/src/exprarith.c`)
  gets the conversion of a 48.16 value to a Float as a C model: in the
  Quick range the bits of `qutofl` for every one of the 2^32 values (host
  test against the `qutofl` models of `libs_qutofl`), beyond it the rule
  the user chooses (design.md, Q1).
- **Measurement first (a decision point).** In a scratch build: the routine,
  the call sites and the fold; how many executables, library files, TED
  files and site examples change, how many grow and by how much, the size
  of `blitz2-compiler` and of compilerlib; nothing is committed but the
  report. The coordinator decides with the user whether the change goes on
  as planned (design.md D2).
- **The fix.** compilerlib gets `q48tof` (`$D61B`, the next free token; the
  header's last-token field becomes `$d61c`): the 48.16 pair in d0 (low) /
  d1 (high), the Float in d0, d1 changed, every other register kept; no
  mathffp call. Every call site of `p5q48tof` calls it instead of the
  inline mathffp sequence (`p5conv`, the Float form of an untyped
  parameter, `ETC_TOFLOAT`, the 48.16 `Select` with a Float `Case`, the
  Float `Select`), in both evaluators and modes; the prep pass marks the
  token instead of (or besides) `getffpbase`. The fold of a Quick-class
  value to a Float (`p5encode`) takes the same model, so a constant
  expression gives the bits of its variable form. A model test with
  `fixed = 1289`, a `libtest compilerlib` case (`libs_emulator`) and the
  host tests.
- **Speed.** A perf loop of a 48.16 quotient below a Float sum; the budgets
  the change moves (D-056: the conversion runs in integer code instead of
  five mathffp calls).
- **Documents.** compilerlib's token list and contracts
  (`docs/libs/bb2-readme.md`, the header of `compilerlib.c`, its
  `CMakeLists.txt`), `docs/blitz2/expression-types.md`, the compilerlib row
  of `docs/blitz2/deviations.md`, `tests/README.md` where it lists
  compilerlib's tokens.

Not in scope: `qutofl` itself (its bits stay the original's, the user's
condition of 2026-11-30); the conversion of a Long, Word or Byte to a Float
(mathffp's SPFlt); the 48.16 arithmetic, division and its cut; the type
rules (which operation is computed in 48.16 or in Float, #1235); the Float
reading of a constant with a point; the conversion of a Float to a Quick or
48.16; AB3 mode's own libraries (AB3 mode calls the same compilerlib).

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: three ADDED requirements - a 48.16 value
  converts to a Float with the bits of a Quick variable of the same value
  (in the Quick range), the rule beyond it (design.md Q1); a
  constant expression of Quick class converted to a Float gives the bits of
  its variable form.

## Impact

- Code: `programs/blitz2/src/eval.c` (`p5q48tof` and its callers' prep,
  `p5encode`'s Float branch for a Quick-class value),
  `programs/blitz2/src/exprarith.c`/`.h` (the model),
  `libs/compilerlib/compilerlib.c` (`q48tof`, the header range).
- Tests: `libs/tests/host/test_qutofl.cpp` (and its `CMakeLists.txt`),
  `programs/blitz2/tests/host/test_exprarith.cpp`,
  `libs/tests/libtest_q48.c`, a new model test
  `tests/blitz2/expr-q48-to-float.test.bas`/`.test.toml` (`fixed = 1289`),
  `tests/perf` (a loop, `budgets.txt`).
- Results that change (CLAUDE.md rule 3, named with `PREV_INTENDED`):
  compilerlib's object and BigLib; every executable that links compilerlib
  (it is copied whole: each grows by the routine); every executable with a
  48.16 -> Float conversion (shorter code per site, other bits where the
  old code lost bit 0 or rounded twice); executables that so far did not
  link compilerlib but convert a 48.16 sum to a Float (they now link it:
  they grow); folded constants of Quick class converted to a Float in the
  band where the rule differs from today's nearest rounding. The count is
  task 2's measurement. AB3 mode's executables likewise.
- Sizes: compilerlib grows by the routine; `blitz2-compiler` changes by
  the code of the call sites (smaller).
- Overlaps: `eval.c` with `word-const-compare` (#1298, `p5binpre`,
  `p5encode`: the same function, its Float branch), #1300 (`p5constresult`),
  #1299, #1301 and `compiler-function-optimizer` (`afunction`);
  `openspec/specs/compiler/expression-types/spec.md` and
  `docs/blitz2/expression-types.md` with `word-const-compare` (design.md
  D9).
- Issue #1289: a bug of the port; the test carries `fixed = 1289`, the fix
  commit `Fixes #1289`; no kind-F row (the original computes these lines in
  Float, the intended difference of #1235).
