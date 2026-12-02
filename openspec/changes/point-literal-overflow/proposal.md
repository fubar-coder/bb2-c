# Proposal

## Why

Issue #1239 (bug-orig, compile error): `fetchnum`/`fetchpoint` refuse a number written with a point or an exponent with "Numeric Over Flow" when its whole part is 8388608 (2^23) or more (`r.l=2147483647.0`, `8388608.0`, `9000000e1`), although the value is in the range of a Float. The same `$800000` check refuses a fraction whose digits read as a whole number are 8388608 or more (`3.14159265`, `2.147483647e9`); by the user's decision of 2026-12-02 (`tasks/decisions.md`, "#1239: the fraction limit and whole parts from 2^32") #1239 covers both checks. Both limits exist only because the digits go to FFP through a Long and `SPFlt`, which is exact below 2^24. The bug is fixed deliberately (D-003); the four tests `tests/bug-orig/compiler/compiler-point-literal-overflow*` are REPRODUCED today.

Removing the checks alone is not enough: `fetchdec` checks the shifts but not the carry of its last add (as the original), so a whole part from 2^32 wraps silently (`4294967296.0` compiles today to 0.0), and the divisor of a fraction with 10 or more digits wraps too (`0.0000000001` compiles today to about 7.09e-10). By the same decision a number with a point or an exponent is read exactly and rounded to the nearest FFP value; "Numeric Over Flow" stays only beyond the range of a Float.

## What Changes

- **`programs/blitz2/src/libcall.c`** (`fetchnum`, `fetchpoint2`, `fetchfrac`, `fetchdec`, `dothee`): besides the Long it builds today, `fetchdec` keeps the written digits exactly (the leading significant digits in 64 bits, a count of the digits beyond them and whether one of those was not 0). A number with a point or an exponent that the original path cannot read exactly (a whole part of 8388608 or more or one that carried, a fraction of 8388608 or more, a fraction of more than 9 digits) is converted from these digits and its exponent to the nearest FFP value; every other literal keeps the original path and its FFP value bit for bit. A number without a point or an exponent is unchanged (its overflow check stays where it is decided, with the same message on the same line).
- **`programs/blitz2/src/exprarith.c`/`.h`**: a new host-testable conversion of a decimal value (significant digits, decimal exponent, sticky digit) to FFP, nearest, "Numeric Over Flow" above the largest FFP value, 0 below the smallest (as the old path's division gives).
- The `BUG(orig) (#1239)` comments become `Fixed (#1239)`.
- **Tests**: the four bug-orig tests get `fixed-orig = 1239` (their header texts corrected: `2.147483647e9` is refused by the original too) and further cases: a long fraction (`3.14159265`, `3.1415926535`), a fraction beginning with the point (`.123456789`), a whole part from 2^32 (`4294967296.0`, `5000000000.0`), the largest whole part a Float holds and one beyond it ("Numeric Over Flow"), the tie of two FFP values, a fraction with 10 or more digits and leading zeros (`0.0000000001`); host test cases of the conversion in `test_exprarith`.
- **Docs**: a kind-F entry in `docs/blitz2/deviations.md`; `TODO.md` entry of #1239 ticked.
- **Commit**: one fix commit with code, tests and deviations entry, `Fixes #1239`, the changed results named.
- **Coordinator steps**: title and text of #1239 corrected (both checks, `2.147483647e9` is refused, the wraps); a new original-bug issue for the wrap of a whole-number literal from 2^32 (`r.l=4294967296` is 0), with its bug-orig test, outside this change; site row and fix-overview row; label `fixed-in-port`.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: ADDED requirement "A number with a point or an exponent is read up to the range of a Float" — its value rounded to the nearest FFP value, "Numeric Over Flow" only beyond the largest Float; an intended deviation from the original (kind F, #1239).

## Impact

- `programs/blitz2/src/libcall.c`, `programs/blitz2/src/exprarith.c`/`.h`, `programs/blitz2/tests/host/test_exprarith.cpp`; `tests/bug-orig/compiler/compiler-point-literal-overflow*.test.{bas,toml}`; `docs/blitz2/deviations.md`; `TODO.md`. blitz2 and blitz2-ab3 share the reader, so both modes change.
- Changed results, named with `-DPREV_INTENDED` and in the commit message: blitz2 and blitz2-ab3 themselves (programs, checked by the tests), the executables of the tests that compile now and of any test or corpus source with a literal that wrapped before (task 1.1 finds them; the CD's 724 and Aminet's 261 sources have no whole part of 8388608 or more, the fraction and the wraps are counted in task 1.1). Every other result byte-identical to the previous commit.
- TED: not affected (it tokenises numbers as text).

## Not in scope

- The wrap of a whole-number literal from 2^32 (`r.l=4294967296` is 0): a new issue of its own (decision of 2026-12-02), not fixed here.
- The exponent limit of 18 (`1e19` and `1e-19` are refused by `getsign`, the latter although a Float holds it): not part of #1239.
- The value of a Float beyond the Long range under a Long destination (`r.l=1e10`): unchanged, the conversion of #1234.
