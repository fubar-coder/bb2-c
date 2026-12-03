# Design

## Context

blitz2 reads a decimal number in `programs/blitz2/src/libcall.c` (blitz2.s 1.95 `fetchnum` ff., around line 10713):

- `fetchdec` adds the digits into the Long `numval` (`numval*10 + digit`, by shifts and adds); only the shifts are checked (`bcs overerr`), the carry of the last two adds is not, so a value from 2^32 can wrap silently. It also builds the divisor `10^digits` in a Long, unchecked (wraps from 10 digits).
- `fetchnum`: with a point it goes to `fetchpoint` (`cmp.l #$800000,d3 : bcc overerr`, then `fetchpoint2`); with an `e` it applies the same check, converts the whole part with `SPFlt` and calls `dothee`; else `fetchnum2` (a whole number, unchanged by this change).
- `fetchpoint2`: whole part to FFP (`SPFlt`), fraction read by a second `fetchdec` into `numval`, refused when 8388608 or more, then `SPFlt(frac) / SPFlt(divisor) + whole`; an `e` after it goes to `dothee` (`SPMul`/`SPDiv` by `facts[n]`, `n` at most 18, else `overerr` in `getsign`).
- `fetchfrac` (a number beginning with the point, `.25`) enters `fetchpoint2` with a whole part 0.
- The port records the written value for the typing pass (`litwhole`, `litfrac`, `litdigits`, `litexp`; `litinexact` judges whether the value is exact in 16.16, spec "A constant with a point is read by its operands").

The `$800000` checks keep the integer conversions exact (24-bit FFP mantissa) but refuse valid Floats (#1239). See proposal.md for the bug, the decision of 2026-12-02 and the wraps.

Constraint: results stay byte-identical (CLAUDE.md rule 3) except where a change is intended; every literal the original path reads correctly today must keep its FFP value bit for bit, even where that value is not the nearest Float (the old path rounds twice: `SPFlt`, `SPDiv`, `SPAdd`, `SPMul`).

## Goals / Non-Goals

**Goals:**
- A number with a point or an exponent compiles to its value rounded to the nearest FFP value whatever the length of its digits; "Numeric Over Flow" only above the largest FFP value (`$FFFFFF7F`, 9223371487098961920).
- No change to a literal that compiles correctly today, nor to a number without a point or an exponent.
- One fix commit per `testing/bug-fix-workflow` (code, `fixed-orig = 1239` tests, deviations entry, `Fixes #1239`).

**Non-Goals:**
- The wrap of a whole-number literal from 2^32 (`r.l=4294967296`): its own issue (decision of 2026-12-02).
- The exponent limit 18 of `getsign`.
- Re-reading every literal through the exact conversion (it would change the FFP value of literals where the old path's double rounding misses the nearest value: not byte-identical, and not part of #1239).

## Decisions

1. **Two paths, chosen by what the original can read exactly.** The old path stays for a point/exponent number whose whole part is below 8388608 and did not carry, whose fraction is below 8388608 and has at most 9 digits (the divisor fits a Long). Every other point/exponent number takes the new exact path. Alternatives: (B) one exact path for all — rejected, changes existing values (Non-Goals); (C) only drop the checks and convert with `SPFlt` on an unsigned or 64-bit value — rejected: needs the same 64-bit reading anyway, and `SPFlt` is signed (2147483648.0 would become negative), the fraction's divisor still wraps.

   The 9-digit bound: a fraction below 8388608 with 10 or more digits has leading zeros (`0.0000000001`); its divisor wraps today, a silent wrong value. By the decision of 2026-12-02 ("#1239: the divisor wrap of a long fraction") it is part of #1239, so the new path takes it; this changes the value of such literals that compile today (intended, named; task 1.1 counts them in the corpus). Every literal the old path reads keeps its value bit for bit (decision "#1239: the reading of a long number"), although the old path rounds twice and is not always the nearest value (`1.3`: 1.30000007, the nearest is 1.29999995).

2. **One digit string, read alike before and after the point** (decision of 2026-12-02, "#1239: the reading of a long number"). Besides `numval` (built exactly as today), `fetchdec` records in file-static variables the digits of the whole part and the fraction as one digit string with a decimal exponent: the leading significant digits in a `uint64_t` (at most 19), the number of digits beyond them, whether one of these was not 0 (the rest bit), the number of fraction digits, and whether the Long overflowed (a shift that `bcs overerr` would refuse, or a carry of an add). A fraction's digits continue the whole part's digit string (`3.14159265` is the digits 314159265 with the exponent -8). `fetchdec` no longer calls `overerr` itself: the caller decides once the character after the digits is known.
   - Whole number (`fetchnum2` path): an overflowing shift raises "Numeric Over Flow" as today, a carry of an add wraps as today. The error is raised after the last digit instead of at the digit that overflowed; it is the same message on the same line (the compiler reports lines, not columns; task 3.1 adds the error test of the whole-number form).
   - Fraction (`fetchpoint2`): the overflow of the fraction's Long moves it to the new path instead of an error.

3. **The conversion is a host-testable function in `exprarith.c`**, `exprarith_dec_ffp(sig, dexp, rest, &flags)`: the value `sig * 10^dexp` (`rest`: a dropped digit was not 0, the value is a little above) to FFP, the nearest value; `EXA_OVF` above the largest FFP value, 0 below the smallest (`$80000000`, 2^-65). Exact integer arithmetic (decision of 2026-12-02): a normalized 64-bit mantissa with a binary exponent, multiplied by 10 (a 96-bit product of two 32-bit halves, normalized back to 64 bits) or divided by 10 (64-bit quotient, the next bits from the remainder) `|dexp|` times, every dropped bit or remainder ORed into the rest bit; then rounded to 24 bits with the guard bits and the rest bit. No floating point of the host or the target (the 68000 build has no FPU; the result must not depend on the toolchain). A truncation per step costs less than one unit of bit 0 of 64, so a result can miss the nearest value only when the value lies within about `|dexp| * 2^-63` of the midpoint of two FFP values without being on it (a midpoint itself is a finite binary fraction and is reached exactly); in the simulation of 20000 literals of 10 to 25 digits no result missed. `libcall.c` builds `sig` and `dexp` from the digit string and the exponent (`dexp = exponent - fraction digits + digits dropped`), negates nothing (the minus is a unary operator), and calls it.

4. **Rounding of a tie.** The nearest FFP value; a value exactly between two FFP values is rounded as `SPFlt` rounds a Long (so `16777217.0` equals the Float of the Long 16777217, spec scenario "A value between two Floats"). Task 1.2 measures `SPFlt` for 16777217 and 16777219 on the emulator and fixes the tie rule from it; if `SPFlt` does not round to nearest (it truncates), that is reported as a conflict with the spec before going on, not resolved silently.

5. **The typing pass keeps its rule.** `litinexact` judges the written value (exact in 16.16 or not; more than 12 fraction digits after dropping trailing zeros: not exact). For the new path `litwhole` (32 bits) and `litfrac` (32 bits) cannot hold the digits, so `litinexact` is fed from the exact digits instead (`sig`, `dexp`; trailing zeros dropped as today), with the same rule and limits; a whole part from 2^32 is not exact in 16.16 (out of its range), as today's "beyond what this judges: then a Float". So `1.50000000000` (refused today: its fraction overflows the Long) is exact and reads as a Quick beside a Quick, `3.14159265` is a Float. Task 3.3 checks the typing of these literals under Quick, Long and Float destinations and beside a Quick operand.

6. **Error position for a value above the largest Float:** "Numeric Over Flow" at the literal's line, raised after the number is read (as `getsign` does for an exponent above 18).

7. **Tests.** The four bug-orig tests get `fixed-orig = 1239`; their `.bas` header texts are corrected (the claim that `2.147483647e9` compiles is wrong: the fraction check refuses it in the original too). New cases (spec scenarios) go into these tests or a fifth `compiler-point-literal-overflow-frac` (the fraction check), each with a `[deviations."compiler=orig195"]` section ("Numeric Over Flow", or the wrapped value for `4294967296.0` and `0.0000000001`). A whole part above the largest Float is an error check: a test whose expected result is the compile error. Host cases of `exprarith_dec_ffp` in `programs/blitz2/tests/host/test_exprarith.cpp` (exact powers of two, the largest Float, a tie, the sticky digit, overflow, underflow).

## Risks / Trade-offs

- [Risk] Two paths give a literal written in two ways two different FFP values (`2.1474836e9` old path, `2.147483647e9` new path) → accepted: the old path's values are kept by rule 3; both are within an FFP step of the written value. Named in the deviations entry.
- [Risk] Deferring the overflow decision in `fetchdec` changes when the integer form's error is raised → same message, same line; the existing error tests and the error check of `expression-limits` ("the error the previous commit's compiler reports") run in task 3.1.
- [Risk] Literals with wrapped values that compile today change value (`4294967296.0`, `0.0000000001`) → intended (decision of 2026-12-02); task 1.1 lists the sources of the corpus, the CD and Aminet that hold one; their executables go to `-DPREV_INTENDED`.
- [Trade-off] A 64-bit conversion in the compiler (about 80 lines) for a rare literal → host-tested; runs only on the new path.
- [Trade-off] The old path keeps its double rounding (`1.3` is not the nearest value): not part of #1239, kept by decision; the spec says only that the old path's values stay.

## Open Questions

- The tie rule depends on `SPFlt` (task 1.2).

## Findings

- **The tie rule (task 1.2).** `SPFlt` rounds a Long to the nearest Float and a value on the midpoint up (away from zero), whatever the mantissa's last bit: 16777217 is `$80000159`, 16777219 `$80000259`, in blitz2 2.10 and the port alike (`reports/literal-scan.md`). Decision 4 takes this rule; the open question is closed.
- **The rest bit does not change a result.** Under "up from the midpoint" a value is rounded up exactly when it is on or above the midpoint; a dropped digit that is not 0 only makes the value a little larger than the 19 digits kept, and it can lift the value onto or past a midpoint only where that midpoint has more than 19 significant digits (the accepted limit of decision 3), where the sticky bit alone cannot tell either. `exprarith_dec_ffp` keeps the parameter `rest` of the plan and documents that it is not needed; the host test checks that it changes nothing.
- **A fraction of value 0 keeps the old path** (decision 1 refined): the 9-digit bound applies only to a fraction that is not 0, since the original ignores the divisor of a fraction 0 (`.pskip`) and reads such a literal exactly (`1.0000000000` is `$80000041` in both). Taking it to the new path would change no value without an exponent, but could with one (`1.0000000000e-5`: the old path's `SPDiv` against the nearest value), against the rule that a literal the old path reads keeps its value.
- **A fraction's Long can carry too**: `1.4294967296` (its fraction 4294967296 wraps to 0) is 1.0 in the original (task 1.2); it is one of "a fraction of 8388608 or more" of decision 1 (the carry is recorded), now the nearest Float `$B6F9C041`; test `compiler-point-literal-overflow-wrap`.
- **Typing (task 3.3).** A literal of the new path is typed by the same rule as before: `1.50000000000` is exact (a Quick, as `1.5`), `3.14159265` is not; beside a Quick under a Quick or Long destination it is read as a Quick (`$0003243F`, as `3.1415926`), under a Float destination the sum is a Float and the literal its Float (`$C90FDB42`; `3.1415926` there is its own Float `$C90FDA42`).
- **AmiBlitz3** refuses `r.l=99999999999` too, with "Numeric overflow!" (oracle cell of `tests/ab3/model/literal-whole-overflow`).
