/*
 * seterrlib.c - PROTOTYPE of the runtime of Defer (OpenSpec change scope-cleanup, tasks 1.3 and
 * 1.4; prototype.md).  A copy of libs/seterrlib/seterrlib.c, whose comment describes the records
 * and the statements of SetErr; here only what differs.  Not part of the build.
 *
 *   $D800 recset   SetErr, as before: d0 is d as a long
 *   $D801 recclr   the end of a block, Pop, Goto: runs the Defers from the depth d on
 *   $D803 recclh   ClrErr: move.l #d<<16|K,-(a7) : jsr recclh : addq.l #4,a7.  Runs what lies
 *                  deeper than d, removes the handler of d, keeps the Defers of d
 *   $D804-$D806    Return, Pop Gosub: run the Defers of the call first
 *   $D808 recdef   Defer: moveq #d,d0 : lea K(a7),a1 : lea routine(pc),a0 : jsr recdef : jmp
 *                  behind the routine, which ends with rts.  Changes d0, a0, a1
 *   $D809 recproc  the end of a procedure: cmpa.l rectop,a4 : bls.s behind : jsr recproc
 *   $D80A recall   End, the end of the source: jsr recall
 *   $D80B recblk   the end of a block with a Defer of its own, the arguments of recclr: the same as
 *                  recclr, but with a short way for one Defer.  Keeps only d0, a4 to a6
 *
 * An entry (a record of 32 bytes):
 *
 *                 handler                          Defer
 *   0             P, A7 at the statement           the same
 *   4  word       0                                1, while its statement runs 2
 *   6  word       d                                the same
 *   8             the entry before it              the same
 *   12            the record behind it             the same
 *   16            the handler                      the routine
 *   20            the message of its error         a4 at the Defer
 *   24            the head of the Gosubs           the place, while its statement runs
 *   28            the head of the For loops        free
 *
 * The free records are what lies behind the newest one, by the links at 12.  A Defer that goes in
 * below the handler of its block takes the first free record and moves it to its place in the
 * order, so the records no longer lie in the order of their addresses: a block of records has a
 * link of its own in front.
 *
 * The head: P, the address of the newest entry, its d (rectop), always written in this order.
 * The address is the one that counts, the other two repeat what the entry holds.  A record is
 * complete before the address or the link of the entry above it leads to it.
 *
 * unwind runs entries.  An entry stays in the chain while its statement runs, with the kind 2 and the
 * place of its exit: the address of the entry that stays, 0 at End.  It goes when the statement has
 * ended, and with it whatever the statement has left above it.  So the place cannot have
 * left the chain before the entry that names it: only the end of that entry uncovers what lies
 * below.  End takes a running entry off without running it again.
 *
 * An error: choose (supervisor mode) only notes the handler.  start walks from the top down to it,
 * and the Defers between a running entry and its place get an empty routine; at End that ends at the
 * handler.  Then what lies above the handler is unwound with the stack pointer of the error.
 *
 * Registers: everything that runs a Defer keeps d0 (unwind), and a4 to a6 as a statement does;
 * the end of a procedure also a3 (prototype.md, "The registers").  Without a Defer to run nothing
 * changes, as in seterrlib today.
 *
 * Not in the prototype: an errtraplib without sethook (the CD's) with Defers, and Pop Gosub behind
 * RunErrsOff, where the compiler has to call the runtime before it takes the address off.
 */
#include "blitzlib.h"

void recset(void), recclr(void), recend(void), recclh(void);
void recdrop(void), recret(void), recpop(void), rectop(void);
void recdef(void), recproc(void), recall(void), recblk(void);
void recinit(void), recfinit(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !syslibheader{64010,$d800,$d80c,init,0,finit,0} */
BLITZ_SYSLIBHEADER7(64010, 0xd800, 0xd80c, init, BL_NORET, finit, 0);
BLITZ_NULLSUB(recset, 0, 0);            /* $D800 recset */
BLITZ_NULLSUB(recclr, 0, 0);            /* $D801 recclr */
BLITZ_NULLSUB(recend, 0, 0);            /* $D802 recend */
BLITZ_NULLSUB(recclh, 0, 0);            /* $D803 recclh */
BLITZ_NULLSUB(recdrop, 0, 0);           /* $D804 recdrop */
BLITZ_NULLSUB(recret, 0, 0);            /* $D805 recret */
BLITZ_NULLSUB(recpop, 0, 0);            /* $D806 recpop */
BLITZ_NULLSUB(rectop, 0, 0);            /* $D807 rectop, data */
BLITZ_NULLSUB(recdef, 0, 0);            /* $D808 recdef */
BLITZ_NULLSUB(recproc, 0, 0);           /* $D809 recproc */
BLITZ_NULLSUB(recall, 0, 0);            /* $D80A recall */
BLITZ_NULLSUB(recblk, 0, 0);            /* $D80B recblk */
BLITZ_NULLSUB_AT(init, recinit, 0, 0);
BLITZ_NULLSUB_AT(finit, recfinit, 0, 0);
BLITZ_LIBFIN();

#define TOP    "4"              /* the newest entry, the sentinel: none; at 0 its P */
#define TOPDEPTH "8"            /* its d, a word */
#define MODE   "10"
#define CHK    "11"
#define ROOT   "12"
#define LASTMSG "16"
#define SBASEAT "20"
#define SBASE  "24"
#define MEMBASE "28"
#define TAKER  "32"             /* the handler choose has found */
#define A5AT   "40"             /* a5 of the program */
#define BLOCKS "44"             /* the blocks of AllocMem */
#define FIRST  "64"             /* the first records, behind the sentinel at 48 */
/* an entry: P at 0 */
#define KIND   "4"
#define DEPTH  "6"
#define PREV   "8"
#define NEXT   "12"
#define HANDLER "16"
#define ROUTINE "16"
#define MSG    "20"
#define FRAMEA4 "20"
#define GOSUBS "24"
#define FORS   "28"
#define PLACE  "24"             /* of a running entry: the entry that stays, 0: End */
#define RSIZE  "32"
#define BSIZE  "260"            /* a block: the link, 8 records */

#define UNLESS_SYSTEM(reg, on) \
"   movea.l 4.w," reg "\n" \
"   cmpa.l  58(" reg "),sp\n" \
"   bcs.s   " on "\n" \
"   cmpa.l  54(" reg "),sp\n" \
"   bhi.s   " on "\n"

/* the entry a1 is the newest: the head, AT an address register with data */
#define SETHEAD(at) \
"   move.l  (a1),(" at ")+\n" \
"   move.l  a1,(" at ")+\n" \
"   move.w  " DEPTH "(a1),(" at ")+\n"

/* a Defer in the record r: d0 = d, a0 = the routine */
#define DEFERIN(r) \
"   move.w  #1," KIND "(" r ")\n" \
"   move.w  d0," DEPTH "(" r ")\n" \
"   move.l  a0," ROUTINE "(" r ")\n" \
"   move.l  a4," FRAMEA4 "(" r ")\n"

BLITZ_ASM_BLOCK(seterrlib,
"   .globl  _recset,_recclr,_recend,_recinit,_recfinit,_recclh\n"
"   .globl  _recdrop,_recret,_recpop,_rectop\n"
"   .globl  _recdef,_recproc,_recall,_recblk\n"
"_rectop:\n"
"data:   .long   -1,0\n"
"   .word   -1,0\n"
"   .long   0,0,0,0,0\n"
"   .long   0,0,0,0\n"
"sentinel: .long -1\n"
"   .word   0,-1\n"
"   .long   0,0\n"
"   .space  256\n"
"nomem:  .asciz  \"Out of Memory!\"\n"
"   .even\n"
"noreturn: .asciz \"Return without Gosub\"\n"
"   .even\n"

"_recinit:\n"
"   movem.l d0/a0-a1/a3,-(sp)\n"        /* the arguments are at 20 */
"   lea     data(pc),a3\n"
"   move.l  a4," ROOT "(a3)\n"
"   move.l  a5," A5AT "(a3)\n"
"   clr.l   " LASTMSG "(a3)\n"
"   clr.l   " BLOCKS "(a3)\n"
"   tst.w   22(sp)\n"
"   sne     " CHK "(a3)\n"
"   tst.l   24(sp)\n"
"   seq     " MODE "(a3)\n"
"   lea     sentinel(pc),a1\n"
"   moveq   #-1,d0\n"
"   move.l  d0,(a1)\n"
"   move.w  d0," DEPTH "(a1)\n"
"   move.l  d0,(a3)\n"
"   move.w  d0," TOPDEPTH "(a3)\n"
"   move.l  a1," TOP "(a3)\n"
"   lea     " FIRST "(a3),a0\n"
"   bsr.w   link\n"
"   move.l  32(sp),a1\n"
"   move.l  a1," MEMBASE "(a3)\n"
"   cmp.w   #0,a1\n"
"   beq.s   3f\n"
"   lea     live(pc),a0\n"
"   jsr     20(a1)\n"                  /* setlive */
"3: move.l  28(sp),a1\n"
"   move.l  a1," SBASEAT "(a3)\n"
"   cmp.w   #0,a1\n"
"   beq.s   2f\n"
"   move.l  (a1)," SBASE "(a3)\n"
"2: move.l  24(sp),a1\n"
"   cmp.w   #0,a1\n"
"   beq.s   4f\n"
"   lea     choose(pc),a0\n"
"   jsr     (a1)\n"                     /* sethook */
"1: movem.l (sp)+,d0/a0-a1/a3\n"
"   rts\n"
"4: jsr     _blitz_tok+0x8000d202\n"    /* clrerr, keeps everything */
"   bra.s   1b\n"

"_recfinit:\n"
"   movem.l d0-d1/a0-a2/a6,-(sp)\n"
"   lea     sentinel(pc),a1\n"
"   bsr.s   settop\n"
"   move.l  4.w,a6\n"
"   move.l  data+" BLOCKS "(pc),d0\n"
"1: beq.s   2f\n"
"   move.l  d0,a1\n"
"   move.l  (a1),-(sp)\n"
"   move.l  #" BSIZE ",d0\n"
"   jsr     -210(a6)\n"                 /* FreeMem */
"   move.l  (sp)+,d0\n"
"   bra.s   1b\n"
"2: movem.l (sp)+,d0-d1/a0-a2/a6\n"
"   rts\n"

/* the eight records at a0 follow the record a1; d0, a0, a1 changed */
"link:\n"
"   moveq   #7,d0\n"
"1: move.l  a0," NEXT "(a1)\n"
"   move.l  a1," PREV "(a0)\n"
"   movea.l a0,a1\n"
"   lea     " RSIZE "(a0),a0\n"
"   dbf     d0,1b\n"
"   clr.l   " NEXT "(a1)\n"
"   rts\n"

/* the entry a1 is the newest, the sentinel: none is left; a2 changed */
"settop:\n"
"   lea     data(pc),a2\n"
SETHEAD("a2")
"   tst.w   (a2)\n"
"   bmi.s   nohook\n"
"   rts\n"
"nohook:\n"
"   move.l  a0,-(sp)\n"
"   lea     sentinel(pc),a0\n"
"   cmpa.l  a0,a1\n"
"   bne.s   1f\n"
"   jsr     _blitz_tok+0x8000d202\n"    /* clrerr, keeps everything */
"1: movea.l (sp)+,a0\n"
"   rts\n"

/* a1: the newest entry with a0 <= P, the sentinel: none */
"find:\n"
"   movea.l data+" TOP "(pc),a1\n"
"1: cmpa.l  (a1),a0\n"
"   bls.s   2f\n"
"   movea.l " PREV "(a1),a1\n"
"   bra.s   1b\n"
"2: rts\n"

/* a new block behind the newest entry, which has no record behind it: a1 = its first record, 0:
   no memory, nothing changed */
"grow:\n"
"   movem.l d0-d1/a0/a6,-(sp)\n"
"   move.l  #" BSIZE ",d0\n"
"   move.l  #0x10001,d1\n"              /* MEMF_PUBLIC, MEMF_CLEAR */
"   movea.l 4.w,a6\n"
"   jsr     -198(a6)\n"                 /* AllocMem */
"   movea.l d0,a1\n"
"   tst.l   d0\n"
"   beq.s   1f\n"
"   movea.l d0,a0\n"
"   lea     data(pc),a1\n"
"   move.l  " BLOCKS "(a1),(a0)\n"
"   move.l  a0," BLOCKS "(a1)\n"
"   addq.l  #4,a0\n"
"   move.l  a0,-(sp)\n"
"   movea.l " TOP "(a1),a1\n"
"   bsr.w   link\n"
"   movea.l (sp)+,a1\n"
"1: movem.l (sp)+,d0-d1/a0/a6\n"
"   rts\n"

/* the entries from the newest down to a1, which stays, are taken off, the newest first, and the
   Defers among them run.  There is at least one.  unwindto: a0 = the place.  Keeps d0;
   a4 and a5 are those of the program then */
"unwind:\n"
"   movea.l a1,a0\n"
"unwindto:\n"
"   movem.l d0/a0-a1,-(sp)\n"
"2: lea     data(pc),a2\n"
"   movea.l " TOP "(a2),a3\n"
"   cmpi.w  #1," KIND "(a3)\n"
"   bne.s   3f\n"
"   move.l  4(sp)," PLACE "(a3)\n"
"   move.w  #2," KIND "(a3)\n"
"   move.l  a3,-(sp)\n"
"   movem.l " ROUTINE "(a3),a0/a4\n"
"   movea.l " A5AT "(a2),a5\n"
"   jsr     (a0)\n"
"   movea.l (sp)+,a3\n"
"   lea     data(pc),a2\n"
"3: movea.l " PREV "(a3),a1\n"
SETHEAD("a2")
"   cmpa.l  8(sp),a1\n"
"   bne.s   2b\n"
"   move.l  (sp)+,d0\n"
"   addq.l  #8,sp\n"
"norun:\n"
"   rts\n"

/* a0 = A7 of the statement, a1 = A7+K, d0.w = d: the entries of calls that have ended go, those of
   the running call deeper than d go and their Defers run.  a2 = the newest entry then;
   changes d2, d4-d7 and a3 when a Defer runs.  Not on the system stack */
"trim:\n"
"   cmpa.l  data(pc),a0\n"
"   bhi.s   5f\n"
"1: movea.l data+" TOP "(pc),a2\n"
"   cmpa.l  (a2),a1\n"
"   bcs.s   4f\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   bge.s   4f\n"
"   movem.l d3/a0-a1,-(sp)\n"
"2: movea.l " PREV "(a2),a2\n"
"   cmpa.l  (a2),a1\n"
"   bcs.s   3f\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   blt.s   2b\n"
"3: movea.l a2,a1\n"
"   bsr.w   unwind\n"
"   movem.l (sp)+,d3/a0-a1\n"
"   bra.s   1b\n"
"4: rts\n"
"5: move.l  a1,-(sp)\n"
"   bsr.w   find\n"
"   bsr.w   settop\n"
"   movea.l (sp)+,a1\n"
"   bra.s   1b\n"

/* d0 = d, a0 = the handler, a1 = A7+K; changes d0, a0, a1.  A7 of the statement is 4(sp) */
"_recset:\n"
"   cmpa.l  data(pc),a1\n"
"   bcc.s   inside\n"
"   movea.l 4.w,a1\n"                   /* UNLESS_SYSTEM, the short way first */
"   cmpa.l  58(a1),sp\n"
"   bcc.s   3f\n"
"1: movea.l data+" TOP "(pc),a1\n"
"   movea.l " NEXT "(a1),a1\n"
/* the new record in a1, 0: a block is needed */
"add:\n"
"   cmpa.w  #0,a1\n"
"   beq.s   7f\n"
"2:\n"
"store:\n"
"   move.l  d0," KIND "(a1)\n"          /* 0 and d */
"   move.l  a0," HANDLER "(a1)\n"
"   moveq   #0,d0\n"
"   move.l  d0," MSG "(a1)\n"
"   move.l  sp,d0\n"
"   addq.l  #4,d0\n"
"   move.l  d0,(a1)\n"
"   lea     data(pc),a0\n"
"   move.l  d0,(a0)+\n"
"   move.l  a1,(a0)+\n"
"   move.w  " DEPTH "(a1),(a0)+\n"
"   tst.w   (a0)\n"
"   bne.s   4f\n"
"   rts\n"
"3: cmpa.l  54(a1),sp\n"
"   bhi.s   1b\n"
"   rts\n"
"4: tst.b   1(a0)\n"                   /* CHK */
"   beq.s   5f\n"
"   move.l  -4(a4)," GOSUBS "(a1)\n"
"   move.l  -8(a4)," FORS "(a1)\n"
"5: tst.w   (a0)\n"
"   bpl.s   6f\n"
"   pea     start(pc)\n"
"   move.l  (sp)+,d0\n"
"   jsr     _blitz_tok+0x8000d201\n"    /* seterr, changes a0 */
"6: rts\n"
"7: bsr.w   grow\n"
"   cmpa.w  #0,a1\n"
"   bne.s   2b\n"
"   move.l  #nomem,d0\n"
"   trap    #0\n"
"   rts\n"
/* the newest entry belongs to this call or to one that has ended */
"inside:\n"
"   move.l  a2,-(sp)\n"
"   lea     8(sp),a2\n"
"   cmpa.l  data(pc),a2\n"
"   bhi.s   2f\n"                       /* else P is in this call: not the system stack */
"   movea.l data+" TOP "(pc),a2\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   blt.s   2f\n"
"   bgt.s   1f\n"
"   tst.w   " KIND "(a2)\n"
"   bne.s   1f\n"
"   movea.l a2,a1\n"                    /* it replaces the handler of its block */
"   movea.l (sp)+,a2\n"
"   bra.w   store\n"
"1: movea.l " NEXT "(a2),a1\n"
"   movea.l (sp)+,a2\n"
"   bra.w   add\n"
"2:\n"
UNLESS_SYSTEM("a2", "3f")
"   movea.l (sp)+,a2\n"
"   rts\n"
"3: move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   bsr.w   trim\n"
"   movea.l (sp)+,a0\n"
"   movea.l (sp)+,a2\n"
"   bra.w   _recset\n"

/* d0 = d, a0 = the routine, a1 = A7+K; changes d0, a0, a1.  A7 of the statement is 4(sp) */
"_recdef:\n"
"   cmpa.l  data(pc),a1\n"
"   bcc.s   dinside\n"
"   movea.l 4.w,a1\n"
"   cmpa.l  58(a1),sp\n"
"   bcc.s   3f\n"
"1: movea.l data+" TOP "(pc),a1\n"
"   movea.l " NEXT "(a1),a1\n"
"dadd:\n"
"   cmpa.w  #0,a1\n"
"   beq.s   7f\n"
"2:\n"
DEFERIN("a1")
"   move.l  sp,d0\n"
"   addq.l  #4,d0\n"
"   move.l  d0,(a1)\n"
"   lea     data(pc),a0\n"
"   move.l  d0,(a0)+\n"
"   move.l  a1,(a0)+\n"
"   move.w  " DEPTH "(a1),(a0)+\n"
"   rts\n"
"3: cmpa.l  54(a1),sp\n"
"   bhi.s   1b\n"
"   rts\n"
"7: bsr.w   grow\n"
"   cmpa.w  #0,a1\n"
"   bne.s   2b\n"
"dnomem:\n"                             /* the statement runs at once */
"   jsr     (a0)\n"
"   move.l  #nomem,d0\n"
"   trap    #0\n"
"   rts\n"
"dinside:\n"
"   move.l  a2,-(sp)\n"
"   lea     8(sp),a2\n"
"   cmpa.l  data(pc),a2\n"
"   bhi.s   dtrim\n"
"   movea.l data+" TOP "(pc),a2\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   blt.s   dtrim\n"
"   bgt.s   2f\n"
"   tst.w   " KIND "(a2)\n"
"   beq.s   below\n"
"1: cmpa.l  " ROUTINE "(a2),a0\n"       /* reached again? */
"   beq.s   3f\n"
"   movea.l " PREV "(a2),a2\n"
"   cmpa.l  (a2),a1\n"
"   bcs.s   2f\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   beq.s   1b\n"
"2: movea.l data+" TOP "(pc),a1\n"
"   movea.l " NEXT "(a1),a1\n"
"   movea.l (sp)+,a2\n"
"   bra.w   dadd\n"
"3: movea.l (sp)+,a2\n"
"   rts\n"
"dtrim:\n"
UNLESS_SYSTEM("a2", "1f")
"   movea.l (sp)+,a2\n"
"   rts\n"
"1: move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   bsr.w   trim\n"
"   movea.l (sp)+,a0\n"
"   movea.l (sp)+,a2\n"
"   bra.w   _recdef\n"
/* the newest entry a2 is the handler of the same block: the Defer goes in below it */
"below:\n"
"   move.l  a3,-(sp)\n"
"   movea.l a2,a3\n"
"1: movea.l " PREV "(a3),a3\n"
"   cmpa.l  (a3),a1\n"
"   bcs.s   2f\n"
"   cmp.w   " DEPTH "(a3),d0\n"
"   bne.s   2f\n"
"   cmpa.l  " ROUTINE "(a3),a0\n"
"   bne.s   1b\n"
"   bra.s   5f\n"
"2: movea.l " NEXT "(a2),a3\n"
"   cmpa.w  #0,a3\n"
"   beq.s   6f\n"
"3:\n"
DEFERIN("a3")
"   lea     12(sp),a0\n"
"   move.l  a0,(a3)\n"
"   movea.l " PREV "(a2),a0\n"          /* the entry below the handler */
"   move.l  a0," PREV "(a3)\n"
"   movea.l " NEXT "(a3),a1\n"
"   move.l  a3," NEXT "(a0)\n"
"   move.l  a2," NEXT "(a3)\n"
"   move.l  a1," NEXT "(a2)\n"
"   cmpa.w  #0,a1\n"
"   beq.s   4f\n"
"   move.l  a2," PREV "(a1)\n"
"4: move.l  a3," PREV "(a2)\n"          /* now it is in the chain */
"5: movea.l (sp)+,a3\n"
"   movea.l (sp)+,a2\n"
"   rts\n"
"6: bsr.w   grow\n"
"   movea.l a1,a3\n"
"   cmpa.w  #0,a3\n"
"   bne.w   3b\n"
"   movea.l (sp)+,a3\n"
"   movea.l (sp)+,a2\n"
"   bra.w   dnomem\n"

/* 4(sp) = d.w, 6(sp) = K.w; A7 of the statement is 8(sp) */
"_recclr:\n"
"   move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   adda.w  10(sp),a0\n"                /* A7+K */
"   cmpa.l  data(pc),a0\n"
"   bcs.s   7f\n"
"   movem.l d0/a1,-(sp)\n"              /* d is at 16, K at 18; keeps the CCR */
"   beq.s   1f\n"                      /* P = A7+K: not below A7 */
"   lea     20(sp),a1\n"
"   cmpa.l  data(pc),a1\n"
"   bhi.s   8f\n"
"1: move.w  16(sp),d0\n"                /* P is in this call: not the system stack */
"   movea.l data+" TOP "(pc),a1\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   bgt.s   6f\n"
"3: tst.w   " KIND "(a1)\n"
"   bne.s   10f\n"
"   movea.l " PREV "(a1),a1\n"
"4: cmpa.l  (a1),a0\n"
"   bcs.s   5f\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   ble.s   3b\n"
"5: lea     data(pc),a0\n"
SETHEAD("a0")
"   tst.w   (a0)\n"
"   bmi.s   9f\n"
"6: movem.l (sp)+,d0/a1\n"
"7: movea.l (sp)+,a0\n"
"   rts\n"
"8:\n"                                  /* entries of calls that have ended */
UNLESS_SYSTEM("a1", "1f")
"   bra.w   6b\n"
"1: movem.l a0/a2,-(sp)\n"
"   lea     28(sp),a0\n"
"   bsr.w   find\n"
"   bsr.w   settop\n"
"   movem.l (sp)+,a0/a2\n"
"   move.w  16(sp),d0\n"
"   movea.l data+" TOP "(pc),a1\n"
"   bra.w   4b\n"
"9: bsr.w   nohook\n"
"   bra.w   6b\n"
"10:\n"                             /* a1 is a Defer: find the entry that stays */
"1: movea.l " PREV "(a1),a1\n"
"   cmpa.l  (a1),a0\n"
"   bcs.s   2f\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   ble.s   1b\n"
"2: bsr.w   unwind\n"
"   bra.w   6b\n"

/* the end of a block with a Defer of its own: 4(sp) = d.w, 6(sp) = K.w.  Changes d1-d7/a0-a3 */
"_recblk:\n"
"   move.l  d0,-(sp)\n"
"   movea.l data+" TOP "(pc),a3\n"
"   lea     12(sp),a2\n"
"   cmpa.l  (a3),a2\n"
"   bhi.s   4f\n"                      /* entries of calls that have ended */
"   movem.w 8(sp),d0-d1\n"
"   adda.w  d1,a2\n"
"   cmpa.l  (a3),a2\n"
"   bcs.s   3f\n"
"   cmp.w   " DEPTH "(a3),d0\n"
"   bgt.s   3f\n"
"   movea.l " PREV "(a3),a1\n"
"   cmpa.l  (a1),a2\n"
"   bcs.s   1f\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   ble.s   5f\n"
"1: tst.w   " KIND "(a3)\n"            /* one entry: a4 and a5 are right */
"   beq.s   2f\n"
"   move.l  a1," PLACE "(a3)\n"
"   move.w  #2," KIND "(a3)\n"
"   move.l  a3,-(sp)\n"
"   movea.l " ROUTINE "(a3),a0\n"
"   jsr     (a0)\n"
"   movea.l (sp)+,a3\n"
"   movea.l " PREV "(a3),a1\n"
"2: lea     data(pc),a2\n"
SETHEAD("a2")
"3: move.l  (sp)+,d0\n"
"   rts\n"
"4: move.l  (sp)+,d0\n"
"   bra.w   _recclr\n"
"5: movea.l " PREV "(a1),a1\n"
"   cmpa.l  (a1),a2\n"
"   bcs.s   6f\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   ble.s   5b\n"
"6: bsr.w   unwind\n"
"   bra.s   3b\n"

/* ClrErr: the arguments of recclr */
"_recclh:\n"
"   movem.l d0/a0-a2,-(sp)\n"
"   lea     24(sp),a0\n"
"   movea.l a0,a1\n"
"   adda.w  22(sp),a1\n"
"   cmpa.l  data(pc),a1\n"
"   bcs.s   2f\n"
UNLESS_SYSTEM("a2", "1f")
"   bra.s   2f\n"
"1: move.w  20(sp),d0\n"
"   bsr.w   trim\n"
"   cmpa.l  (a2),a1\n"
"   bcs.s   2f\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   bne.s   2f\n"
"   tst.w   " KIND "(a2)\n"
"   bne.s   2f\n"
"   movea.l " PREV "(a2),a1\n"
"   bsr.w   settop\n"
"2: movem.l (sp)+,d0/a0-a2\n"
"   rts\n"

/* 4(sp) = the handler, 8(sp) = d.w, 10(sp) = K.w; A7 of the statement is
   12(sp) */
"_recend:\n"
"   movem.l d0-d3/a0-a2,-(sp)\n"
"   move.l  data+" LASTMSG "(pc),d3\n"
"   beq.s   5f\n"
UNLESS_SYSTEM("a0", "1f")
"   bra.s   raise\n"
"1: lea     40(sp),a0\n"
"   movea.l a0,a1\n"
"   adda.w  38(sp),a1\n"
"   move.w  36(sp),d0\n"
"   bsr.w   trim\n"
"   cmpa.l  (a2),a1\n"
"   bcs.s   4f\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   bne.s   4f\n"
"   tst.w   " KIND "(a2)\n"
"   bne.s   4f\n"
"   move.l  " HANDLER "(a2),d1\n"
"   cmp.l   32(sp),d1\n"
"   bne.s   3f\n"
"   move.l  " MSG "(a2),d3\n"
"3: movea.l " PREV "(a2),a1\n"
"   bsr.w   settop\n"
"4: tst.l   d3\n"
"   bne.s   raise\n"
"5: movem.l (sp)+,d0-d3/a0-a2\n"
"   rts\n"
/* the error with the message d3 */
"raise:\n"
"   move.l  d3,(sp)\n"                 /* as d0 */
"   movem.l (sp)+,d0-d3/a0-a2\n"
"   trap    #0\n"
"   rts\n"

/* at entry: (sp) the own return address, 4(sp) the Gosub's, 8(sp) the previous head of the list
   of Gosubs (gosublib).  A7 of the call is 4(sp) */
"_recpop:\n"
"   move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   bne.s   nogosub\n"
"   cmpa.l  data(pc),a0\n"
"   bhi.s   2f\n"
"1: move.l  (a0),-4(a4)\n"
"   move.l  4(sp),(a0)\n"              /* the own return address */
"   movea.l (sp)+,a0\n"
"   addq.l  #8,sp\n"
"   rts\n"
"2: bsr.s   callends\n"
"   bra.s   1b\n"
"nogosub:\n"
"   movea.l (sp)+,a0\n"
"   move.l  #noreturn,d0\n"
"   trap    #0\n"
"_recret:\n"
"   move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   bne.s   nogosub\n"
"   cmpa.l  data(pc),a0\n"
"   bhi.s   2f\n"
"1: move.l  (a0),-4(a4)\n"
"   move.l  8(sp),(a0)\n"              /* the Gosub's return address */
"   move.l  4(sp),-(a0)\n"             /* the own return address */
"   movea.l (sp),a0\n"
"   addq.l  #8,sp\n"
"   rts\n"
"2: bsr.s   callends\n"
"   bra.s   1b\n"
/* a0 = 4 behind the place of the return address, with P < a0 */
"callends:\n"
"   movem.l a0-a1,-(sp)\n"
"   cmpa.l  data(pc),sp\n"
"   bls.s   1f\n"                      /* P at or above A7: not the system stack */
UNLESS_SYSTEM("a1", "1f")
"   bra.s   2f\n"
"1: subq.l  #4,a0\n"
"   bsr.s   ends\n"
"2: movem.l (sp)+,a0-a1\n"
"   rts\n"

"_recdrop:\n"
"   cmpa.l  data(pc),sp\n"
"   bcc.s   2f\n"
"   rts\n"
"2: movem.l a0-a1,-(sp)\n"
"   bne.s   6f\n"                      /* P = A7: not the system stack */
"3: lea     8(sp),a0\n"
"   bsr.s   ends\n"
"5: movem.l (sp)+,a0-a1\n"
"   rts\n"
"6:\n"
UNLESS_SYSTEM("a0", "3b")
"   bra.s   5b\n"

/* the call ends whose return address is at a0: the entries with P <= a0 go.  Those with P < a0 are
   left from calls that have ended, their Defers do not run.  a0, a1 changed */
"ends:\n"
"   movea.l data+" TOP "(pc),a1\n"
"1: tst.w   " KIND "(a1)\n"
"   bne.s   2f\n"
"   movea.l " PREV "(a1),a1\n"
"   cmpa.l  (a1),a0\n"
"   bcc.s   1b\n"
"   lea     data(pc),a0\n"
SETHEAD("a0")
"   tst.w   (a0)\n"
"   bmi.w   nohook\n"
"   rts\n"
"2: cmpa.l  data(pc),a0\n"
"   beq.s   3f\n"
"   bsr.w   find\n"
"   bsr.w   settop\n"
"   cmpa.l  data(pc),a0\n"
"   bne.s   5f\n"
"3: movea.l data+" TOP "(pc),a1\n"
"4: movea.l " PREV "(a1),a1\n"
"   cmpa.l  (a1),a0\n"
"   beq.s   4b\n"
"   bsr.w   unwind\n"
"5: rts\n"

/* the end of the procedure with the frame a4: its entries, P < a4.  Keeps d0, a3 */
"_recproc:\n"
"   move.l  a3,-(sp)\n"
"   lea     8(sp),a0\n"
"   cmpa.l  data(pc),a0\n"
"   bls.s   2f\n"                      /* P is in this call: not the system stack */
UNLESS_SYSTEM("a1", "1f")
"   bra.s   4f\n"
"1: bsr.w   find\n"
"   bsr.w   settop\n"
"2: movea.l a4,a0\n"
"   bsr.w   find\n"
"   cmpa.l  data+" TOP "(pc),a1\n"
"   beq.s   4f\n"
"   bsr.w   unwind\n"
"4: movea.l (sp)+,a3\n"
"   rts\n"

/* the end of the program */
"_recall:\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
"   lea     64(sp),a0\n"
"   bsr.w   find\n"
"   bsr.w   settop\n"
"   lea     sentinel(pc),a1\n"
"   cmpa.l  data+" TOP "(pc),a1\n"
"   beq.s   2f\n"
"   suba.l  a0,a0\n"
"   bsr.w   unwindto\n"
"2: movem.l (sp)+,d0-d7/a0-a6\n"
"   rts\n"

/* the hook of errtraplib's newtrap, in supervisor mode: d1 = start, 0: no
   handler is live.  Changes d1 only */
"choose:\n"
"   movem.l a0-a1,-(sp)\n"
"   move    usp,a0\n"
"   movea.l data+" TOP "(pc),a1\n"
"   bra.s   2f\n"
"1: movea.l " PREV "(a1),a1\n"
"2: cmpa.l  (a1),a0\n"
"   bhi.s   1b\n"
"   tst.w   " KIND "(a1)\n"
"   bne.s   1b\n"
"   move.l  (a1),d1\n"
"   addq.l  #1,d1\n"
"   beq.s   3f\n"                      /* the sentinel */
"   lea     data(pc),a0\n"
"   move.l  a1," TAKER "(a0)\n"
"   lea     start(pc),a0\n"
"   move.l  a0,d1\n"
"3: movem.l (sp)+,a0-a1\n"
"   rts\n"

/* memlib's err1 asks before it frees the program's memory (setlive): d0 = 0,
   when no handler will take an error its caller raises and no Defer waits.
   Changes d0 only */
"live:\n"
"   movem.l a0-a1,-(sp)\n"
"   moveq   #0,d0\n"
UNLESS_SYSTEM("a0", "1f")
"   bra.s   3f\n"
"1: lea     data(pc),a1\n"
"   lea     12(sp),a0\n"              /* the caller's A7 */
"   tst.w   " MODE "(a1)\n"
"   bpl.s   2f\n"
"   suba.l  a0,a0\n"
"2: bsr.w   find\n"
"   move.l  (a1),d0\n"
"   addq.l  #1,d0\n"                  /* 0: the sentinel */
"3: movem.l (sp)+,a0-a1\n"
"   rts\n"

/* the handler choose has found takes the error with the message d0.  sp is
   still that of the error */
"leave:\n"
"   move.l  d0,-(sp)\n"
"   move.l  a0,-(sp)\n"
"   lea     8(sp),a0\n"
"   cmpa.l  data(pc),a0\n"
"   bls.s   1f\n"
"   bsr.w   find\n"                    /* entries of calls that have ended */
"   bsr.w   settop\n"
"1: movea.l data+" TOP "(pc),a1\n"
"   lea     norun(pc),a2\n"
"2: cmpa.l  (sp),a1\n"
"   beq.s   6f\n"
"   cmpi.w  #2," KIND "(a1)\n"
"   bne.s   5f\n"
"   move.l  " PLACE "(a1),d1\n"        /* a Defer has failed: the rest of its exit */
"   movea.l a1,a0\n"
"3: movea.l " PREV "(a0),a0\n"
"   cmpa.l  d1,a0\n"
"   beq.s   5f\n"
"   tst.w   " KIND "(a0)\n"
"   beq.s   4f\n"
"   move.l  a2," ROUTINE "(a0)\n"
"   bra.s   3b\n"
"4: tst.l   d1\n"                      /* a handler, this one or one further out */
"   bne.s   3b\n"
"5: movea.l " PREV "(a1),a1\n"
"   bra.s   2b\n"
"6: cmpa.l  data+" TOP "(pc),a1\n"
"   beq.s   7f\n"
"   bsr.w   unwind\n"
"7: movea.l (sp)+,a0\n"
"   move.l  (sp)+,d0\n"
"   lea     data(pc),a1\n"
"   bra.s   took\n"
"start:\n"
"   lea     data(pc),a1\n"
"   movea.l " TAKER "(a1),a0\n"
"   cmpa.l  " TOP "(a1),a0\n"
"   bne.s   leave\n"
"took:\n"
"   move.l  (a0),sp\n"
"   move.l  d0," MSG "(a0)\n"
"   move.l  d0," LASTMSG "(a1)\n"
"   move.l  " ROOT "(a1),a4\n"
"   tst.b   " CHK "(a1)\n"
"   beq.s   1f\n"
"   move.l  " GOSUBS "(a0),-4(a4)\n"
"   move.l  " FORS "(a0),-8(a4)\n"
"1: move.l  " MEMBASE "(a1),d1\n"
"   beq.s   3f\n"
"   movea.l d1,a1\n"
"   suba.l  a0,a0\n"                   /* down to the global list */
"   jsr     16(a1)\n"                  /* release, keeps d0 */
"   lea     data(pc),a1\n"
"   movea.l " TOP "(a1),a0\n"
"3: movea.l " HANDLER "(a0),a0\n"
"   tst.l   " SBASEAT "(a1)\n"
"   beq.s   2f\n"
"   move.l  " SBASE "(a1),a3\n"
"   move.l  " SBASEAT "(a1),a1\n"
"   move.l  a3,(a1)\n"
"2: jmp     (a0)\n"
);
