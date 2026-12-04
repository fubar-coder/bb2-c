# Proposal

## Why

Issue #1250: blitz2 reads a decimal literal as a Long or as an FFP value, never directly as a fixed-point value. A Quick (16.16) literal is the FFP value of its text cut down to 1/65536, so it is only as exact as the 24-bit FFP mantissa (`30000.3` is `$75304D00`, 30000.30078, instead of `$75304CCC`), and the same literal is a Quick constant in one place and a Float operand in another (`q.q=32767.9999` is `$7FFFFFFF`, in `q+32767.9999` the literal's FFP value 32768.0 makes it a Float). A whole constant beyond the Long range cannot be written for a 48.16 operation at all: in `tests/blitz2/expr-q48-paths.test.bas:314-315` (`Case 5368709117` of a 48.16 `Select`) the constants wrap to 1073741821 and 1073741822 (#1248). The user decided on 2026-12-03 (decisions repository, `rounds/literals/decisions.md`, the three entries "#1250: …" and "#1248 in the change of #1250") to read every non-Float reading from the exact digits, to accept big whole constants in a 48.16 context, and to fix #1248 in the same change. Facts: `reports/1250-facts.md`; `rounds/literals/1248-analysis.md` in the decisions repository.

## What Changes

- **A fixed-point reader** beside `exprarith_dec_ffp` (`programs/blitz2/src/exprarith.c`): the digit string `fetchdec` already records since #1239 (`decsig`, `decdropped`, `decrest`, fraction digits, exponent) to a 48.16 value cut down (magnitude cut, the minus is an operator), with flags for "beyond 48 signed integer bits" and "not exact in 16.16". Host-tested.
- **The exact Quick reading** (fix of the original's inaccuracy, kind F, `fixed-orig = 1250`): `quickconst`/`consttype2` (assignment, `.q` parameters, `Data.q`), the typing pass (`p5constleaf`, the Quick value of a constant in `eval.c`/`exprtyping.c`), folding, the #1188 Byte sizing and `Data.b` take the exact value instead of the FFP value cut down. The Float reading stays the FFP value (#1239). The #1070 clamp (`32767.9999` under a Quick) gives way to the general rule: a literal of 32768 and more under a Quick destination saturates (`$7FFFFFFF`, `$80000000` negated), as the #1070 tests pin.
- **48.16 constants** (extension, `extension = 1250`): a point literal of 32768 and more, and a whole literal beyond the Long range (up to ±2^47), beside a Quick-class operand of `+ - * /` or `Mod`, in a comparison with one, or as a `Case` of a 48.16 `Select`, is a 48.16 constant of its written value (`2147483648..4294967295` there the positive value). `r.l=q*5368709117` is accepted (the 48.16 product as the variable form). The emitter for 48.16 constant pairs exists (#1220); the typing pass gets a carrier for the exact 48.16 value of a constant.
- **#1248** (own commit, after #1250): a whole literal whose reading carries, or that is beyond the Long range outside a 48.16 context (`r.l=`, `#c=`, `Data`, `Dim`, `CNIF`, the pass off), is "Numeric Over Flow" in BB2 and AB3 mode; `2147483648..4294967295` stay the Long bit pattern there.
- **Tests**: bug-orig tests of #1250 (Quick literal values) with `fixed-orig = 1250`, extension tests of the 48.16 constants with `extension = 1250`, the #1248 bug-orig tests (REPRODUCED first, then `fixed-orig = 1248`); the tests that pin today's values are changed with their fix (list in design.md); `sel_big` back to the written constants.
- **Docs**: kind-F entries for #1250 and #1248 in `docs/blitz2/deviations.md`, a row in `docs/ab3/variant.md` (AB3 mode reads like the original and AmiBlitz3 v3.14.0, the port exactly), `docs/blitz2/expression-types.md`.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: MODIFIED "A whole constant takes its smallest type" (beyond the Long range: a 48.16 constant in a 48.16 context, else "Numeric Over Flow"), MODIFIED "A constant with a point is read by its operands" (the Quick reading is the exact value cut down; 32768 and more beside a Quick a 48.16 constant); ADDED "A Quick literal under a Quick destination saturates beyond the Quick range".

## Impact

- `programs/blitz2/src/exprarith.c`/`.h`, `libcall.c`, `eval.c`, `exprtyping.c`, `exprfold.c`; `tools/lib/exprmatrix/model.c` (the matrix model follows the rule); host tests `test_exprarith`, `test_exprtyping`, `tools/tests/test_exprmatrix_model.cpp`.
- Changed results (named with `-DPREV_INTENDED` and in the commit messages): blitz2 and blitz2-ab3 as programs; the executables of tests with an inexact Quick literal (16 in `tests/`, 2 in `tests/corpus` by the scan's upper bound) and of the tests changed for the 48.16 constants and #1248. By the scan no CD (724) or Aminet (261) source changes. No library file changes.
- AB3 mode: the same reader (decisions of 2026-12-03); it deviates from AmiBlitz3, named in `docs/ab3/variant.md`; the oracle preset checks that no `tests/ab3` value moves unexpectedly.

## Not in scope

- The Float reading (stays the FFP value, #1239's rule).
- Rounding to the nearest 1/65536 (decided: cut down).
- `#c=` constants beyond the Long range (a constant is one ULONG in `struct label`), `Data`, `Dim`, `CNIF` as 48.16.
