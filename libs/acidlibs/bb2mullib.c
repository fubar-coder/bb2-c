/*
 * bb2mullib - the functions QMulBB2 and LMulBB2: the Quick and Long
 * products of the original Blitz Basic 2 (issue #1036, spec
 * libs/original-products).
 *
 * Since #199 the operator `*` on Long and Quick gives the product modulo
 * 2^32 (Quick: bits 16..47 of the 64 bit product), also when it
 * overflows (lmullib.c).  The original lmullib added the cross products
 * SWAPped instead of shifted by 16, so an overflowing product differed:
 * Long by hi16(ah*bl) + hi16(al*bh), Quick by hi16(ah*bh).  A program
 * that depends on those products (its own generator
 * `seed=seed*69069+1`) gets them back with these functions:
 * `seed=LMulBB2(seed,69069)+1` gives the original's sequence.
 *
 * The routines are the original's longmult and quickmult
 * (bblibsrc/lmullib, Acid Software), instruction for instruction: the
 * same results for every pair of factors, the same cycles as the
 * original's operator (asmcmp_bb2mullib compares them with the CD's
 * lmullib; tests/perf bmath.lmulbb2 and bmath.qmulbb2 measure them).
 * A function, not an operator: the compiler calls it like any library
 * function (the arguments in d0 and d1, one JSR); inside a larger
 * expression it may save its live registers around the call, which it
 * does not around the operator.
 *
 * No init, no finit, no error checks: an overflow is the point, not an
 * error.  Registers: d0 the result, d1 changed, every other register kept
 * (the original's MOVEM of d2-d4).
 */
#include "blitzlib.h"

/* entry points (assembler, defined below) */
void qmulbb2(void), lmulbb2(void);

/* !libheader{#bb2mullib,0,0,0,0} */
BLITZ_LIBHEADER(LIB_bb2mullib, 0, BL_NORET, 0, 0);

BLITZ_AFUNCTION(BL_QUICK);
BLITZ_ARGS(BL_QUICK, BL_QUICK);
BLITZ_LIBS0();
BLITZ_SUBS(qmulbb2, 0, 0);
BLITZ_NAME("QMulBB2", "(Quick,Quick)");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(lmulbb2, 0, 0);
BLITZ_NAME("LMulBB2", "(Long,Long)");

BLITZ_LIBFIN();

/* the sign: d2.w = 0 or -1 after both factors are made positive (the
   original's 'skip and 'skip2; word branches as in its code) */
#define BB2MUL_SIGNS                                                        \
        "   movem.l d2-d4,-(sp)\n"                                          \
        "   moveq   #0,d2\n"                                                \
        "   tst.l   d0\n"                                                   \
        "   bpl.w   1f\n"                                                   \
        "   neg.l   d0\n"                                                   \
        "   moveq   #-1,d2\n"                                               \
        "1: tst.l   d1\n"                                                   \
        "   bpl.w   2f\n"                                                   \
        "   neg.l   d1\n"                                                   \
        "   not.w   d2\n"                                                   \
        "2:\n"

/* the sign applied ('skip3) */
#define BB2MUL_END                                                          \
        "   tst.w   d2\n"                                                   \
        "   beq.w   3f\n"                                                   \
        "   neg.l   d0\n"                                                   \
        "3: movem.l (sp)+,d2-d4\n"                                          \
        "   rts"

/**
 * @brief LMulBB2(a,b): the Long product of the original's longmult.
 *
 * On the magnitudes, the sign applied last: lo(a) * lo(b), plus hi(a) *
 * lo(b) SWAPped, plus lo(a) * hi(b) SWAPped (no hi(a) * hi(b)).  A cross
 * product >= $10000 adds its high word to the low word of the result
 * as well: LMulBB2(196608,30000) = 1603272705, not 1603272704.
 * Products that fit in a Long are a*b.
 *
 * @arg d0 a, the first factor
 * @arg d1 b, the second factor
 * @par Result
 * d0: the product; d1 changed, d2-d7 and a0-a6 kept
 */
BLITZ_ASM_ROUTINE(lmulbb2,
        BB2MUL_SIGNS
        "   move.l  d0,d3\n"
        "   move.l  d0,d4\n"
        "   mulu.w  d1,d0\n"                /* lo(a) * lo(b) */
        "   swap    d3\n"
        "   mulu.w  d1,d3\n"                /* hi(a) * lo(b) */
        "   swap    d3\n"
        "   add.l   d3,d0\n"
        "   swap    d1\n"
        "   mulu.w  d1,d4\n"                /* lo(a) * hi(b) */
        "   swap    d4\n"
        "   add.l   d4,d0\n"
        BB2MUL_END);

/**
 * @brief QMulBB2(a,b): the Quick product of the original's quickmult.
 *
 * On the magnitudes, the sign applied last: the high word of lo(a) *
 * lo(b), plus hi(a) * lo(b), plus lo(a) * hi(b), plus hi(a) * hi(b)
 * SWAPped.  hi(a) * hi(b) >= $10000 adds its high word to the fraction as
 * well: QMulBB2(300,300) is $5F90.0001.
 *
 * @arg d0 a, the first factor
 * @arg d1 b, the second factor
 * @par Result
 * d0: the product; d1 changed, d2-d7 and a0-a6 kept
 */
BLITZ_ASM_ROUTINE(qmulbb2,
        BB2MUL_SIGNS
        "   move.l  d0,d3\n"
        "   move.l  d0,d4\n"
        "   mulu.w  d1,d0\n"                /* lo(a) * lo(b) */
        "   clr.w   d0\n"
        "   swap    d0\n"
        "   swap    d3\n"
        "   mulu.w  d1,d3\n"                /* hi(a) * lo(b) */
        "   add.l   d3,d0\n"
        "   swap    d1\n"
        "   move.l  d4,d3\n"
        "   mulu.w  d1,d4\n"                /* lo(a) * hi(b) */
        "   add.l   d4,d0\n"
        "   swap    d3\n"
        "   mulu.w  d1,d3\n"                /* hi(a) * hi(b) */
        "   swap    d3\n"
        "   add.l   d3,d0\n"
        BB2MUL_END);
