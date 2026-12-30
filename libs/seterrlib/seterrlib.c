/*
 * seterrlib - system library 64010 ($D800-$D801), the port's, not in the
 * original: the registered SetErr handlers of a program (OpenSpec change
 * seterr-scope, #1466).  The compiler embeds it with compilerlib, so it
 * works with every library set; a program without a SetErr that contains
 * something gets nothing of it.
 *
 *   $D800 recset   SetErr: move.l #d<<16|K,-(a7) : pea handler(pc) :
 *                  jsr recset : addq.l #8,a7 : jmp behind the handler
 *   $D801 recclr   ClrErr, the end of a block, Pop: move.l #d<<16|K,-(a7) :
 *                  jsr recclr : addq.l #4,a7
 *
 * (The arguments are not behind the jsr: a debugger may run a library call
 * through with a replaced return address, docs/blitz2/call-frames.md.)
 * d is the number of blocks open around the statement in the source, K the
 * bytes they have on the stack there (programs/blitz2/src/errscope.h).
 * Both routines remove the handlers whose stack has gone (P < A7), then
 * those of the running call from the depth d on (P <= A7+K); recset adds
 * its own.  Everything is kept but the CCR.  On the system stack (a SetInt
 * routine) neither does anything: the handlers are those of the
 * interrupted program.
 *
 * A handler has a record, the newest on top:
 *
 *   0  P, the stack pointer at its SetErr
 *   4  the handler's address
 *   8  d, a word (10: free)
 *   12 the message of the error it took, 0: none
 *   16 with runtime error checking the head of the list of Gosubs,
 *   20 and that of the list of For loops (gosublib)
 *
 * Eight records are a block: 0 the block before, 4 the one behind, 8 the
 * records.  The first is part of the library, the others come from
 * AllocMem and stay until the program ends.  Without memory for one recset
 * raises "Out of Memory!" and has changed nothing: a block is needed only
 * when no record was removed.
 *
 * An error: errtraplib's newtrap asks choose, in supervisor mode, for the
 * newest record with A7 <= P (sethook, $D206); none: the error goes to the
 * trap handler before.  An errtraplib without sethook (the CD's) has one
 * handler: recset registers start there, the removal of the last record
 * clears it; the error goes to the newest record.  start loads the
 * registers of the record and jumps to its handler with the message in d0.
 *
 * The init gets two longs on the stack from the compiler (makeinits,
 * libcall.c): 4(sp) runtime error checking, 8(sp) errtraplib's sethook, 0
 * without it.  A program can run again without being loaded again, so it
 * sets everything.
 */
#include "blitzlib.h"

void recset(void), recclr(void), recinit(void), recfinit(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !syslibheader{64010,$d800,$d802,init,0,finit,0} */
BLITZ_SYSLIBHEADER7(64010, 0xd800, 0xd802, init, BL_NORET, finit, 0);
BLITZ_NULLSUB(recset, 0, 0);            /* $D800 recset */
BLITZ_NULLSUB(recclr, 0, 0);            /* $D801 recclr */
BLITZ_NULLSUB_AT(init, recinit, 0, 0);
BLITZ_NULLSUB_AT(finit, recfinit, 0, 0);
BLITZ_LIBFIN();

/* The data are addressed at a3 (data): */
#define TOPSP  "(a3)"           /* P of the newest record, -1: none */
#define TOP    "4(a3)"          /* the newest record, 0: none */
#define BLK    "8(a3)"          /* its block (none: undefined) */
#define ROOT   "12(a3)"         /* a4 of the main program */
#define CHK    "16(a3)"         /* runtime error checking (a word) */
#define HOOKED "18(a3)"         /* errtraplib asks choose (a word) */
#define FIRST  "20(a3)"         /* the first block */
#define FIRSTNEXT "24(a3)"
#define RSIZE  "24"             /* a record */
#define LAST   "176"            /* the offset of a block's last record */
#define BSIZE  "200"            /* a block: 8 + 8 * RSIZE */

BLITZ_ASM_BLOCK(seterrlib,
"   .globl  _recset,_recclr,_recinit,_recfinit\n"
"data:   .long   -1,0,0,0\n"
"   .word   0,0\n"
"   .space  " BSIZE "\n"
"nomem:  .asciz  \"Out of Memory!\"\n"
"   .even\n"

"_recinit:\n"
"   movem.l a0-a1/a3,-(sp)\n"           /* the arguments are at 16 */
"   lea     data(pc),a3\n"
"   move.l  a4," ROOT "\n"
"   clr.l   " FIRST "\n"
"   clr.l   " FIRSTNEXT "\n"
"   move.w  18(sp)," CHK "\n"
"   clr.w   " HOOKED "\n"
"   move.l  20(sp),a1\n"
"   cmp.w   #0,a1\n"
"   beq.s   1f\n"
"   not.w   " HOOKED "\n"
"   lea     choose(pc),a0\n"
"   jsr     (a1)\n"                     /* sethook */
"1: bsr.s   none\n"
"   movem.l (sp)+,a0-a1/a3\n"
"   rts\n"

"_recfinit:\n"
"   movem.l d0-d1/a0-a1/a3/a6,-(sp)\n"
"   lea     data(pc),a3\n"
"   bsr.s   none\n"
"   move.l  4.w,a6\n"
"   move.l  " FIRSTNEXT ",d0\n"
"1: beq.s   2f\n"
"   move.l  d0,a1\n"
"   move.l  4(a1),-(sp)\n"
"   move.l  #" BSIZE ",d0\n"
"   jsr     -210(a6)\n"                 /* FreeMem */
"   move.l  (sp)+,d0\n"
"   bra.s   1b\n"
"2: movem.l (sp)+,d0-d1/a0-a1/a3/a6\n"
"   rts\n"

/* the newest record removed; a0, a1 changed */
"remove:\n"
"   move.l  " TOP ",a0\n"
"   move.l  " BLK ",a1\n"
"   addq.l  #8,a1\n"
"   cmp.l   a1,a0\n"
"   bne.s   1f\n"
"   move.l  -8(a1),a1\n"                /* it was the first of its block */
"   cmp.w   #0,a1\n"
"   beq.s   none\n"
"   move.l  a1," BLK "\n"
"   lea     " BSIZE "(a1),a0\n"
"1: lea     -" RSIZE "(a0),a0\n"
"   move.l  a0," TOP "\n"
"   move.l  (a0)," TOPSP "\n"
"   rts\n"
/* no record */
"none:\n"
"   clr.l   " TOP "\n"
"   move.l  #-1," TOPSP "\n"
"   tst.w   " HOOKED "\n"
"   bne.s   1f\n"
"   jsr     _blitz_tok+0x8000d202\n"    /* clrerr, keeps everything */
"1: rts\n"

/* Z set: a0 is an address of the system stack (SysStkLower to SysStkUpper);
   a6 = ExecBase */
"onsys:\n"
"   move.l  4.w,a6\n"
"   cmp.l   58(a6),a0\n"
"   bcs.s   1f\n"
"   cmp.l   54(a6),a0\n"
"   bhi.s   1f\n"
"   cmp.w   d0,d0\n"
"1: rts\n"

/* the removal: d0 = A7 of the statement, a2 = d.w, K.w; d1, d2, a0, a1
   changed */
"scope:\n"
"   cmp.l   " TOPSP ",d0\n"             /* while P < A7 */
"   bls.s   1f\n"
"   bsr.s   remove\n"
"   bra.s   scope\n"
"1: move.w  (a2),d1\n"
"   moveq   #0,d2\n"
"   move.w  2(a2),d2\n"
"   add.l   d0,d2\n"
"2: cmp.l   " TOPSP ",d2\n"             /* while P <= A7+K and its d >= d */
"   bcs.s   3f\n"
"   move.l  " TOP ",a0\n"
"   cmp.w   8(a0),d1\n"
"   bgt.s   3f\n"
"   bsr.s   remove\n"
"   bra.s   2b\n"
"3: rts\n"

"_recclr:\n"
"   movem.l d0-d2/a0-a3/a6,-(sp)\n"
"   lea     36(sp),a2\n"
"   lea     40(sp),a0\n"
"   move.l  a0,d0\n"
"   bsr.s   onsys\n"
"   beq.s   1f\n"
"   lea     data(pc),a3\n"
"   bsr.s   scope\n"
"1: movem.l (sp)+,d0-d2/a0-a3/a6\n"
"   rts\n"

"_recset:\n"
"   movem.l d0-d3/a0-a3/a6,-(sp)\n"
"   lea     44(sp),a2\n"
"   lea     48(sp),a0\n"
"   move.l  a0,d0\n"
"   bsr.s   onsys\n"
"   beq.w   6f\n"
"   lea     data(pc),a3\n"
"   bsr.s   scope\n"
"   lea     " FIRST ",a1\n"
"   move.l  " TOP ",d3\n"
"   beq.s   3f\n"
"   move.l  d3,a0\n"
"   move.l  " BLK ",a1\n"
"   lea     " LAST "(a1),a1\n"
"   cmp.l   a1,a0\n"
"   lea     " RSIZE "(a0),a0\n"
"   bne.s   4f\n"
"   move.l  4-" LAST "(a1),d3\n"        /* the block behind */
"   bne.s   2f\n"
"   move.l  d0,-(sp)\n"
"   move.l  #" BSIZE ",d0\n"
"   move.l  #0x10001,d1\n"              /* MEMF_PUBLIC, MEMF_CLEAR */
"   jsr     -198(a6)\n"                 /* AllocMem */
"   move.l  d0,d3\n"
"   movem.l (sp)+,d0\n"                 /* keeps the CCR */
"   beq.s   7f\n"
"   move.l  d3,a0\n"
"   move.l  " BLK ",a1\n"
"   move.l  a1,(a0)\n"
"   move.l  d3,4(a1)\n"
"2: move.l  d3,a1\n"
"3: move.l  a1," BLK "\n"
"   lea     8(a1),a0\n"
"4: move.l  d0,(a0)\n"                  /* the new record */
"   move.w  (a2),8(a0)\n"
"   move.l  -4(a2),4(a0)\n"
"   clr.l   12(a0)\n"
"   tst.w   " CHK "\n"
"   beq.s   5f\n"
"   move.l  -4(a4),16(a0)\n"
"   move.l  -8(a4),20(a0)\n"
"5: move.l  a0," TOP "\n"
"   move.l  d0," TOPSP "\n"
"   tst.w   " HOOKED "\n"
"   bne.s   6f\n"
"   pea     start(pc)\n"
"   move.l  (sp)+,d0\n"
"   jsr     _blitz_tok+0x8000d201\n"    /* seterr, changes a0 */
"6: movem.l (sp)+,d0-d3/a0-a3/a6\n"
"   rts\n"
"7: movem.l (sp)+,d0-d3/a0-a3/a6\n"
"   move.l  #nomem,d0\n"
"   trap    #0\n"

/* the hook of errtraplib's newtrap, in supervisor mode: d1 = start, 0: no
   record is live.  Changes d1 only */
"choose:\n"
"   movem.l a0-a3,-(sp)\n"
"   lea     data(pc),a3\n"
"   move    usp,a2\n"
"   moveq   #0,d1\n"
"   move.l  " TOP ",a0\n"
"   cmp.w   #0,a0\n"
"   beq.s   4f\n"
"   move.l  " BLK ",a1\n"
"1: cmp.l   (a0),a2\n"
"   bls.s   3f\n"
"   lea     -8(a0),a0\n"
"   cmp.l   a1,a0\n"
"   beq.s   2f\n"
"   lea     8-" RSIZE "(a0),a0\n"
"   bra.s   1b\n"
"2: move.l  (a1),a1\n"                  /* the block before */
"   cmp.w   #0,a1\n"
"   beq.s   4f\n"
"   lea     " LAST "(a1),a0\n"
"   bra.s   1b\n"
"3: move.l  a0," TOP "\n"
"   move.l  a1," BLK "\n"
"   move.l  (a0)," TOPSP "\n"
"   lea     start(pc),a0\n"
"   move.l  a0,d1\n"
"4: movem.l (sp)+,a0-a3\n"
"   rts\n"

/* the newest record takes the error with the message d0; the data at a1,
   since a3 belongs to the program */
"start:\n"
"   lea     data(pc),a1\n"
"   move.l  4(a1),a0\n"
"   move.l  (a0),sp\n"
"   move.l  d0,12(a0)\n"
"   move.l  12(a1),a4\n"
"   tst.w   16(a1)\n"
"   beq.s   1f\n"
"   move.l  16(a0),-4(a4)\n"
"   move.l  20(a0),-8(a4)\n"
"1: move.l  4(a0),a0\n"
"   jmp     (a0)\n"
);
