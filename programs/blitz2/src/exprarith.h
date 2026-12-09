/*
 * exprarith.h - the arithmetic of the formats blitz2 computes in (OpenSpec
 * changes expr-tree-5-operand-typing and type-system-rework): whole
 * numbers as the code computes them, 16.16 as the routines (qmul, qdivide
 * with its last bit), 48.16 on int64_t, the casts between them with their
 * overflow and the conversions of the rework (a Quick saturated, a Float
 * to a whole number and a Quick), and the routines of #1178 (mixmult,
 * qqmult, lqdiv, longdiv's division by 0).  Bit for bit what the 68k code
 * gives with the port's libraries, so that the compiler's constant
 * folding and the emulator tests of the code blitz2 emits for these
 * operations have one oracle; the host test
 * (programs/blitz2/tests/host/test_exprarith.cpp) checks it against the
 * matrix model's values (tools/lib/exprmatrix, EM_RULES_TSR and the
 * port's rules before the rework, EM_RULES_PORTNOW).
 *
 * The values: a whole number as an int32_t of the register that holds it
 * (a Byte or a Word as its low word, sign-extended: the byte path
 * computes in words, and a conversion of a Byte to a Long takes that
 * word; shown as a Byte, a Byte is its low byte);
 * a 16.16 value as the int32_t of its bits (value * 65536); a 48.16 value
 * as the int64_t of its bits (D1:D0, value * 65536).  The operators are
 * exprtype.h's ETO_*: + - * / Mod.
 *
 * Pure C99 without the compiler's globals or AmigaOS headers: blitz2
 * (the compiler only, not the libraries) and the host test compile it.
 */
#ifndef EXPRARITH_H
#define EXPRARITH_H

#include <stdint.h>

#include "exprtype.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What happened besides the value (the flags argument, ORed in). */
enum {
    EXA_TRAP = 1,               /* the CPU's division trap: a Byte or Word / by 0, a Byte, Word,
                                   Quick or 48.16 Mod by 0; the value is then the dividend */
    EXA_DIV0 = 2,               /* a division by 0 with a defined value: the largest number with
                                   the dividend's sign (ldivlib, #200; a 48.16 quotient: the
                                   wanted type's, exprarith_q48_div0) */
    EXA_OVF = 4,                /* the result does not fit its format: it wrapped */
    EXA_INEXACT = 8             /* exprarith_dec_q48: the value is not a multiple of 1/65536 */
};

/** @brief A whole-number operation as today's code computes it.
 *
 * t is the type of both operands (ET_BYTE, ET_WORD, ET_LONG); the result
 * is in the type the handler gives (exprtype_optype: a Byte + or * a
 * Word, a Word + or * a Long, else t): + and * of Bytes and Words as
 * add.w (a Word sum taken as a Long after ext.l, so 20000+20000 is
 * -25536) and muls.w, / as DIVS.W (an overflow leaves the dividend) and
 * Long's ldivide, Mod as domodword and domodlong (the floor Mod: the
 * divisor added to a remainder that is not 0 and of the other sign,
 * #1197), * of Longs modulo 2^32.  A Byte or Word division or Mod by 0
 * traps (EXA_TRAP); a Long division by 0 is ldivide's value, the largest
 * number with the dividend's sign (#200, EXA_DIV0), a Long Mod by 0 the
 * dividend (the decision of 2026-11-30, "division and Mod by a run-time 0
 * after review 1": the originals' values). */
int32_t exprarith_whole(unsigned op, unsigned t, int32_t a, int32_t b, unsigned *flags);

/** @brief A 16.16 operation, the routines of the 16.16 code:
 *         + and - modulo 2^32, * as qmul (the product of the magnitudes,
 *         its low 16 bits cut, the sign applied), / as qdivide (48 steps:
 *         its last bit; a divisor 0 the largest number with the
 *         dividend's sign, EXA_DIV0, #200), Mod the exact floor Mod (the divisor added to
 *         a remainder that is not 0 and of the other sign, #1197; a
 *         divisor 0 traps). */
int32_t exprarith_q16(unsigned op, int32_t a, int32_t b, unsigned *flags);

/** @brief Today's Quick Mod (domodquick): the whole parts by DIVS.W, the
 *         result a Word (a divisor whose whole part is 0 traps). */
int32_t exprarith_qmod_today(int32_t a, int32_t b, unsigned *flags);

/** @brief A 48.16 operation: + and - modulo 2^64; * the exact product cut
 *         towards zero to 1/65536; / the exact quotient cut towards zero
 *         to 1/65536 (a divisor 0: EXA_DIV0 and exprarith_q48_div0's
 *         value under a wanted Long); Mod the exact floor Mod (#1197; a
 *         divisor 0 traps as a Quick Mod: EXA_TRAP, the dividend
 *         returned). */
int64_t exprarith_q48(unsigned op, int64_t a, int64_t b, unsigned *flags);

/** @brief The value of a 48.16 division of a by 0 under the wanted type
 *         want (ET_BYTE, ET_WORD, ET_QUICK; anything else a Long or none):
 *         the largest value of the wanted type with a's sign (+ for 0) as
 *         a 48.16 value: a Quick +-$7FFFFFFF as 16.16 bits (as qdivide),
 *         a Word +-32767, a Byte +-127, a Long or none +-$7FFFFFFF
 *         (compilerlib's q48divq, q48divw, q48divb, q48div; the decision
 *         of 2026-11-30, "division and Mod by a run-time 0 after review
 *         1", as Q4 of 2026-11-27). */
int64_t exprarith_q48_div0(int64_t a, unsigned want);

/** @brief exprarith_q48 with * and / cut down to 1/65536 instead of
 *         towards zero: a 48.16 product or quotient under a wanted Byte,
 *         Word or Long (the consumer ETC_FLOOR), whose value is rounded
 *         down once (#1221); the other operations as exprarith_q48. */
int64_t exprarith_q48_down(unsigned op, int64_t a, int64_t b, unsigned *flags);

/** @brief The fast path of a 48.16 operation: v is narrow, its high 32
 *         bits the sign extension of its low 32 bits (a 16.16 value). */
int exprarith_narrow(int64_t v);

/** @brief The product a * b into *r; 1 = it does not fit 64 bits (*r then
 *         wrapped), as __builtin_mul_overflow.  One function, not inlined,
 *         for the exact arithmetic of the constant folding (gcc inlines
 *         the 64-bit overflow check, a long sequence on the 68000). */
int exprarith_mulovf(int64_t a, int64_t b, int64_t *r);

/** @brief The casts.
 *
 * whole -> 48.16 and 16.16 -> 48.16 are exact; 48.16 -> 16.16 keeps the
 * low 32 bits; 48.16 -> a whole number rounds down (floor) or towards
 * zero (trunc: the mirror of compilerlib's routine, for its library
 * test) and keeps the bits of the type t (ET_BYTE, ET_WORD, ET_LONG);
 * 16.16 -> a whole number rounds down (the whole part, as
 * today's conversion); whole -> 16.16 shifts the value into the high
 * word.  EXA_OVF where the value does not fit. */
int64_t exprarith_whole_q48(int32_t v);
int64_t exprarith_q16_q48(int32_t v);
int32_t exprarith_q48_q16(int64_t v, unsigned *flags);
int32_t exprarith_q48_floor(int64_t v, unsigned t, unsigned *flags);
int32_t exprarith_q48_trunc(int64_t v, unsigned t, unsigned *flags);
int32_t exprarith_q16_floor(int32_t v, unsigned t, unsigned *flags);
int32_t exprarith_whole_q16(int32_t v, unsigned *flags);

/** @brief The conversions of OpenSpec change type-system-rework (task 4.3,
 *         compilerlib's q48sat, f2l and f2q).
 *
 * exprarith_q48_quick: a 48.16 value as a Quick, saturated: $7FFFFFFF
 * above the Quick range, $80000000 below it (design.md P2); the value is
 * already in 1/65536.
 *
 * The Float is Motorola FFP as mathffp keeps it: the mantissa in bits
 * 31-8 (bit 31 set unless the value is 0), the sign in bit 7, the
 * exponent in bits 6-0 (excess 64); the value is mantissa / 2^24 *
 * 2^(exponent - 64), 0 when the mantissa is 0.
 *
 * exprarith_ffp_whole: cut towards zero (as mathffp's SPFix in the Long
 * range), the bits of the type t kept (as keep: a Byte and a Word as the
 * low word, sign-extended); beyond the Long range the value cut towards
 * zero wraps to its low 32 bits (I8 A+C), where SPFix saturates.
 *
 * exprarith_ffp_quick: cut towards zero to 1/65536 (the decision of
 * 2026-11-30, "review 1's questions"), saturated as
 * exprarith_q48_quick.  A mantissa with bit 31 clear (not mathffp's
 * form) gives the exact value here as well; compilerlib's f2q saturates
 * such a value when its exponent is 16 or more (excess 64: 80), where a
 * mantissa with bit 31 set is at least 32768.
 *
 * EXA_OVF where the value does not fit (it saturated or wrapped). */
int32_t exprarith_q48_quick(int64_t v, unsigned *flags);
int32_t exprarith_ffp_whole(uint32_t f, unsigned t, unsigned *flags);
int32_t exprarith_ffp_quick(uint32_t f, unsigned *flags);

/** @brief The routines of a Quick under a Long type so far (#1178,
 *         libs/compilerlib and ldivlib): a and b Longs or Quicks (aq, bq:
 *         the operand is a Quick), the result a Long: + - * rounded down
 *         (mixmult, qqmult), / towards zero (lqdiv, longdiv); a divisor 0
 *         the largest number with the dividend's sign (+-$7FFFFFFF; a
 *         Quick divided by a Long +-32767, longdiv's quotient taken as a
 *         Quick).  Results modulo 2^32. */
int32_t exprarith_mixed(unsigned op, int32_t a, int aq, int32_t b, int bq, unsigned *flags);

/** @brief A decimal number as the nearest FFP value (#1239: a literal
 *         with a point or an exponent that the original's path cannot read
 *         exactly).
 *
 * The value is sig * 10^dexp; rest: a digit dropped behind sig was not 0
 * (the value is a little above).  Computed in integers, without floating
 * point: sig normalized to 64 bits, |dexp| steps of * 10 (the top 64 bits
 * of the product) or / 10 (the low bits from the remainder), then rounded
 * to the 24 bits of the mantissa as mathffp's SPFlt rounds a Long: a value
 * from the midpoint of two Floats up to the larger one (measured with the
 * Longs 16777217 and 16777219, blitz2 2.10 and the port alike).  Under
 * that rule the rest bit cannot change the result; a truncation per step
 * can miss the nearest value only within about |dexp| * 2^-63 of a
 * midpoint (a midpoint itself is reached exactly).  The value 0 and one
 * below the smallest Float ($80000000, 2^-65) are 0 (as the original's
 * division gives); one above the largest Float ($FFFFFF7F) sets EXA_OVF
 * and returns $FFFFFF7F.  The result is never negative (a minus is a
 * unary operator). */
uint32_t exprarith_dec_ffp(uint64_t sig, int dexp, int rest, unsigned *flags);

/** @brief An exact rational n/d as the nearest FFP number (the conversion of
 *         a folded Float-class constant at its consumer).
 *
 * Rounded once, by the rule of exprarith_dec_ffp (mathffp's SPFlt: a value
 * from the midpoint of two Floats up to the larger one), in 64-bit
 * integers: the quotient's bits are divided out one by one until 64 of
 * them are known, the bits behind them cut (they cannot carry a value past
 * a midpoint, which the 64 bits reach exactly).  The sign is that of n/d
 * (the FFP sign bit $80; 0 has none).  0 for n or d 0 and below the
 * smallest Float; above the largest Float EXA_OVF and $FFFFFF7F. */
uint32_t exprarith_q_ffp(int64_t n, int64_t d, unsigned *flags);

/** @brief A 48.16 value as an FFP number by the rule of floatquicklib's
 *         qutofl (compilerlib's q48tof).
 *
 * v is the value * 65536 (any int64_t: the whole 48.16 range, -2^47 to
 * 2^47 - 2^-16).  The magnitude is rounded to the 24 bits of the
 * mantissa, up from the midpoint (the rounding bit alone decides),
 * except where the rounding bit is a fraction bit and no fraction bit
 * inside the mantissa is set: then the value is cut (the original's sum
 * of the Float of the whole part and the Float of the fraction, which
 * gives the whole part alone where the fraction lies below its
 * mantissa).  The sign is applied after the rounding.  For a Quick value
 * sign-extended these are the bits of qutofl; 0 is 0, 1/65536 is
 * $80000031.  Every 48.16 value fits a Float: no flags. */
uint32_t exprarith_q48_ffp(int64_t v);

/** @brief A decimal number as a 48.16 value cut down (#1250: the reading
 *         of a literal as a Quick or a 48.16 constant).
 *
 * The value is whole + frac / 10^fracdigits (fracdigits 0 to 16: the first
 * fraction digits, after the exponent moved the point); rest: a digit
 * behind them was not 0.  The result is the value * 65536 cut down
 * (rounded towards zero: the value is never negative, a minus is a unary
 * operator).  The 16 fraction digits are enough for the cut: a multiple
 * of 1/65536 has at most 16 fraction digits, so none lies between the
 * value cut at the 16th digit and the value itself.  Computed in
 * integers, without floating point.  EXA_INEXACT: the value is not a
 * multiple of 1/65536 (not exact in 16.16 or 48.16); EXA_OVF: the whole
 * part is 2^47 or more, beyond 48 signed integer bits (the result is
 * then 0). */
int64_t exprarith_dec_q48(uint64_t whole, uint64_t frac, int fracdigits, int rest, unsigned *flags);

/** @brief A literal as the compiler reads it (exprarith_lit_conv). */
struct exprarith_lit {
    int point;                  /* written with a point or an exponent */
    int quick;                  /* with a point: Quick class (its written value exact in 16.16), read
                                   by its digits; else Float class, read as its FFP value */
    int qset;                   /* q is set */
    int64_t q;                  /* with a point: its written value as 48.16, the magnitude cut down
                                   to 1/65536 (#1250, exprarith_dec_q48) */
    uint32_t ffp;               /* with a point: its FFP value (exprarith_dec_ffp) */
    uint32_t whole;             /* without a point: its Long */
};

/** @brief A literal under a run of minus signs (neg: an odd number of
 *         them) as the value of its consumer's type want (ET_BYTE ..
 *         ET_FLOAT), when the program is compiled): the value the run-time
 *         conversion of the literal gives, without the conversion.
 *
 * To a Quick a literal with a point is its written value read from its
 * digits (q), negated; a whole one its Long, negated, as the integer part.
 * To a Float a literal with a point is its FFP value, the sign bit flipped
 * by the minus (as SPNeg: 0 stays 0); a whole one its Long, negated, as
 * SPFlt converts it.  To a Byte, Word or Long a literal with a point of
 * Float class is its FFP value, negated, cut towards zero (f2l); one of
 * Quick class its written value, negated, rounded down (as a Quick is
 * converted to a whole number); a whole one its Long, negated, the bits
 * of the type kept.  A minus negates in 32 bits.
 *
 * Returns 1 with the value in *v (a Byte or Word sign-extended, a Quick
 * its 16.16 bits, a Float its FFP value) where the value fits want, so
 * that no conversion could have saturated, wrapped or raised an overflow
 * error of runtime error checking; else 0, *v unchanged: the conversion
 * stays in the code.  A literal with a point without q under a Quick is
 * 0 as well. */
int exprarith_lit_conv(const struct exprarith_lit *k, int neg, unsigned want, uint32_t *v);

#ifdef __cplusplus
}
#endif

#endif
