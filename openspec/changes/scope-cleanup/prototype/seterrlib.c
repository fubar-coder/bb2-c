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
 *   $D80B recfix   variant F (-DFRAME), a Defer of a procedure with a place in its frame:
 *                  moveq #d,d0 : lea place(a4),a1 : lea routine(pc),a0 : jsr recfix : jmp
 *   $D80C recfixe  variant F, the end of the block of that Defer: tst.l place(a4) : beq.s behind :
 *                  lea place(a4),a1 : jsr recfixe
 *   $D80D recblk   the end of a block with a Defer of its own, the arguments of recclr: the same as
 *                  recclr, but it saves all registers first and has a short way for one Defer
 *
 * An entry (a record of 32 bytes; a place in the frame has the first 24):
 *
 *                 handler                          Defer
 *   0             P, A7 at the statement           the same
 *   4  word       0                                1
 *   6  word       d                                the same
 *   8             the entry before it              the same
 *   12            the record behind it             the same
 *   16            the handler                      the routine
 *   20            the message of its error         a4 at the Defer
 *   24            the head of the Gosubs           free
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
 * unwind runs entries: the head goes to the entry before, then the routine runs.  The outermost
 * exit that runs something keeps its place in PLACE, the entry that stays (-1: End, which has
 * none); exits inside one another leave it as it is.  An error that finds a place comes from a
 * Defer: the entries down to the place go without running.  When the handler that takes the error
 * lies above the place it stays, and the Defers between the two get an empty routine; at End they
 * stay as they are.
 *
 * An error: choose (supervisor mode) only notes the handler, start runs what lies above it with the
 * stack pointer of the error and goes on as before.
 *
 * Not in the prototype: an errtraplib without sethook (the CD's) with Defers, and Pop Gosub behind
 * RunErrsOff, where the compiler has to call the runtime before it takes the address off.
 */
#include "blitzlib.h"

void recset(void), recclr(void), recend(void), recclh(void);
void recdrop(void), recret(void), recpop(void), rectop(void);
void recdef(void), recproc(void), recall(void), recfix(void), recfixe(void), recblk(void);
void recinit(void), recfinit(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !syslibheader{64010,$d800,$d80e,init,0,finit,0} */
BLITZ_SYSLIBHEADER7(64010, 0xd800, 0xd80e, init, BL_NORET, finit, 0);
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
BLITZ_NULLSUB(recfix, 0, 0);            /* $D80B recfix */
BLITZ_NULLSUB(recfixe, 0, 0);           /* $D80C recfixe */
BLITZ_NULLSUB(recblk, 0, 0);            /* $D80D recblk */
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
#define PLACE  "36"             /* the place of the outermost running exit, 0: none, -1: End */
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

#ifdef FRAME
#define GROWB   "w"            /* a branch over the longer add */
/* the entry below a free record may lie in a frame: every add writes the link */
#define LINKPREV "   move.l  data+" TOP "(pc)," PREV "(a1)\n"
#define UNUSED   "   clr.l   (a3)\n"
#else
#define GROWB   "s"
#define LINKPREV ""
#define UNUSED   ""
#endif

BLITZ_ASM_BLOCK(seterrlib,
"   .globl  _recset,_recclr,_recend,_recinit,_recfinit,_recclh\n"
"   .globl  _recdrop,_recret,_recpop,_rectop\n"
"   .globl  _recdef,_recproc,_recall,_recfix,_recfixe,_recblk\n"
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
"   clr.l   " PLACE "(a3)\n"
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
   Defers among them run.  There is at least one.  The caller saves the registers */
"unwind:\n"
"   lea     data(pc),a2\n"
"   move.l  " PLACE "(a2),-(sp)\n"
"   bne.s   1f\n"
"   move.l  a1," PLACE "(a2)\n"
"1: move.l  a1,-(sp)\n"
"2: movea.l " TOP "(a2),a3\n"
"   movea.l " PREV "(a3),a0\n"
"   move.l  (a0),(a2)\n"
"   move.l  a0," TOP "(a2)\n"
"   move.w  " DEPTH "(a0)," TOPDEPTH "(a2)\n"
"   tst.w   " KIND "(a3)\n"
"   beq.s   3f\n"
UNUSED
"   movem.l " ROUTINE "(a3),a0/a4\n"
"   movea.l " A5AT "(a2),a5\n"
"   jsr     (a0)\n"
"   lea     data(pc),a2\n"
"3: movea.l (sp),a1\n"
"   cmpa.l  " TOP "(a2),a1\n"
"   bne.s   2b\n"
"   addq.l  #4,sp\n"
"   move.l  (sp)+," PLACE "(a2)\n"
"norun:\n"
"   rts\n"

/* a0 = A7 of the statement, a1 = A7+K, d0.w = d: the entries of calls that have ended go, those of
   the running call deeper than d go and their Defers run.  a2 = the newest entry then; everything
   else is kept.  Not on the system stack */
"trim:\n"
"   cmpa.l  data(pc),a0\n"
"   bhi.s   5f\n"
"1: movea.l data+" TOP "(pc),a2\n"
"   cmpa.l  (a2),a1\n"
"   bcs.s   4f\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   bge.s   4f\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
"2: movea.l " PREV "(a2),a2\n"
"   cmpa.l  (a2),a1\n"
"   bcs.s   3f\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   blt.s   2b\n"
"3: movea.l a2,a1\n"
"   bsr.s   unwind\n"
"   movem.l (sp)+,d0-d7/a0-a6\n"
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
"   bcc." GROWB "   inside\n"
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
LINKPREV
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
LINKPREV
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
"10: movem.l d1-d7/a2-a6,-(sp)\n"       /* a1 is a Defer: find the entry that stays */
"1: movea.l " PREV "(a1),a1\n"
"   cmpa.l  (a1),a0\n"
"   bcs.s   2f\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   ble.s   1b\n"
"2: bsr.w   unwind\n"
"   movem.l (sp)+,d1-d7/a2-a6\n"
"   bra.w   6b\n"

/* the end of a block with a Defer of its own: 4(sp) = d.w, 6(sp) = K.w */
"_recblk:\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
"   lea     data(pc),a2\n"
"   movea.l " TOP "(a2),a3\n"
"   lea     68(sp),a1\n"
"   cmpa.l  (a3),a1\n"
"   bhi.s   4f\n"                      /* entries of calls that have ended */
"   movem.w 64(sp),d0-d1\n"
"   adda.w  d1,a1\n"
"   cmpa.l  (a3),a1\n"
"   bcs.s   3f\n"
"   cmp.w   " DEPTH "(a3),d0\n"
"   bgt.s   3f\n"
"   movea.l " PREV "(a3),a0\n"
"   cmpa.l  (a0),a1\n"
"   bcs.s   1f\n"
"   cmp.w   " DEPTH "(a0),d0\n"
"   ble.s   5f\n"
"1: move.l  (a0),(a2)\n"               /* one entry: a4 and a5 are right */
"   move.l  a0," TOP "(a2)\n"
"   move.w  " DEPTH "(a0)," TOPDEPTH "(a2)\n"
"   tst.w   " KIND "(a3)\n"
"   beq.s   3f\n"
UNUSED
"   move.l  " PLACE "(a2),-(sp)\n"
"   bne.s   2f\n"
"   move.l  a0," PLACE "(a2)\n"
"2: movea.l " ROUTINE "(a3),a0\n"
"   jsr     (a0)\n"
"   lea     data(pc),a2\n"
"   move.l  (sp)+," PLACE "(a2)\n"
"3: movem.l (sp)+,d0-d7/a0-a6\n"
"   rts\n"
"4: movem.l (sp)+,d0-d7/a0-a6\n"
"   bra.w   _recclr\n"
"5: movea.l " PREV "(a0),a0\n"
"   cmpa.l  (a0),a1\n"
"   bcs.s   6f\n"
"   cmp.w   " DEPTH "(a0),d0\n"
"   ble.s   5b\n"
"6: movea.l a0,a1\n"
"   bsr.w   unwind\n"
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
"2: movem.l d0-d7/a2-a6,-(sp)\n"
"   cmpa.l  data(pc),a0\n"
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
"5: movem.l (sp)+,d0-d7/a2-a6\n"
"   rts\n"

/* the end of the procedure with the frame a4: its entries, P < a4 */
"_recproc:\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
UNLESS_SYSTEM("a0", "1f")
"   bra.s   4f\n"
"1: lea     64(sp),a0\n"
"   cmpa.l  data(pc),a0\n"
"   bls.s   2f\n"
"   bsr.w   find\n"
"   bsr.w   settop\n"
"2: movea.l a4,a0\n"
"   bsr.w   find\n"
"   cmpa.l  data+" TOP "(pc),a1\n"
"   beq.s   4f\n"
"   bsr.w   unwind\n"
"4: movem.l (sp)+,d0-d7/a0-a6\n"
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
"   lea     data(pc),a2\n"
"   move.l  " PLACE "(a2),-(sp)\n"
"   bne.s   1f\n"
"   moveq   #-1,d0\n"
"   move.l  d0," PLACE "(a2)\n"
"1: bsr.w   unwind\n"
"   lea     data(pc),a2\n"
"   move.l  (sp)+," PLACE "(a2)\n"
"2: movem.l (sp)+,d0-d7/a0-a6\n"
"   rts\n"

#ifdef FRAME
/* d0 = d, a0 = the routine, a1 = the place in the frame a4; changes d0, a0, a1 */
"_recfix:\n"
"   tst.l   (a1)\n"                    /* P: the entry is in the chain */
"   bne.s   3f\n"
"   move.l  a2,-(sp)\n"
"   cmpa.l  data(pc),a4\n"
"   bhi.s   4f\n"
"   movea.l 4.w,a2\n"
"   cmpa.l  58(a2),sp\n"
"   bcc.s   5f\n"
"1: lea     data(pc),a2\n"
DEFERIN("a1")
"   movea.l " TOP "(a2),a0\n"
"   move.l  a0," PREV "(a1)\n"
"   move.l  " NEXT "(a0)," NEXT "(a1)\n"
"   lea     8(sp),a0\n"
"   move.l  a0,(a1)\n"
"   move.l  a0,(a2)+\n"
"   move.l  a1,(a2)+\n"
"   move.w  d0,(a2)+\n"
"2: movea.l (sp)+,a2\n"
"3: rts\n"
"4: lea     8(sp),a2\n"
"   cmpa.l  data(pc),a2\n"
"   bhi.s   6f\n"
"   cmp.w   data+" TOPDEPTH "(pc),d0\n"
"   bge.s   1b\n"
"   bra.s   7f\n"
"5: cmpa.l  54(a2),sp\n"
"   bhi.s   1b\n"
"   bra.s   2b\n"
"6:\n"
UNLESS_SYSTEM("a2", "7f")
"   bra.s   2b\n"
"7: movem.l a0-a1,-(sp)\n"
"   lea     16(sp),a0\n"
"   lea     -1(a4),a1\n"
"   bsr.w   trim\n"
"   movem.l (sp)+,a0-a1\n"
"   bra.s   1b\n"

/* a1 = the place, in use */
"_recfixe:\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
"   lea     data(pc),a2\n"
"   cmpa.l  " TOP "(a2),a1\n"
"   movea.l " PREV "(a1),a0\n"
"   bne.s   1f\n"
"   move.l  (a0),(a2)\n"
"   move.l  a0," TOP "(a2)\n"
"   move.w  " DEPTH "(a0)," TOPDEPTH "(a2)\n"
"   clr.l   (a1)\n"
"   move.l  " PLACE "(a2),-(sp)\n"
"   bne.s   3f\n"
"   move.l  a0," PLACE "(a2)\n"
"3: movea.l " ROUTINE "(a1),a0\n"
"   jsr     (a0)\n"
"   lea     data(pc),a2\n"
"   move.l  (sp)+," PLACE "(a2)\n"
"   bra.s   2f\n"
"1: movea.l a0,a1\n"                    /* entries of blocks inside are left */
"   bsr.w   unwind\n"
"2: movem.l (sp)+,d0-d7/a0-a6\n"
"   rts\n"
#else
"_recfix:\n"
"_recfixe:\n"
"   rts\n"
#endif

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
"   move.l  " PLACE "(a1),d1\n"
"   beq.s   5f\n"
"   clr.l   " PLACE "(a1)\n"           /* the error came from a Defer */
"   addq.l  #1,d1\n"
"   beq.s   4f\n"                      /* at End */
"   subq.l  #1,d1\n"
"   movea.l " TOP "(a1),a1\n"
"1: cmpa.l  d1,a1\n"                   /* which is nearer, the place or the handler? */
"   beq.s   3f\n"
"   cmpa.l  a0,a1\n"
"   beq.s   2f\n"
"   movea.l " PREV "(a1),a1\n"
"   bra.s   1b\n"
"2: lea     norun(pc),a4\n"
"   bra.s   22f\n"
"21: tst.w  " KIND "(a1)\n"
"   beq.s   22f\n"
"   move.l  a4," ROUTINE "(a1)\n"
"22: movea.l " PREV "(a1),a1\n"
"   cmpa.l  d1,a1\n"
"   bne.s   21b\n"
"4: movea.l (sp),a1\n"
"3: bsr.w   settop\n"
"5: lea     8(sp),a0\n"
"   cmpa.l  data(pc),a0\n"
"   bls.s   6f\n"
"   bsr.w   find\n"                    /* entries of calls that have ended */
"   bsr.w   settop\n"
"6: movea.l (sp),a1\n"
"   cmpa.l  data+" TOP "(pc),a1\n"
"   beq.s   7f\n"
"   bsr.w   unwind\n"
"7: movea.l (sp)+,a0\n"
"   move.l  (sp)+,d0\n"
"   lea     data(pc),a1\n"
"   bra.s   took\n"
"start:\n"
"   lea     data(pc),a1\n"
"   movea.l " TAKER "(a1),a0\n"
"   tst.l   " PLACE "(a1)\n"
"   bne.s   leave\n"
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
