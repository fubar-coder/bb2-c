/*
 * div64.h - the 64-bit division of blitz2 (no asm counterpart): one shared
 * core instead of libgcc's four routines __divdi3, __udivdi3, __moddi3 and
 * __umoddi3, which div64.c defines in its place, so that the linker takes
 * them from there.  gcc calls them for every 64-bit / and % of the
 * compiler's exact constant arithmetic (exprtyping.c, eval.c); libgcc's
 * versions are about 4.7 KB on the 68000, the core a fraction of it.  The
 * host test (programs/blitz2/tests/host/test_div64.cpp) checks it against
 * the native arithmetic.
 */
#ifndef DIV64_H
#define DIV64_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief n / d and n % d of unsigned 64-bit numbers: the quotient, the
 *         remainder into *rem (rem may be NULL).  Two numbers below 2^32
 *         are divided in 32 bits; d = 0 then divides by 0 in 32 bits (the
 *         CPU's trap, as libgcc), else gives the quotient of all ones and
 *         the remainder n. */
uint64_t div64_udivmod(uint64_t n, uint64_t d, uint64_t *rem);

/** @brief The libgcc routines (C's / and % of int64_t and uint64_t):
 *         the quotient cut towards zero, the remainder with the sign of
 *         the dividend; INT64_MIN / -1 wraps to INT64_MIN (remainder 0). */
int64_t __divdi3(int64_t a, int64_t b);
int64_t __moddi3(int64_t a, int64_t b);
uint64_t __udivdi3(uint64_t a, uint64_t b);
uint64_t __umoddi3(uint64_t a, uint64_t b);

#ifdef __cplusplus
}
#endif

#endif
