/*
 * ffp.h - Motorola fast floating point as the Kickstart ROM's
 * mathffp.library 40.1 computes it, in C with 32- and 64-bit integers (no
 * __int128: the same source is built for the 68000 as the port's
 * mathffp.library, tools/mathffplib).  Every result and its condition codes
 * equal the ROM's on the reference data tests/data/ffp-rom-reference.bin
 * (tools/ffpref; the host test tools/tests/test_ffp.cpp); the rules were
 * read from those data, not from the ROM's code.
 *
 * An FFP number: mantissa in bits 31-8 (bit 31 set, unless the number is
 * 0), sign bit 7, exponent bits 6-0 (excess 64); the value is
 * mantissa / 2^24 * 2^(exponent - 64).  A number whose mantissa is 0 is 0.
 *
 * The ROM's rules the functions follow:
 *   add, sub  the operand of the smaller magnitude is shifted right by the
 *             difference of the exponents (its bits below the 32 lost); a
 *             difference of 24 or more gives the larger operand unchanged;
 *             the sum or difference is rounded (+$80, the low byte cleared)
 *             before it is normalised
 *   mul       the 48-bit product's top 32 bits (one more after a shift of
 *             1) rounded; the exponent overflows before the normalising
 *             shift is counted
 *   div       the quotient in two 16-bit steps by the divisor's top 16 bits
 *             (the first corrected by the whole divisor, the second with the
 *             remainder's low 16 bits dropped; a second step whose quotient
 *             would not fit 16 bits gives 0), then rounded; a dividend
 *             mantissa at least the divisor's is halved first, and when that
 *             raises the exponent to 128 the sign of the overflow is the
 *             quotient's sign changed by the dividend's
 *   overflow  $FFFFFF7F with the sign, V set
 *   underflow an exponent below 0 gives 0; an exponent of 0 gives 0 for a
 *             positive result and stays for a negative one (an invalid
 *             number, as the ROM returns it), except in div after the halving
 *             (exponent below 0 before it: 0)
 *   fix       towards 0; beyond the range $7FFFFFFF (V, C) or $80000000
 *             (Z, V)
 * Division by 0: the ROM traps (divide by zero); ffp_div gives the overflow.
 *
 * Condition codes (cc, may be NULL): FFP_N, FFP_Z, FFP_V, FFP_C as the ROM
 * leaves them (X is not given).
 */
#ifndef FFP_H
#define FFP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief An FFP number (the 32 bits as above). */
typedef struct {
    uint32_t bits;
} ffp_t;

/** @brief The condition code bits of *cc. */
enum { FFP_C = 1, FFP_V = 2, FFP_Z = 4, FFP_N = 8 };

/** @brief SPFlt: v as FFP number (rounded). */
ffp_t ffp_flt(int32_t v, unsigned *cc);
/** @brief SPFix: f towards 0 as whole number (out of range: see above). */
int32_t ffp_fix(ffp_t f, unsigned *cc);
/** @brief SPNeg: -f (0 stays 0). */
ffp_t ffp_neg(ffp_t f, unsigned *cc);
/** @brief SPAbs: f without its sign bit. */
ffp_t ffp_abs(ffp_t f, unsigned *cc);
/** @brief SPAdd: a + b. */
ffp_t ffp_add(ffp_t a, ffp_t b, unsigned *cc);
/** @brief SPSub: a - b (the LVO's d0 - d1). */
ffp_t ffp_sub(ffp_t a, ffp_t b, unsigned *cc);
/** @brief SPMul: a * b. */
ffp_t ffp_mul(ffp_t a, ffp_t b, unsigned *cc);
/** @brief SPDiv: a / b (the LVO's d0 / d1). */
ffp_t ffp_div(ffp_t a, ffp_t b, unsigned *cc);
/**
 * @brief SPCmp with a in d1, b in d0: 1 if a > b, -1 if a < b, 0 if equal;
 *        the condition codes as a compare of b with a (GT: b > a).
 */
int ffp_cmp(ffp_t a, ffp_t b, unsigned *cc);
/** @brief SPTst: 1, -1 or 0 by the sign of f. */
int ffp_tst(ffp_t f, unsigned *cc);
/** @brief SPFloor: the largest whole number not above f. */
ffp_t ffp_floor(ffp_t f, unsigned *cc);
/** @brief SPCeil: the smallest whole number not below f (-floor(-f)). */
ffp_t ffp_ceil(ffp_t f, unsigned *cc);

#ifdef __cplusplus
}
#endif

#endif
