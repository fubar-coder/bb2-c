/*
 * compilerlib_bodies.h - the bodies of compilerlib's product and Mod
 * routines that save registers above d1 (qmx, qmw, qqmult, q16mod), as
 * assembler text: what runs between the register save and its restore.
 *
 * Each routine has two entries (OpenSpec change perf-fastpaths, design
 * decision 1): the existing token puts its `movem` around the body and
 * keeps the operator's contract (d0 and d1 changed, every other register
 * kept); the entry without the save ($D617-$D61A) is the body alone and
 * may change d0 to d5 (a0-a7, d6 and d7 kept).  The compiler calls it
 * where no register from d2 to d5 holds a live value (eval.c,
 * domylibns).  Both entries run the same instructions, so they give the
 * same value; compilerlib.c expands each body twice.
 *
 * EXIT is the text at the body's end (and at every exit inside it): the
 * restore and `rts`, or `rts` alone.  S makes the named labels of a body
 * unique when it is expanded twice in one file ("" or "n").  The numeric
 * labels are local to each expansion.
 *
 * Used by libs/compilerlib/compilerlib.c and, for the check that the
 * bodies name no register outside d0-d5 and no stack, by the host test
 * programs/blitz2/tests/host/test_exprarith.cpp ("the no-save entries").
 */
#ifndef COMPILERLIB_BODIES_H
#define COMPILERLIB_BODIES_H

/* the restore and return of the existing entries */
#define CL_EXIT_D2      "   move.l  (sp)+,d2\n   rts\n"
#define CL_EXIT_D2D3    "   movem.l (sp)+,d2-d3\n   rts\n"
#define CL_EXIT_D2D4    "   movem.l (sp)+,d2-d4\n   rts\n"
#define CL_EXIT_D2D5    "   movem.l (sp)+,d2-d5\n   rts\n"
/* their saves */
#define CL_SAVE_D2      "   move.l  d2,-(sp)\n"
#define CL_SAVE_D2D3    "   movem.l d2-d3,-(sp)\n"
#define CL_SAVE_D2D4    "   movem.l d2-d4,-(sp)\n"
/* the return of the entries without the save */
#define CL_EXIT_NS      "   rts\n"

/* mixmult's .Lfrac, also qqmult's path with one whole factor: d0 =
   floor(n * m / 65536), d0 = n with a fraction, d1.w = m (signed); d2
   used */
#define CL_FRAC_BODY(EXIT) \
        "   move.l  d0,d2\n" \
        "   muls.w  d1,d0\n"                /* l(n) * m (l(n) signed) */ \
        "   swap    d2\n"                   /* N: l(n) >= $8000 */ \
        "   bmi.s   1f\n" \
        "   muls.w  d1,d2\n"                /* h(n) * m */ \
        "   swap    d0\n" \
        "   ext.l   d0\n"                   /* floor(l(n) * m / 65536) */ \
        "   add.l   d2,d0\n" \
        EXIT \
        "1: muls.w  d1,d2\n" \
        "   swap    d0\n" \
        "   add.w   d1,d0\n"                /* + m: MULS took l(n) - 65536 */ \
        "   ext.l   d0\n" \
        "   add.l   d2,d0\n" \
        EXIT

/* qqmult's .Lqq64: d0 = bits 32..63 of the signed 64-bit product a * b
   (its floor / 2^32; perf-fastpaths design decision 4, G1 section 2
   option 1): the unsigned half products at their places, no factor
   negated; a negative factor corrected by subtracting the other factor
   from bits 32..63 (two's complement); d2, d3 used */
#define CL_QQ64_BODY(EXIT) \
        "   move.l  d0,d2\n" \
        "   mulu.w  d1,d2\n"                /* al*bl */ \
        "   clr.w   d2\n" \
        "   swap    d2\n"                   /* its bits 16..31 */ \
        "   move.l  d0,d3\n" \
        "   swap    d3\n" \
        "   mulu.w  d1,d3\n"                /* ah*bl */ \
        "   add.l   d3,d2\n"                /* no carry */ \
        "   swap    d1\n" \
        "   move.l  d0,d3\n" \
        "   swap    d3\n" \
        "   mulu.w  d1,d3\n"                /* ah*bh: bits 32..63 */ \
        "   tst.l   d0\n" \
        "   bpl.s   1f\n" \
        "   swap    d1\n" \
        "   sub.l   d1,d3\n"                /* a < 0: minus b */ \
        "   swap    d1\n" \
        "1: tst.w   d1\n" \
        "   bpl.s   2f\n" \
        "   sub.l   d0,d3\n"                /* b < 0: minus a */ \
        "2: mulu.w  d1,d0\n"                /* al*bh */ \
        "   add.l   d0,d2\n" \
        "   bcc.s   3f\n" \
        "   add.l   #0x10000,d3\n"          /* its carry: bit 48 */ \
        "3: clr.w   d2\n" \
        "   swap    d2\n" \
        "   add.l   d2,d3\n" \
        "   move.l  d3,d0\n"                /* bits 32..63 */ \
        EXIT

/* q16mod: d0 = d0 Mod d1 (16.16, b not 0), d2-d5 used */
#define CL_Q16MOD_BODY(S, EXIT) \
        "   move.l  d1,d4\n" \
        "   bpl.s   1f\n" \
        "   neg.l   d4\n"                   /* |b| */ \
        "1: move.l  d0,d2\n" \
        "   bpl.s   2f\n" \
        "   neg.l   d2\n"                   /* |a|; d0: a's sign */ \
        "2: cmp.l   #0xffff,d4\n" \
        "   bhi.s   .Lqmbig" S "\n" \
        "   moveq   #0,d3\n"                /* |b| below $10000: two DIVU */ \
        "   swap    d2\n" \
        "   move.w  d2,d3\n" \
        "   beq.s   3f\n" \
        "   divu.w  d4,d3\n" \
        "3: swap    d2\n" \
        "   move.w  d2,d3\n" \
        "   divu.w  d4,d3\n" \
        "   clr.w   d3\n" \
        "   swap    d3\n"                   /* the remainder */ \
        "   bra.s   .Lqmsign" S "\n" \
        ".Lqmbig" S ":\n" \
        "   move.l  d4,d3\n" \
        "   move.l  d2,d5\n" \
        "4: lsr.l   #1,d3\n" \
        "   lsr.l   #1,d5\n" \
        "   cmp.l   #0xffff,d3\n" \
        "   bhi.s   4b\n" \
        "   divu.w  d3,d5\n"                /* q, at most 2 too large */ \
        "   move.l  d4,d3\n" \
        "   swap    d3\n" \
        "   mulu.w  d5,d3\n" \
        "   swap    d3\n" \
        "   clr.w   d3\n"                   /* q * hi(|b|) << 16 */ \
        "   mulu.w  d4,d5\n" \
        "   add.l   d3,d5\n"                /* q * |b|, below 2^32 */ \
        "   move.l  d2,d3\n" \
        "   sub.l   d5,d3\n"                /* |a| - q * |b| */ \
        "   bcc.s   .Lqmsign" S "\n" \
        "5: add.l   d4,d3\n" \
        "   bcc.s   5b\n"                   /* until it carries */ \
        ".Lqmsign" S ":\n" \
        "   tst.l   d3\n" \
        "   beq.s   6f\n"                   /* 0 */ \
        "   tst.l   d0\n" \
        "   bpl.s   7f\n" \
        "   neg.l   d3\n"                   /* a's sign: the remainder towards zero */ \
        "7: eor.l   d1,d0\n" \
        "   bpl.s   6f\n"                   /* b's sign */ \
        "   add.l   d1,d3\n"                /* the other sign: plus b */ \
        "6: move.l  d3,d0\n" \
        EXIT

/* qmx: d0 = a * b cut down, saturated; d2-d4 used */
#define CL_QMX_BODY(EXIT) \
        "   moveq   #0,d4\n"                /* bits 48..63 */ \
        "   move.l  d0,d2\n" \
        "   mulu.w  d1,d2\n"                /* al*bl */ \
        "   clr.w   d2\n" \
        "   swap    d2\n"                   /* its bits 16..31 */ \
        "   move.l  d0,d3\n" \
        "   swap    d3\n" \
        "   mulu.w  d1,d3\n"                /* ah*bl */ \
        "   add.l   d3,d2\n" \
        "   swap    d1\n" \
        "   move.w  d0,d3\n" \
        "   mulu.w  d1,d3\n"                /* al*bh */ \
        "   add.l   d3,d2\n" \
        "   addx.w  d4,d4\n"                /* the carry into bit 48 */ \
        "   swap    d0\n" \
        "   move.w  d0,d3\n" \
        "   mulu.w  d1,d3\n"                /* ah*bh */ \
        "   swap    d2\n"                   /* d2.w: bits 32..47 */ \
        "   add.w   d3,d2\n" \
        "   swap    d3\n" \
        "   addx.w  d3,d4\n" \
        "   tst.w   d0\n" \
        "   bpl.s   1f\n"                   /* a < 0: minus b << 32 */ \
        "   swap    d1\n" \
        "   sub.w   d1,d2\n" \
        "   swap    d1\n" \
        "   subx.w  d1,d4\n" \
        "1: tst.w   d1\n" \
        "   bpl.s   2f\n"                   /* b < 0: minus a << 32 */ \
        "   swap    d0\n" \
        "   sub.w   d0,d2\n" \
        "   swap    d0\n" \
        "   subx.w  d0,d4\n" \
        "2: move.w  d2,d3\n" \
        "   add.w   d3,d3\n" \
        "   subx.w  d3,d3\n"                /* bit 47 spread */ \
        "   cmp.w   d4,d3\n" \
        "   bne.s   3f\n" \
        "   swap    d2\n" \
        "   move.l  d2,d0\n"                /* bits 16..47 */ \
        "4:\n" \
        EXIT \
        "3: add.w   d4,d4\n"                /* X: the sign */ \
        "   subx.l  d0,d0\n" \
        "   not.l   d0\n" \
        "   bchg    #31,d0\n"               /* $7FFFFFFF or $80000000 */ \
        "   bra.s   4b\n"

/* qmw: d0 = the low 32 bits of a * b cut down; d2-d3 used */
#define CL_QMW_BODY(EXIT) \
        "   move.l  d0,d2\n" \
        "   mulu.w  d1,d2\n"                /* al*bl */ \
        "   clr.w   d2\n" \
        "   swap    d2\n" \
        "   move.l  d0,d3\n" \
        "   swap    d3\n" \
        "   mulu.w  d1,d3\n"                /* ah*bl */ \
        "   add.l   d3,d2\n" \
        "   swap    d1\n" \
        "   move.w  d0,d3\n" \
        "   mulu.w  d1,d3\n"                /* al*bh */ \
        "   add.l   d3,d2\n" \
        "   swap    d0\n" \
        "   swap    d2\n"                   /* d2.w: bits 32..47 */ \
        "   tst.w   d0\n" \
        "   bpl.s   1f\n"                   /* a < 0: minus bl << 32 */ \
        "   swap    d1\n" \
        "   sub.w   d1,d2\n" \
        "   swap    d1\n" \
        "1: tst.w   d1\n" \
        "   bpl.s   2f\n"                   /* b < 0: minus al << 32 */ \
        "   swap    d0\n" \
        "   sub.w   d0,d2\n" \
        "   swap    d0\n" \
        "2: mulu.w  d0,d1\n"                /* ah*bh: its low word */ \
        "   add.w   d1,d2\n" \
        "   swap    d2\n" \
        "   move.l  d2,d0\n" \
        EXIT

/* the entries of qmx and qmw with their paths for a whole factor (low word
   0; perf-fastpaths design decision 2, rule B): b is tested first, a whole
   a is exchanged into b's place; the paths stand in front of the entry
   label, so that the tests branch short and the general case (both with
   a fraction) falls through them into the save and the core (+24 cycles
   there).  NAME the entry, S the suffix of its labels, SAVE and EXIT the
   save and the restore of d2-d4 (qmx), d2-d3 (qmw), SAVE1 and EXIT1 those
   of d2 alone (qmw's path with one whole factor); "" and CL_EXIT_NS in
   the entries without the save. */

/* qmx: both whole: one MULS of the whole parts, saturated outside a
   word, else swap/clr.w; one whole factor m, the other A: A * m = H' *
   65536 + L, H' = ah * m (+ m when al >= $8000: MULS takes al signed),
   L = al * m, committed when H' fits a signed word and the add sets no V,
   else d1 = [m:0] again and into the core */
#define CL_QMX_ENTRY(NAME, S, SAVE, EXIT) \
        ".Lxa" S ":\n" \
        "   exg     d0,d1\n"                /* a whole: into b's place */ \
        ".Lxb" S ":\n" \
        "   tst.w   d0\n" \
        "   bne.s   .Lxo" S "\n" \
        "   swap    d0\n"                   /* both whole */ \
        "   swap    d1\n" \
        "   muls.w  d1,d0\n" \
        "   move.w  d0,d1\n" \
        "   ext.l   d1\n" \
        "   cmp.l   d0,d1\n" \
        "   bne.s   1f\n"                   /* outside a word: saturated */ \
        "   swap    d0\n" \
        "   clr.w   d0\n" \
        "   rts\n" \
        "1: add.l   d0,d0\n"                /* X: the sign */ \
        "   subx.l  d0,d0\n" \
        "   not.l   d0\n" \
        "   bchg    #31,d0\n"               /* $7FFFFFFF or $80000000 */ \
        "   rts\n" \
        ".Lxo" S ":\n" \
        SAVE \
        "   swap    d1\n"                   /* d1.w = m */ \
        "   move.l  d0,d2\n" \
        "   muls.w  d1,d2\n"                /* L = al * m, al signed */ \
        "   move.l  d0,d3\n" \
        "   swap    d3\n" \
        "   muls.w  d1,d3\n"                /* ah * m */ \
        "   ext.l   d1\n" \
        "   tst.w   d0\n" \
        "   bpl.s   2f\n" \
        "   add.l   d1,d3\n"                /* al >= $8000: + m */ \
        "2: move.w  d3,d4\n" \
        "   ext.l   d4\n" \
        "   cmp.l   d3,d4\n" \
        "   bne.s   3f\n"                   /* H' outside a word */ \
        "   swap    d3\n" \
        "   clr.w   d3\n" \
        "   add.l   d2,d3\n" \
        "   bvs.s   3f\n"                   /* the sum outside a Quick */ \
        "   move.l  d3,d0\n" \
        EXIT \
        "3: swap    d1\n" \
        "   clr.w   d1\n"                   /* d1 = [m:0]: the core */ \
        "   bra.s   .Lxc" S "\n" \
        "   .globl  _" NAME "\n" \
        "_" NAME ":\n" \
        "   tst.w   d1\n" \
        "   beq.s   .Lxb" S "\n" \
        "   tst.w   d0\n" \
        "   beq.s   .Lxa" S "\n" \
        SAVE \
        ".Lxc" S ":\n" \
        CL_QMX_BODY(EXIT)

/* qmw: both whole: the low word of the product of the whole parts, swap/
   clr.w; one whole factor m, the other A: A * m modulo 2^32 with two MULU
   (mixmult's .Lwhole) */
#define CL_QMW_ENTRY(NAME, S, SAVE, EXIT, SAVE1, EXIT1) \
        ".Lwa" S ":\n" \
        "   exg     d0,d1\n"                /* a whole: into b's place */ \
        ".Lwb" S ":\n" \
        "   tst.w   d0\n" \
        "   bne.s   .Lwo" S "\n" \
        "   swap    d0\n"                   /* both whole */ \
        "   swap    d1\n" \
        "   mulu.w  d1,d0\n" \
        "   swap    d0\n" \
        "   clr.w   d0\n" \
        "   rts\n" \
        ".Lwo" S ":\n" \
        SAVE1 \
        "   swap    d1\n"                   /* d1.w = m */ \
        "   move.l  d0,d2\n" \
        "   swap    d2\n" \
        "   mulu.w  d1,d2\n"                /* ah * m, its low word */ \
        "   tst.w   d1\n" \
        "   bpl.s   1f\n" \
        "   sub.w   d0,d2\n"                /* m < 0: - al */ \
        "1: mulu.w  d1,d0\n"                /* al * m */ \
        "   swap    d0\n" \
        "   add.w   d2,d0\n" \
        "   swap    d0\n" \
        EXIT1 \
        "   .globl  _" NAME "\n" \
        "_" NAME ":\n" \
        "   tst.w   d1\n" \
        "   beq.s   .Lwb" S "\n" \
        "   tst.w   d0\n" \
        "   beq.s   .Lwa" S "\n" \
        SAVE \
        CL_QMW_BODY(EXIT)

#endif
