/*
 * floatquicklib - system library 64080 ($D300-$D301): conversion between
 * Quick (16.16 fixed point, signed) and Float (Motorola FFP) (tokens
 * qutofl/fltoqu, blitz2.s equates 135-136, used by the type conversion
 * code, blitz2.s 8638/8679).
 *
 * floattoquick is the original's code of bblibsrc/floatquicklib (binary
 * checked: same as the source), in assembler: all arithmetic by mathffp
 * (a6 = ffplib base), the sign handled outside, on the magnitude:
 *   floattoquick: d0.f -> d0.q = SPFix(x)<<16 | SPFix((x-int)*65536.0)
 * quicktofloat normalises and rounds the 32 bits itself, the bits of the
 * original's float(int part) + float(frac)/65536.0 by mathffp.
 *
 * Registers: the contract of a conversion the compiler calls (qtof2,
 * perf-analysis thunks.md 1.4) is d2-d7/a2-a6; floattoquick also keeps
 * a0-a1 for RIMiscLib, which calls it with both live
 * (analyse-internal-token-callers.md).  d1 is free.  The CCR is not a
 * result (the original leaves the flags of the last mathffp call / BSET).
 *
 * Both are assembler entries in the original's form (user decision
 * 2026-11-15): only d0, d1 and the stack are written, d2 is saved, and
 * mathffp (floattoquick) is called through jsr -xx(a6) with the
 * original's operands, so a0 and a1 stay what the caller had (the ROM's
 * mathffp does not touch them, which the original relies on as well) and
 * no thunk is needed.
 * In C, BLITZ_BASEJSR loaded a0/a1 with 0 for each call and made GCC
 * save d2-d7/a2/a6, a thunk kept a0/a1.
 */
#include "blitzlib.h"

/* entry points (assembler, defined below) */
void quicktofloat(void), floattoquick(void);

/* !syslibheader{#floatquicklib,$d300,$d302,0,0,0,0,$4000} */
BLITZ_SYSLIBHEADER(LIB_floatquicklib, 0xd300, 0xd302, 0, 0, 0, 0, 0x4000);
BLITZ_NULLSUB(quicktofloat, 0, 0, LIB_ffplib, BL_LA6);    /* $D300 qutofl */
BLITZ_NULLSUB(floattoquick, 0, 0, LIB_ffplib, BL_LA6);    /* $D301 fltoqu */
BLITZ_LIBFIN();

#define f65536 0x80000051                       /* 65536.0 in FFP */

/**
 * @brief $D300 qutofl: convert a Quick (16.16 fixed point) to a Float (FFP).
 *
 * Direct (type-system-rework, review 2 option F; the user's decision of
 * 2026-11-30): the magnitude of the 32 bits is normalised (SWAP for a
 * value below $10000, LSL.l #8 below $1000000, then bit by bit) with the
 * exponent counted down from $50 (bit 31 is 2^15), rounded half up to the
 * 24-bit mantissa (ADD.l #$80; a carry out gives $800000 and the next
 * exponent), the sign bit set for a negative Quick; no mathffp call.
 * The original's way, float(int part) + float(frac)/65536.0 by mathffp
 * (SPFlt, SPDiv, SPFlt, SPAdd), gives the same bits for every one of the
 * 2^32 inputs: the two parts are exact, and SPAdd gives their exact sum
 * (at most 32 significant bits) rounded half up, except where the
 * exponents differ by 24 or more: then the larger operand, the whole
 * part, cut (the fraction lies below the mantissa; it is not rounded
 * up by it).  So a half that is the fraction alone, no fraction bit in
 * the mantissa, is cut: the check after TST.b (host test libs_qutofl:
 * both ways as models for all 2^32 Quick
 * values, the model of mathffp against the original's recorded results;
 * tests/blitz2/expr-tsr-quick-to-float against the ROM's mathffp on
 * Kickstart 3.1 and 1.3).  The magnitude of $80000000 is 32768.0.
 * Fixed (#146, #147): the original tests the sign on -d0 (NEG.l d0:BMI
 * 'doit:BSR 'doit2:BSET #7,d0:RTS / 'doit:NEG.l d0): 0 counted as
 * negative (NEG gives 0, not minus), so Quick 0 became $00000080, an FFP
 * "-0" (#146); NEG of $80000000 overflows and stays negative, so -32768.0
 * became +32768.0 (#147).  Here 0 is the FFP 0 and -32768.0 $800000D0.
 *
 * The interface stays the original's (the user's decision of
 * 2026-11-15): a6 the mathffp base (no longer used), only d0, d1 and the
 * stack written (d2 saved where the half is tested), a0/a1 and
 * d2-d7/a2-a6 kept, no thunk.
 *
 * @arg d0 q, the Quick
 * @arg a6 ffpbase, mathffp.library (ffplib)
 * @par Result
 * d0: the Float; d1 changed, a0/a1 and d2-d7/a2-a6 kept
 */
BLITZ_ASM_ROUTINE(quicktofloat,
        "   tst.l   d0\n"
        "   beq.s   9f\n"                   /* 0: the FFP 0 */
        "   bmi.s   0f\n"
        "   moveq   #0x50,d1\n"             /* the exponent of bit 31: 2^15 */
        "   bra.s   1f\n"
        "0: move.w  #0xd0,d1\n"             /* the sign bit, the exponent */
        "   neg.l   d0\n"                   /* the magnitude */
        "   bmi.s   4f\n"                   /* -32768.0: $80000000 */
        "1: cmp.l   #0xffff,d0\n"
        "   bhi.s   2f\n"
        "   swap    d0\n"
        "   sub.w   #16,d1\n"
        "2: cmp.l   #0xffffff,d0\n"
        "   bhi.s   3f\n"
        "   lsl.l   #8,d0\n"
        "   subq.w  #8,d1\n"
        "3: tst.l   d0\n"
        "   bmi.s   4f\n"
        "5: subq.w  #1,d1\n"
        "   add.l   d0,d0\n"
        "   bpl.s   5b\n"
        "4: tst.b   d0\n"
        "   bpl.s   6f\n"                   /* below the half: cut */
        "   movem.l d1-d2,-(sp)\n"          /* (movem keeps the CCR) */
        "   and.w   #0x7f,d1\n"
        "   sub.w   #0x38,d1\n"             /* 8 + the bits of the whole part */
        "   move.l  d0,d2\n"
        "   lsr.l   #8,d2\n"
        "   lsl.l   d1,d2\n"                /* the fraction's bits in the mantissa */
        "   movem.l (sp)+,d1-d2\n"
        "   beq.s   6f\n"                   /* none: SPAdd's whole part, cut */
        "   add.l   #0x80,d0\n"             /* rounded half up to 24 bits */
        "   bcc.s   6f\n"
        "   roxr.l  #1,d0\n"                /* $800000, the next exponent */
        "   addq.w  #1,d1\n"
        "6: move.b  d1,d0\n"
        "9: rts");

/**
 * @brief $D301 fltoqu: convert a Float (FFP) to a Quick (16.16 fixed point).
 *
 * BCHG #7,d0:BEQ 'doit:BSR 'doit2:NEG.l d0:RTS / 'doit:BCHG #7,d0
 * ('doit2): converts the magnitude (SPFix(x) << 16 | SPFix((x - int) *
 * 65536.0), by mathffp) and negates it if the sign bit was set.
 *
 * @arg d0 f, the Float
 * @arg a6 ffpbase, mathffp.library (ffplib)
 * @par Result
 * d0: the Quick; d1 changed, a0/a1 (third party: RIMiscLib) and
 * d2-d7/a2-a6 kept
 */
BLITZ_ASM_ROUTINE(floattoquick,
        "   bchg    #7,d0\n"
        "   beq.s   1f\n"                   /* the sign bit was clear */
        "   bsr.s   .Lf2q\n"
        "   neg.l   d0\n"
        "   rts\n"
        "1: bchg    #7,d0\n"
        ".Lf2q:\n"                          /* 'doit2: d0 = the magnitude */
        "   move.l  d2,-(sp)\n"
        "   move.l  d0,-(sp)\n"
        "   jsr     " BL_STR(LVO_SPFix) "(a6)\n"
        "   move.w  d0,d2\n"                /* the integer part */
        "   swap    d2\n"
        "   clr.w   d2\n"
        "   jsr     " BL_STR(LVO_SPFlt) "(a6)\n" /* the float of the integer */
        "   move.l  d0,d1\n"
        "   move.l  (sp)+,d0\n"
        "   jsr     " BL_STR(LVO_SPSub) "(a6)\n" /* the fraction */
        "   move.l  #" BL_STR(f65536) ",d1\n"
        "   jsr     " BL_STR(LVO_SPMul) "(a6)\n" /* times 65536 */
        "   jsr     " BL_STR(LVO_SPFix) "(a6)\n"
        "   move.w  d0,d2\n"
        "   move.l  d2,d0\n"
        "   move.l  (sp)+,d2\n"
        "   rts");
