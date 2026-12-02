# Design

## Context

modlib's Word/Byte `Mod` (`domodword`, assembler in `libs/acidlibs/modlib.c`) and Quick `Mod` (`domodquick`, C via `mod_w`) compute `EXT.l d0 : DIVS.W d1,d0 : SWAP d0` plus the floor fix-up. `DIVS.W` overflows in exactly one Word case: dividend -32768, divisor -1 (quotient 32768). On overflow the 68000 leaves `d0` unchanged (the extended dividend `$FFFF8000`) and sets the V flag. See proposal.md for the bug (#1237).

Constraint: the compiler reads only the low word of a Word result — the original itself leaves the quotient in the high word (`domodq` "now a word", blitz2.s:9459) and widens with its own code (expression-types: a whole operation is computed one step wider). The routine's documented contract ("remainder in the low word, the quotient in the high word") and the library vectors (`systest_mathstr.txt`) do observe the high word, so the fix keeps the contract.

The compiler also models the library: `modword` in `programs/blitz2/src/exprarith.c` (DIVS.W with an overflow keeping `d0`) serves `exprarith_whole` (Byte/Word Mod) and `exprarith_qmod_today` (`exprfold.c`, a Quick constant Mod); the expression-matrix model (`tools/lib/exprmatrix/model.c`, `lib_modw`) does the same.

## Goals / Non-Goals

**Goals:**
- Remainder 0 for `-32768 Mod -1` on Word and Quick, matching every other divisor of -1.
- No measurable cost on the normal (non-overflow) path.
- One fix commit per `testing/bug-fix-workflow` (code + `fixed-orig = 1237` test + deviations entry + `Fixes #1237`).

**Non-Goals:**
- A general DIVS-overflow guard in other libraries (2dlib, polylib) — separate issues.
- Changing `domodlong`/`domodfloat` (unaffected: the DIVU path on magnitudes gives 0 for Long -2^31 Mod -1).

## Decisions

1. **Handle the overflow case explicitly (option A), not a wider division.** Alternatives considered: (B) divide in Long (`DIVS.L` after extending both operands) — a new, slower path for a case that never occurs in normal data; (C) magnitude arithmetic like `domodlong` — much more code on a hot path. Option A touches only the rare path: one not-taken `bvs.s` (8 cycles on the 68000) in the assembler, one comparison in the C path.
2. **Assembler (`domodword`):** after `divs.w d1,d0` insert `bvs.s .Loverflow`; the overflow label does `swap d0 : clr.w d0` and returns (`$FFFF8000` becomes `$80000000`: remainder 0 in the low word, the quotient 32768 wrapped to 16 bits in the high word, as DIVS would leave it). The V flag is set exactly on the -32768/-1 overflow, so no operand test is needed.
3. **C (`mod_w`, `domodquick`):** the V flag is not visible in C, so test the operands instead: a divisor of -1 always has remainder 0, and it is the only overflow case — `if ((WORD)divisor == -1) return (ULONG)(UWORD)-(WORD)acc << 16;` before `bl_divs_w` (remainder 0, the quotient wrapped to 16 bits in the high word; for every dividend but -32768 the value the division path gives). One comparison.
4. **`swap d0 : clr.w d0` (not `clr.l d0`)** on the overflow path: the high word is then the quotient wrapped to 16 bits (`$8000`), so the documented contract ("the quotient in the high word") stays true; the cost differs from `clr.l` by a few cycles on a path that is taken only for this one case. The `Fixed (#1237)` comment and the routine documentation say that on this overflow the high word is the wrapped quotient.
5. **Compiler models:** `modword` (exprarith.c) and the matrix model's `lib_modw` are changed with the library to model the overflow path (remainder 0). A constant `-32768` is probably Long class under the operand-only typing, and a Long Mod is not folded (`exprfold.c`), so the fold may never see this case; task 1.3 determines it, and the host tests (`test_exprarith`, `tools/tests/test_exprmatrix_model.cpp`) get the case either way.
6. **Quick path of the test:** in BB2 mode a Quick Mod is compiled by `p5qmod` (in `programs/blitz2/src/eval.c`): inline DIVU on magnitudes, no overflow, so `q1.q=-32768 : q2.q=-1 : rq.q=q1 Mod q2` probably gives 0 already and does not test `domodquick`. Task 2.1 finds whether `domodquick` ($D403) is still reached from a Blitz program (candidates: the operator table `eval.c` `domodq`, `tokuse(modquick)` `eval.c`). If it is, the Blitz test covers that path; if not, the test of the C path is the `[orig]`/`[fixed #1237]` pair in `libs_emulator` (D-019). In either case the library vectors for `domodword` and `domodquick` are added, since the library routine itself changes; a Quick Blitz case stays only as a check of the value, not as the test of the fix.
7. **Test:** keep the existing Word cases, add a Long case (`-2147483648 Mod -1` gives 0: the claim about `domodlong` is tested, not assumed), a constant case, set `fixed-orig = 1237`; the `[deviations]` sections stay as the record of the CD's (-2) and the old port's (-1) values. No `.orig` file: the test is in the basic-test-runner model (`testing/bug-orig`: the recording target writes none for it).

## Risks / Trade-offs

- [Risk] A future reader mistakes the quotient in the high word for observable → Mitigation: the `Fixed (#1237)` comment states that the compiler reads only the low word of a Word result while the routine keeps its contract.
- [Risk] The added `bvs.s` costs cycles in a hot path → Mitigation: one not-taken short branch (8 cycles; the Word Mod statement has a budget of 253 cycles in `tests/perf/budgets.txt`, `bmath.wmod`, and DIVS.W alone takes up to 158); the perf preset (`ctest --preset perf`) must stay within `tests/perf/budgets.txt`.
- [Trade-off] The fix deviates from the original (-2) deliberately (D-003): documented as kind F in `docs/libs/deviations.md`, site row with severity 5.

## Open Questions

- Whether AB3 mode with this repository's libraries needs its own test case for #1237 depends on the analysis of D-030 (running).
- Whether a constant expression reaches the Word fold with -32768 and -1 (task 1.3), and whether `domodquick` is reached from a Blitz program (task 2.1).
