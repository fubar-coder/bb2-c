# Proposal

## Why

Issue #1237 (bug-orig, wrong-result): modlib's `domodword` divides with `DIVS.W`. For `-32768 MOD -1` the quotient 32768 does not fit in a Word, so `DIVS` overflows and leaves `d0` unchanged as the dividend extended (`$FFFF8000`); after the `SWAP` the low word is -1, not the remainder 0. The original gives -2 (its rule adds the divisor to every negative remainder), the port -1 (the floor Mod of #1197). The correct remainder is 0, as for every other divisor that divides -32768. `domodquick` has the same overflow for the whole parts -32768 and -1. The bug is fixed deliberately (D-003); test `tests/bug-orig/libs/modlib-word-min-mod` is REPRODUCED today.

## What Changes

- **`libs/acidlibs/modlib.c`**: the one DIVS overflow case of two Words (`-32768 / -1`) gets the remainder 0:
  - `domodword` (assembler, also `domodbyte`): a `bvs.s` after `divs.w d1,d0` (the V flag is set on DIVS overflow) jumps to a path that returns the remainder 0 with the quotient wrapped to 16 bits in the high word (`$80000000`). One not-taken branch (8 cycles) on the normal path.
  - `mod_w` (C, used by `domodquick`): an explicit test for a divisor of -1 returns the remainder 0 (and the wrapped quotient in the high word) before the division (a divisor -1 always has the remainder 0, and this is the only overflow case).
- **Compiler models**: the fold model `modword` in `programs/blitz2/src/exprarith.c` (used by `exprarith_whole` for a Byte/Word Mod and `exprarith_qmod_today`, which `exprfold.c` uses for a Quick constant Mod) and the expression-matrix model's `lib_modw` in `tools/lib/exprmatrix/model.c` model the library, so they change with it: they model the fixed modlib (remainder 0 for -32768 by -1). Whether a constant expression reaches the Word fold with -32768 and -1 is determined in task 1.3; the fold's result changes only if one does.
  - The `BUG(orig) (#1237)` comments become `Fixed (#1237)`.
- **Test** `tests/bug-orig/libs/modlib-word-min-mod`: `fixed-orig = 1237` in its `ID.test.toml` (the test then runs in `all` and must come out FIXED; its `[deviations]` sections for `libs=cd`/`libs=clib` stay as the documentation of the original's and the old port's values); the test source gets a Long case (`-2147483648 Mod -1` gives 0 through `domodlong`), a case with constants whose value equals the variable form, and a Quick case (`q1.q=-32768 : q2.q=-1 : rq.q=q1 Mod q2` gives 0) as a check of the value; whether a Blitz program reaches `domodquick` at all is determined in task 2.1. The test of the library routines themselves is the `[orig]`/`[fixed #1237]` vectors of `domodword` and `domodquick` with -32768 and -1 in `libs/tests/expected/systest_mathstr.txt` (D-019).
- **Docs**: a kind-F entry in `docs/libs/deviations.md` next to the #1197 entry.
- **Commit**: one fix commit with the code change, the test and the deviations entry, message naming the changed results (modlib's library file in every variant and the executables that link it) and the line `Fixes #1237`.
- **Coordinator steps** (not part of the fix commit): a row on the site's expressions page (`site/src/content/docs/docs/compared-with-original/expressions/index.md`), a row in `site/data/fixoverview.yaml` (severity 5, topic "Numbers & dates", page `expressions`), the label `fixed-in-port` on #1237; the push closes the issue.

## Capabilities

### Modified Capabilities
- `compiler/expression-types`: MODIFIED requirement "Mod takes the sign of the divisor" — a Word `Mod` of -32768 by -1 gives 0 (the DIVS overflow case), an intended deviation from the original (kind F, #1237); the AB3-mode sentence applies when AmiBlitz3's modlib is linked (D-030).

## Impact

- `libs/acidlibs/modlib.c` (the fix), `tests/bug-orig/libs/modlib-word-min-mod.test.{bas,toml}`, `libs/tests/expected/systest_mathstr.txt`, `docs/libs/deviations.md`, the fix commit; `programs/blitz2/src/exprarith.c`, `tools/lib/exprmatrix/model.c` and their host tests (`test_exprarith`, `tools/tests/test_exprmatrix_model.cpp`).
- Changed results, named with `-DPREV_INTENDED` and in the commit message: modlib's library file in every variant (acidlibs, the rwe-1999 and selftest variants) and every executable that links `domodword` or `domodquick`; blitz2 (a program) only if task 1.3 shows that the fold's result changes. Every other result byte-identical to the previous commit.
- The compiler: it reads only the low word of a Word result (the original leaves the quotient in the high word, blitz2.s `domodq` "now a word"), so the fix itself needs no compiler change; the folding models are changed to model the library (above) and the claim that no folded value changes is checked by task 1.3, not assumed.
- AB3 mode: the fix applies in both modes whenever this repository's modlib is linked; only when AmiBlitz3's modlib is linked does that library's value stay (D-030).

## Not in scope

- The same DIVS overflow pattern in 2dlib/polylib (`divs.w` on coordinates; polylib already documents its own overflow case) — separate issues.
- `domodlong`/`domodfloat`: not affected (the DIVU path on magnitudes is expected to give the remainder 0 for Long -2^31 Mod -1; a Long case in the test checks it).
- A general DIVS-overflow guard for every library routine.
