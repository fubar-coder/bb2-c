/*
 * seterrlib - system library 64010 ($D800-$D806), the port's, not in the
 * original: the registered SetErr handlers of a program (OpenSpec change
 * seterr-scope, #1466).  The compiler embeds it with compilerlib, so it
 * works with every library set; a program without a SetErr that contains
 * something gets nothing of it.
 *
 *   $D800 recset   SetErr: move.l #d<<16|K,-(a7) : pea handler(pc) :
 *                  jsr recset : addq.l #8,a7 : jmp behind the handler
 *   $D801 recclr   ClrErr, the end of a block, Pop: move.l #d<<16|K,-(a7) :
 *                  jsr recclr : addq.l #4,a7
 *   $D802 recend   End SetErr, and ErrFail inside a handler: as recset, with
 *                  that handler, the d of its SetErr and K at the statement
 *   $D803 recfail  ErrFail elsewhere: jsr recfail
 *   $D804 recdrop  Return: jmp recdrop in place of the rts; Pop Gosub: jsr
 *                  recdrop behind its code
 *   $D805 recret   Return with runtime error checking: jsr recret : rts
 *   $D806 recpop   Pop Gosub with it: jsr recpop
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
 * recend removes as recclr does and raises the message of the handler's own
 * record again, the last message if that has gone already (ClrErr in the
 * handler).  A record of its own without a message: it took no error, and
 * the program goes on.  The handler is found by its address and not as the
 * one that took the last error: it can have called a subroutine that took
 * one of its own.  recfail removes the newest record with a message and
 * those above it and raises that message, without one the last message.
 * Before the first error both do nothing.  The error is raised with TRAP #0
 * and the message in d0, the other registers as at the statement; on the
 * system stack the last message, the records left alone.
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
 * recdrop removes the handlers of the call that ends: P <= A7 at its entry.
 * A7 is there the slot of the Gosub's return address or, with runtime error
 * checking, at most the long above it (the entry in the list of Gosubs); the
 * handlers of outer calls lie above both.  recret and recpop are gosublib's gosubret
 * and gosubpop with recdrop at the end.  The compiler uses the three in a
 * program in which a call can run a SetErr (errscope.h, errscope_tests), in
 * its other programs and in procedures gosublib's.  Everything is kept but
 * the CCR; on the system stack no handler is removed.  They register nothing
 * with an errtraplib without sethook, whose seterr takes the stack pointer of
 * its call.
 *
 * An error: errtraplib's newtrap asks choose, in supervisor mode, for the
 * newest record with A7 <= P (sethook, $D206); none: the error goes to the
 * trap handler before.  An errtraplib without sethook (the CD's) has one
 * handler: recset registers start there, the removal of the last record
 * clears it; the error goes to the newest record.  start loads the
 * registers of the record and jumps to its handler with the message in d0.
 * Fixed (#1470): it also puts the string base, the library variable of
 * strings1lib, back to its value at the program's start and loads a3 from it.
 * A Function called while a statement builds a string moves the base, and an
 * error that leaves the Function leaves it there; the original goes on so.
 * Every statement of the main program, where the handlers stand, finds the
 * start value.
 * Fixed (#1471): start frees the local memory of the procedures the error
 * has left, through release of memlib's jump table (membase + 16), before the
 * handler runs; the original keeps it until the program ends.  The handlers
 * stand in the main program, so every local list goes and the global one stays.
 * The stack pointer is the handler's then: nothing below it is read, and an
 * error raised in the release goes to the newest live record, that is to start
 * again, with its own message.  release takes a list away before it frees its
 * blocks, so the next call goes on with the list below.
 * Fixed (#1472): memlib frees all memory of the program before it raises "Out
 * of Memory!".  The init gives it the address of live (setlive, membase + 20),
 * and it frees nothing when that finds a handler for the error.
 *
 * The init gets four longs on the stack from the compiler (makeinits,
 * libcall.c): 4(sp) runtime error checking, 8(sp) errtraplib's sethook, 0
 * without it, 12(sp) the address of the string base, 0 in a program without
 * strings1lib, 16(sp) memlib's jump table, 0 without memlib or when its
 * header lacks BL_RECOVER (the CD's).  A program can run again without being
 * loaded again, so it sets everything.
 */
#include "blitzlib.h"

void recset(void), recclr(void), recend(void), recfail(void);
void recdrop(void), recret(void), recpop(void);
void recinit(void), recfinit(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !syslibheader{64010,$d800,$d807,init,0,finit,0} */
BLITZ_SYSLIBHEADER7(64010, 0xd800, 0xd807, init, BL_NORET, finit, 0);
BLITZ_NULLSUB(recset, 0, 0);            /* $D800 recset */
BLITZ_NULLSUB(recclr, 0, 0);            /* $D801 recclr */
BLITZ_NULLSUB(recend, 0, 0);            /* $D802 recend */
BLITZ_NULLSUB(recfail, 0, 0);           /* $D803 recfail */
BLITZ_NULLSUB(recdrop, 0, 0);           /* $D804 recdrop */
BLITZ_NULLSUB(recret, 0, 0);            /* $D805 recret */
BLITZ_NULLSUB(recpop, 0, 0);            /* $D806 recpop */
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
#define LASTMSG "20(a3)"        /* the message of the last error taken, 0: none */
#define SBASEAT "24(a3)"        /* the address of the string base, 0: none */
#define SBASE  "28(a3)"         /* its value at the program's start */
#define MEMBASE "32(a3)"        /* memlib's jump table with release, 0: none */
#define FIRST  "36(a3)"         /* the first block */
#define FIRSTNEXT "40(a3)"
#define RSIZE  "24"             /* a record */
#define LAST   "176"            /* the offset of a block's last record */
#define BSIZE  "200"            /* a block: 8 + 8 * RSIZE */

BLITZ_ASM_BLOCK(seterrlib,
"   .globl  _recset,_recclr,_recend,_recfail,_recinit,_recfinit\n"
"   .globl  _recdrop,_recret,_recpop\n"
"data:   .long   -1,0,0,0\n"
"   .word   0,0\n"
"   .long   0,0,0,0\n"
"   .space  " BSIZE "\n"
"nomem:  .asciz  \"Out of Memory!\"\n"
"   .even\n"
"noreturn: .asciz \"Return without Gosub\"\n"
"   .even\n"

"_recinit:\n"
"   movem.l a0-a1/a3,-(sp)\n"           /* the arguments are at 16 */
"   lea     data(pc),a3\n"
"   move.l  a4," ROOT "\n"
"   clr.l   " LASTMSG "\n"
"   clr.l   " FIRST "\n"
"   clr.l   " FIRSTNEXT "\n"
"   move.w  18(sp)," CHK "\n"
"   clr.w   " HOOKED "\n"
"   move.l  28(sp),a1\n"
"   move.l  a1," MEMBASE "\n"
"   cmp.w   #0,a1\n"
"   beq.s   3f\n"
"   lea     live(pc),a0\n"
"   jsr     20(a1)\n"                  /* setlive */
"3:\n"
"   move.l  24(sp),a1\n"
"   move.l  a1," SBASEAT "\n"
"   cmp.w   #0,a1\n"
"   beq.s   2f\n"
"   move.l  (a1)," SBASE "\n"
"2: move.l  20(sp),a1\n"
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

/* the record before a0 of the block a1; Z set: there is none */
"before:\n"
"   subq.l  #8,a0\n"
"   cmp.l   a1,a0\n"
"   beq.s   1f\n"                      /* it was the first of its block */
"   lea     8-" RSIZE "(a0),a0\n"
"   rts\n"
"1: move.l  (a1),a1\n"
"   cmp.w   #0,a1\n"
"   beq.s   2f\n"
"   lea     " LAST "(a1),a0\n"
"2: rts\n"

/* the newest record removed; a0, a1 changed */
"remove:\n"
"   move.l  " TOP ",a0\n"
"   move.l  " BLK ",a1\n"
/* the record a0 of the block a1 and those above it removed */
"cut:\n"
"   bsr.s   before\n"
"   beq.s   none\n"
/* a0 of the block a1 is the newest */
"newest:\n"
"   move.l  a0," TOP "\n"
"   move.l  a1," BLK "\n"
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

/* the records whose stack has gone removed: P < d0 = A7 of the statement;
   a0, a1 changed */
"ended:\n"
"   cmp.l   " TOPSP ",d0\n"
"   bls.s   1f\n"
"   bsr.s   remove\n"
"   bra.s   ended\n"
"1: rts\n"

/* the removal: d0 = A7 of the statement, a2 = d.w, K.w; d1, d2, a0, a1
   changed.  a6 is the address of a handler, else that of none: of its
   newest record, if it is removed here, the message in d3, a6 = 0 */
"scope:\n"
"   bsr.s   ended\n"
"   move.w  (a2),d1\n"
"   moveq   #0,d2\n"
"   move.w  2(a2),d2\n"
"   add.l   d0,d2\n"
"1: cmp.l   " TOPSP ",d2\n"             /* while P <= A7+K and its d >= d */
"   bcs.s   3f\n"
"   move.l  " TOP ",a0\n"
"   cmp.w   8(a0),d1\n"
"   bgt.s   3f\n"
"   cmp.l   4(a0),a6\n"
"   bne.s   2f\n"
"   move.l  12(a0),d3\n"
"   suba.l  a6,a6\n"
"2: bsr.s   remove\n"
"   bra.s   1b\n"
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

"_recend:\n"
"   movem.l d0-d3/a0-a3/a6,-(sp)\n"
"   lea     data(pc),a3\n"
"   move.l  " LASTMSG ",d3\n"
"   beq.s   1f\n"
"   lea     48(sp),a0\n"
"   move.l  a0,d0\n"
"   bsr.w   onsys\n"
"   beq.s   raise\n"
"   lea     44(sp),a2\n"
"   move.l  -4(a2),a6\n"
"   bsr.w   scope\n"
"   tst.l   d3\n"
"   bne.s   raise\n"
"1: movem.l (sp)+,d0-d3/a0-a3/a6\n"
"   rts\n"
/* the error with the message d3, from recend and recfail */
"raise:\n"
"   move.l  d3,(sp)\n"                 /* as d0 */
"   movem.l (sp)+,d0-d3/a0-a3/a6\n"
"   trap    #0\n"
"   rts\n"

"_recfail:\n"
"   movem.l d0-d3/a0-a3/a6,-(sp)\n"
"   lea     data(pc),a3\n"
"   move.l  " LASTMSG ",d3\n"
"   beq.s   1b\n"
"   lea     40(sp),a0\n"
"   move.l  a0,d0\n"
"   bsr.w   onsys\n"
"   beq.s   raise\n"
"   bsr.w   ended\n"
"   move.l  " TOP ",a0\n"
"   cmp.w   #0,a0\n"
"   beq.s   raise\n"
"   move.l  " BLK ",a1\n"
"1: tst.l   12(a0)\n"
"   bne.s   2f\n"
"   bsr.w   before\n"
"   bne.s   1b\n"
"   bra.s   raise\n"
"2: move.l  12(a0),d3\n"
"   bsr.w   cut\n"
"   bra.s   raise\n"

/* at entry: (sp) the own return address, 4(sp) the Gosub's, 8(sp) the
   previous head of the list of Gosubs (gosublib) */
"_recpop:\n"
"   move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   movea.l (sp)+,a0\n"                /* keeps the CCR */
"   bne.s   notgosub\n"
"   move.l  8(sp),-4(a4)\n"
"   move.l  (sp),8(sp)\n"              /* the own return address */
"   addq.l  #8,sp\n"
"   bra.s   _recdrop\n"
"notgosub:\n"
"   move.l  #noreturn,d0\n"
"   trap    #0\n"
"_recret:\n"
"   move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   bne.s   1f\n"
"   move.l  (a0),-4(a4)\n"
"   move.l  8(sp),(a0)\n"              /* the Gosub's return address */
"   move.l  4(sp),-(a0)\n"             /* the own return address */
"   movea.l (sp),a0\n"
"   addq.l  #8,sp\n"
"_recdrop:\n"
"   cmpa.l  data(pc),sp\n"             /* TOPSP */
"   bcc.s   2f\n"
"   rts\n"
"1: movea.l (sp)+,a0\n"
"   bra.s   notgosub\n"
"2: movem.l d0/a0-a1/a3/a6,-(sp)\n"
"   lea     20(sp),a0\n"
"   move.l  a0,d0\n"
"   bsr.w   onsys\n"
"   beq.s   3f\n"
"   lea     data(pc),a3\n"
"   addq.l  #1,d0\n"                   /* P <= A7 */
"   bsr.w   ended\n"
"3: movem.l (sp)+,d0/a0-a1/a3/a6\n"
"   rts\n"

/* the newest record with a2 <= P: its address in d1, 0 and Z set: none; a1
   its block; a0 changed */
"find:\n"
"   move.l  " TOP ",d1\n"
"   beq.s   2f\n"
"   move.l  d1,a0\n"
"   move.l  " BLK ",a1\n"
"1: move.l  a0,d1\n"
"   cmp.l   (a0),a2\n"
"   bls.s   3f\n"
"   bsr.w   before\n"
"   bne.s   1b\n"
"   moveq   #0,d1\n"
"2: rts\n"
"3: tst.l   d1\n"
"   rts\n"

/* the hook of errtraplib's newtrap, in supervisor mode: d1 = start, 0: no
   record is live.  Changes d1 only */
"choose:\n"
"   movem.l a0-a3,-(sp)\n"
"   lea     data(pc),a3\n"
"   move    usp,a2\n"
"   bsr.s   find\n"
"   beq.s   1f\n"
"   bsr.w   newest\n"
"   lea     start(pc),a0\n"
"   move.l  a0,d1\n"
"1: movem.l (sp)+,a0-a3\n"
"   rts\n"

/* memlib's err1 asks before it frees the program's memory (setlive): d0 = 0,
   when no handler will take an error its caller raises.  Changes d0 only */
"live:\n"
"   movem.l d1/a0-a3/a6,-(sp)\n"
"   moveq   #0,d1\n"
"   lea     28(sp),a0\n"              /* the caller's A7 */
"   move.l  a0,a2\n"
"   bsr.w   onsys\n"
"   beq.s   2f\n"
"   lea     data(pc),a3\n"
"   tst.w   " HOOKED "\n"
"   bne.s   1f\n"
"   suba.l  a2,a2\n"                  /* the newest one takes it, live or not */
"1: bsr.s   find\n"
"2: move.l  d1,d0\n"
"   movem.l (sp)+,d1/a0-a3/a6\n"
"   rts\n"

/* the newest record takes the error with the message d0; the data at a1,
   since a3 belongs to the program */
"start:\n"
"   lea     data(pc),a1\n"
"   move.l  4(a1),a0\n"
"   move.l  (a0),sp\n"
"   move.l  d0,12(a0)\n"
"   move.l  d0,20(a1)\n"               /* LASTMSG */
"   move.l  12(a1),a4\n"
"   tst.w   16(a1)\n"
"   beq.s   1f\n"
"   move.l  16(a0),-4(a4)\n"
"   move.l  20(a0),-8(a4)\n"
"1: move.l  32(a1),d1\n"               /* MEMBASE */
"   beq.s   3f\n"
"   movea.l d1,a1\n"
"   suba.l  a0,a0\n"                   /* down to the global list */
"   jsr     16(a1)\n"                  /* release, keeps d0 */
"   lea     data(pc),a1\n"
"   movea.l 4(a1),a0\n"
"3: move.l  4(a0),a0\n"
"   tst.l   24(a1)\n"                  /* SBASEAT */
"   beq.s   2f\n"
"   move.l  28(a1),a3\n"               /* SBASE */
"   move.l  24(a1),a1\n"
"   move.l  a3,(a1)\n"
"2: jmp     (a0)\n"
);
