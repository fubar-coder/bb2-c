/*
 * seterrlib - system library 64010 ($D800-$D813), the port's, not in the
 * original: the runtime of SetErr and Defer (OpenSpec changes seterr-scope, #1466,
 * scope-cleanup and defer-block-heads, #1477).  The compiler embeds it with
 * compilerlib, so it works with every library set; a program without a
 * Defer and without a SetErr that contains something gets nothing of it.
 *
 * Each call that can have a Defer, a running Statement or Function, a running
 * subroutine behind a Gosub and the main program, has one Defer block: a head and a
 * place for each Defer that can wait and each handler that can be installed.  The
 * compiler counts the places and gives each statement its own (programs/blitz2/src/
 * errscope.h), so nothing is searched and no block grows.  A place holds 0 or the
 * address of the routine of a Defer, which is its statement and an rts.  The further in
 * a block of the program, the higher its places.  So "the last place first" is from
 * the inside out, the last Defer first.
 *
 * At the start of the variable area of a program that has a Defer or a SetErr that counts
 * (dblkvars, stmts.c), A5 -32768:
 *
 *   GTOPP   P of the newest Defer block that is not in a frame
 *   GTOP    that block: of a call by Gosub, or the main program's
 *   PTOP    the newest Defer block in a frame: the address of its last place + 1, so odd;
 *           -1: none
 *   INTS    a byte: the program has a SetInt routine
 *   CHK     a byte: bit 0 runtime error checking, bit 7 errtraplib has one handler, no sethook
 *   HDL     a byte: 0: a block has no place for a handler, 1: it has one, -1: several, or
 *           CHK has bit 7.  (A byte free)
 *   the Defer block of the main program
 *   the store: eight Defer blocks for calls by Gosub, if a Gosub can run a Defer or a
 *   SetErr.  Eight more at a time come from AllocMem and stay until the program ends
 *
 * The Defer block of the main program and one of the store, from its base B:
 *
 *   B-4N..B-4  the places of the Defers, the first at B-4
 *   B+0        the block before it, of a call further out; 0: none (the main program's)
 *   B+4        P, the stack pointer of its call: that of its statements outside every For
 *              and Select that has values on the stack
 *   B+8        the block behind it, which is free; 0: none yet
 *   B+12       the places of the handlers: address, message of the error it took (0:
 *              none), stack pointer, and with runtime error checking the two heads
 *              (-4(a4), -8(a4), gosublib).  Address 0: no handler
 *
 * It has no A4: that is the one of the next block in a frame further out, a subroutine's
 * of a procedure, else the main program's.
 *
 * The Defer block of a procedure lies in its frame, directly below A4, with runtime error
 * checking below the two heads: the link, PTOP as it was before, and below that the
 * places.  The link is odd and a routine is not, so it marks the end of the places.
 *
 * In front of the code of a handler stands a word, -4 * the number of the places up to
 * the last one directly in its block: the places from there on are those of the blocks inside
 * it.  An error runs them before the handler starts, and the handler goes before one of
 * the others runs.
 *
 * The code the compiler writes (stmts.c, tokens2.c).  K are the bytes that the For and Select
 * around the statement have on the stack, place the offset of a place from B:
 *
 *   directly, in code that no Gosub can run: a Defer, a SetErr and the end of a block with one
 *   Defer are written out, at d(a4) or d(a5); further
 *   $D80F recrun   the end of a block with several Defers, and of a procedure: pea the
 *                  place furthest in : move.w #n,-(a7) : jsr recrun : addq.l #6,a7
 *   $D810 recsrch  a Defer that takes the first free place of its block: a0 = the routine, a1 =
 *                  4 above the first place, d1.w = their number - 1
 *   by the stack pointer, in all other code:
 *   $D800 recadd   Defer: a1 = P, a0 = the routine, d0.w = place
 *   $D801 recfind  the same where the first free place is taken: d0.w = the first
 *                  one, d1.w = their number - 1
 *   $D802 recset   SetErr: a1 = P, a0 = the handler, d0.w = place
 *   $D803 recone   the end of a block with one Defer: move.l #K<<16|place,-(a7)
 *   $D804 recblk   with several: move.w #n,-(a7) : move.l #K<<16|place furthest in,-(a7)
 *   $D805 recclh   the handler of a block goes: move.l #K<<16|place,-(a7)
 *   $D806 recout   the end of a block with a handler in which others were left
 *                  without their end: move.l #n<<16|place of the handler,-(a7) :
 *                  move.l #K<<16|place furthest in,-(a7).  K = -1: reached directly
 *   $D807 recend   End SetErr and ErrFail: move.l #K<<16|place,-(a7) : pea handler.
 *                  K = -1: reached directly
 *   the ends of a call, where something can wait (errscope_waits):
 *   $D808 recdrop  Return: cmpa.l GTOPP(a5),a7 : bcc.s 1f : rts : 1: jmp recdrop
 *   $D809 recret   with runtime error checking: jsr recret : rts
 *   $D80A recpop   Pop Gosub with it: jsr recpop
 *   $D80B reccall  Pop Gosub without it, and both behind RunErrsOff or in the text of a For
 *                  with values on the stack, in front of the code that ends the call:
 *                  move.w #K,-(a7), K + 1: with the check of recret
 *   $D80C recproc  the end of a procedure, in front of its own places: those of its
 *                  subroutines that still run
 *   further:
 *   $D80D recall   End and the end of the source in a program with a Defer
 *   $D80E recctrlc in a program with a Defer in place of runerrlib's ctrlcend (fixjsrs,
 *                  asmlibs.c), jumped to or called: Ctrl-C
 *   $D811 rectell  an errtraplib with one handler: behind a SetErr and a clr.l of its
 *                  place that are written out
 *   $D812 recsave, $D813 recback  PTOP around a SetInt routine, in the long at 4(a7)
 *
 * (The arguments are not behind the jsr: a debugger may run a library call
 * through with a replaced return address, docs/blitz2/call-frames.md.)
 *
 * A call by Gosub takes its Defer block at its first Defer or SetErr and gives it back at its
 * Return.  A block whose P is below the stack pointer belongs to a call that has ended: a
 * Return at which nothing can wait leaves its empty block there.  Each search drops those
 * first, without running (stale).
 *
 * A Defer reached again while it waits keeps its place.  A place is cleared before its
 * statement runs, so it does not run twice, also when it fails; the other places stay as they are
 * and run when the error goes on.  The statement gets A4 of its call, since it reads
 * its variables from there, and A5; it may change every other register, uses
 * the string work area from the string base on and leaves the stack as it was.
 *
 * Without memory for more blocks nothing is registered: recadd and recfind run the
 * statement at once, and they and recset raise "Out of Memory!".
 *
 * Registers.  recadd, recfind, recsrch and recset change d0, d1, a0 and a1.  The ends of blocks
 * keep every register as long as no Defer runs, else d0, a4 and a5; so do recdrop, recret,
 * recpop and reccall, which keep only a4 and a5 when one runs; recproc keeps
 * d0 and a3, the result of a Function.  The CCR is lost.
 *
 * On the system stack, in a subroutine that a SetInt routine calls, nothing is changed and
 * no Defer registered: the blocks are those of the interrupted program.  Only a program with a
 * SetInt tests for it.  The program may be interrupted anywhere: a block is
 * complete before GTOP leads to it.  A procedure reaches its places by A4 on any
 * stack, and what it changes of PTOP it takes back at its end.  An error in the
 * routine leaves procedures without it, so with runtime error checking the routine saves PTOP
 * first and puts it back last (recsave, recback).
 *
 * recend removes the handler of its block and raises its message again, the last message
 * if it has gone already (ClrErr in the handler).  A handler without a message: it took
 * no error, and the program goes on.  The handler is found by its address and not as the
 * one that took the last error: it can have called a subroutine that took
 * one of its own.  Before the first error it does nothing.  The error is
 * raised with TRAP #0
 * and the message in d0, the other registers as at the statement; on the
 * system stack the last message, all else left alone.
 *
 * recret and recpop are gosublib's gosubret and gosubpop with the end of the call in front
 * of all they change: a handler of the call that takes an error of a Defer finds
 * its call as it was and can leave it with Return.
 *
 * An error: errtraplib's newtrap asks choose, in supervisor mode, for the
 * innermost handler of a call with P >= A7 (sethook, $D206).  choose changes no
 * block; the program goes on at start, with the stack pointer of the error.  That runs
 * all blocks further in than that of the handler, the innermost first (unwind), and in its block
 * the places inside the handler's own block, then loads the registers of the handler and jumps to it with the
 * message in d0.  No handler: with the debugger the error goes to the trap handler
 * before, and everything stays, since the program can go on.  Otherwise, if a Defer waits,
 * the program goes on at final, which runs them all and raises the error again at its own
 * TRAP #0, with its stack pointer and the message in d0 (the other registers are not kept: the
 * trap handler before reads only d0).  An error raised on the way is an error like any other:
 * choose takes a handler for it, and the places that are left go from there, so the last
 * error is the one that arrives.
 * A5 can be anything at an error, so the library keeps the program's.
 * An errtraplib without sethook (the CD's) has one handler: rectell registers
 * direct there, or clears it when no handler is left.  The error goes to the innermost
 * handler, live or not.  The stack pointer is that of a SetErr already, so what waits further in
 * goes without running; without a handler it stays.
 * Before the handler starts:
 * Fixed (#1470): took puts the string base, the library variable of
 * strings1lib, back to its value at the program's start and loads a3 from it.
 * A Function called while a statement builds a string moves the base, and an
 * error that leaves the Function leaves it there; the original goes on so.
 * Every statement of the main program, where the handlers stand, finds the
 * start value.
 * Fixed (#1471): took frees the local memory of the procedures the error
 * has left, through release of memlib's jump table (membase + 16), before the
 * handler runs; the original keeps it until the program ends.  The handlers
 * stand in the main program, so every local list goes and the global one stays.
 * The stack pointer is the handler's then: nothing below it is read, and an
 * error raised in the release goes to the innermost live handler, that is to start
 * again, with its own message.  release takes a list away before it frees its
 * blocks, so the next call goes on with the list below.
 * Fixed (#1472): memlib frees all memory of the program before it raises "Out
 * of Memory!".  The init gives it the address of live (setlive, membase + 20),
 * and it frees nothing when that finds a handler for the error or a Defer,
 * whose statement can still need its strings.
 *
 * A line of the debugger's direct mode that fails is left by setting the stack pointer back.
 * debuglib calls reccut before (setcut, $D50A): the blocks of the calls in it go
 * without running.
 *
 * The init gets eleven longs on the stack from the compiler (seterrargs, libcall.c):
 *    4  bit 0 runtime error checking, bit 1 the debugger (debuglib is linked), bit 2 a
 *       SetInt routine
 *    8  errtraplib's sethook, 0 without it
 *   12  the address of the string base, 0 in a program without strings1lib
 *   16  memlib's jump table, 0 without memlib or when its header lacks BL_RECOVER (the
 *       CD's)
 *   20  runerrlib's ctrlcend, 0: no call of recctrlc
 *   24  the stack pointer of the main program
 *   28  its Defer block
 *   32  the first place of the store, 0: none
 *   36  words: the bytes of the places of the main program, of a block of the store
 *   40  words: the end of the last handler from B, the bytes of a handler
 *   44  debuglib's setcut, 0: none
 * A program can run again without being loaded again, so it sets everything here; the
 * variable area is 0 at each start.
 */
#include "blitzlib.h"

void recadd(void), recfind(void), recset(void);
void recone(void), recblk(void), recclh(void), recout(void), recend(void);
void recdrop(void), recret(void), recpop(void), reccall(void), recproc(void);
void recall(void), recctrlc(void), recrun(void), recsrch(void);
void rectell(void), recsave(void), recback(void);
void recinit(void), recfinit(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !syslibheader{64010,$d800,$d814,init,0,finit,0} */
BLITZ_SYSLIBHEADER7(64010, 0xd800, 0xd814, init, BL_NORET, finit, 0);
BLITZ_NULLSUB(recadd, 0, 0);            /* $D800 recadd */
BLITZ_NULLSUB(recfind, 0, 0);           /* $D801 recfind */
BLITZ_NULLSUB(recset, 0, 0);            /* $D802 recset */
BLITZ_NULLSUB(recone, 0, 0);            /* $D803 recone */
BLITZ_NULLSUB(recblk, 0, 0);            /* $D804 recblk */
BLITZ_NULLSUB(recclh, 0, 0);            /* $D805 recclh */
BLITZ_NULLSUB(recout, 0, 0);            /* $D806 recout */
BLITZ_NULLSUB(recend, 0, 0);            /* $D807 recend */
BLITZ_NULLSUB(recdrop, 0, 0);           /* $D808 recdrop */
BLITZ_NULLSUB(recret, 0, 0);            /* $D809 recret */
BLITZ_NULLSUB(recpop, 0, 0);            /* $D80A recpop */
BLITZ_NULLSUB(reccall, 0, 0);           /* $D80B reccall */
BLITZ_NULLSUB(recproc, 0, 0);           /* $D80C recproc */
BLITZ_NULLSUB(recall, 0, 0);            /* $D80D recall */
BLITZ_NULLSUB(recctrlc, 0, 0);          /* $D80E recctrlc */
BLITZ_NULLSUB(recrun, 0, 0);            /* $D80F recrun */
BLITZ_NULLSUB(recsrch, 0, 0);           /* $D810 recsrch */
BLITZ_NULLSUB(rectell, 0, 0);           /* $D811 rectell */
BLITZ_NULLSUB(recsave, 0, 0);           /* $D812 recsave */
BLITZ_NULLSUB(recback, 0, 0);           /* $D813 recback */
BLITZ_NULLSUB_AT(init, recinit, 0, 0);
BLITZ_NULLSUB_AT(finit, recfinit, 0, 0);
BLITZ_LIBFIN();

/* the start of the variable area */
#define GTOPP  "-32768(a5)"
#define GTOP   "-32764(a5)"
#define PTOP   "-32760(a5)"
#define INTS   "-32756(a5)"
#define CHK    "-32755(a5)"
#define HDL    "-32754(a5)"
/* a Defer block from B */
#define BP     "4"              /* P */
#define NEXT   "8"
#define BH     "12"             /* the first handler */
/* a handler */
#define MSG    "4"
#define HA7    "8"
#define GOSUBS "12"
#define FORS   "16"

/* The data of the library, behind the label data: what is not reached by a5 or is the same
   for the whole run */
#define PROGA5 "0"              /* a5 of the program */
#define ROOT   "4"              /* a4 of the main program */
#define LASTMSG "8"             /* the message of the last error taken, 0: none */
#define TAKER  "12"             /* the handler that takes the error */
#define TAKERB "16"             /* its Defer block */
#define AGAIN  "20"             /* the TRAP #0 of an error without a handler */
#define MEMBASE "24"            /* memlib's jump table with release, 0: none */
#define SBASEAT "28"            /* the address of the string base, 0: none */
#define SBASE  "32"             /* its value at the program's start */
#define CTRLC  "36"             /* runerrlib's ctrlcend */
#define PIECES "40"             /* what came from AllocMem, 0: nothing: a link and eight blocks */
#define NMAIN  "44"             /* words: the bytes of the places of the main program's block */
#define NSTORE "46"             /* of one of the store */
#define HEND   "48"             /* the end of the last handler from B */
#define HSIZE  "50"             /* the bytes of a handler */
#define BSIZE  "52"             /* of a block of the store */
#define DEBUGGED "54"           /* a byte: the debugger */

/* on to the local label ON unless sp lies in the system stack (SysStkLower to
   SysStkUpper), an address register changed.  sp is a few bytes below A7 of the
   statement, which makes no difference */
#define UNLESS_SYSTEM(reg, on) \
"   movea.l 4.w," reg "\n" \
"   cmpa.l  58(" reg "),sp\n" \
"   bcs.s   " on "\n" \
"   cmpa.l  54(" reg "),sp\n" \
"   bhi.s   " on "\n"

BLITZ_ASM_BLOCK(seterrlib,
"   .globl  _recadd,_recfind,_recset,_recone,_recblk,_recclh,_recout,_recend\n"
"   .globl  _recdrop,_recret,_recpop,_reccall,_recproc,_recall,_recctrlc\n"
"   .globl  _recrun,_recsrch,_rectell,_recsave,_recback,_recinit,_recfinit\n"
"data:   .long   0,0,0,0,0,0,0,0,0,0,0\n"
"   .word   0,0,0,0,0,0\n"
"nomem:  .asciz  \"Out of Memory!\"\n"
"   .even\n"
"noreturn: .asciz \"Return without Gosub\"\n"
"   .even\n"

/* ------------------------------------------------------- start and end */

"_recinit:\n"
"   movem.l d0-d1/a0-a3,-(sp)\n"        /* the arguments are at 28 */
"   lea     data(pc),a3\n"
"   move.l  a5," PROGA5 "(a3)\n"
"   move.l  a4," ROOT "(a3)\n"
"   clr.l   " LASTMSG "(a3)\n"
"   clr.l   " PIECES "(a3)\n"
"   move.l  44(sp)," CTRLC "(a3)\n"
"   btst    #1,31(sp)\n"
"   sne     " DEBUGGED "(a3)\n"
"   btst    #2,31(sp)\n"
"   sne     " INTS "\n"
"   moveq   #1,d0\n"
"   and.b   31(sp),d0\n"
"   tst.l   32(sp)\n"                  /* sethook */
"   bne.s   7f\n"
"   tas     d0\n"
"7: move.b  d0," CHK "\n"
"   move.l  60(sp)," NMAIN "(a3)\n"     /* and NSTORE */
"   move.l  64(sp)," HEND "(a3)\n"      /* and HSIZE */
"   move.w  " HEND "(a3),d0\n"
"   subi.w  #" BH ",d0\n"
"   sne     d1\n"
"   sub.w   " HSIZE "(a3),d0\n"
"   bgt.s   1f\n"                      /* several */
"   tst.b   " CHK "\n"
"   bmi.s   1f\n"                      /* rectell after each of them */
"   neg.b   d1\n"
"1: move.b  d1," HDL "\n"
"   moveq   #-1,d0\n"
"   move.l  d0," PTOP "\n"
"   movea.l 52(sp),a1\n"                /* the main program's block */
"   move.l  48(sp),d0\n"
"   move.l  d0," GTOPP "\n"
"   move.l  a1," GTOP "\n"
"   move.l  d0," BP "(a1)\n"
"   move.w  " NSTORE "(a3),d0\n"
"   add.w   " HEND "(a3),d0\n"
"   move.w  d0," BSIZE "(a3)\n"
"   move.l  56(sp),d0\n"
"   beq.s   2f\n"
"   movea.l d0,a0\n"
"   bsr.s   chain\n"
"2: move.l  40(sp),d0\n"
"   move.l  d0," MEMBASE "(a3)\n"
"   beq.s   3f\n"
"   movea.l d0,a1\n"
"   lea     live(pc),a0\n"
"   jsr     20(a1)\n"                  /* setlive */
"3: move.l  36(sp),d0\n"
"   move.l  d0," SBASEAT "(a3)\n"
"   beq.s   4f\n"
"   movea.l d0,a1\n"
"   move.l  (a1)," SBASE "(a3)\n"
"4: move.l  32(sp),d0\n"
"   beq.s   5f\n"
"   movea.l d0,a1\n"
"   lea     choose(pc),a0\n"
"   jsr     (a1)\n"                     /* sethook */
"5: move.l  68(sp),d0\n"
"   beq.s   6f\n"
"   movea.l d0,a1\n"
"   lea     reccut(pc),a0\n"
"   jsr     (a1)\n"                     /* setcut */
"6: movem.l (sp)+,d0-d1/a0-a3\n"
"   rts\n"

/* eight empty blocks from a0 on follow the block a1, the last one; changes d1, a0, a1 */
"chain:\n"
"   moveq   #7,d1\n"
"   adda.w  data+" NSTORE "(pc),a0\n"   /* B of the first */
"1: move.l  a0," NEXT "(a1)\n"
"   move.l  a1,(a0)\n"
"   movea.l a0,a1\n"
"   adda.w  data+" BSIZE "(pc),a0\n"
"   dbf     d1,1b\n"
"   clr.l   " NEXT "(a1)\n"
"   rts\n"

"_recfinit:\n"
"   movem.l d0-d1/a0-a2/a6,-(sp)\n"
"   movea.l 4.w,a6\n"
"   move.l  data+" PIECES "(pc),d0\n"
"1: beq.s   2f\n"
"   movea.l d0,a1\n"
"   movea.l (a1),a2\n"
"   bsr.s   piece\n"
"   jsr     -210(a6)\n"                 /* FreeMem */
"   move.l  a2,d0\n"
"   bra.s   1b\n"
"2: movem.l (sp)+,d0-d1/a0-a2/a6\n"
"   rts\n"
/* d0 = the bytes of a link and eight blocks */
"piece:\n"
"   move.w  data+" BSIZE "(pc),d0\n"
"   ext.l   d0\n"
"   lsl.l   #3,d0\n"
"   addq.l  #4,d0\n"
"   rts\n"

/* ------------------------------------------ a Defer and a SetErr by P */

/* a1 = P, a0 = the routine, d0.w = its place */
"_recadd:\n"
"   cmpa.l  " GTOPP ",a1\n"
"   bne.s   2f\n"
"   movea.l " GTOP ",a1\n"
"1: move.l  a0,0(a1,d0.w)\n"
"   rts\n"
"2: bcc.s   3f\n"
"   tst.b   " INTS "\n"
"   bne.s   3f\n"
"   move.l  a2,-(sp)\n"                /* the usual case: the first one of its call */
"   movea.l " GTOP ",a2\n"
"   movea.l " NEXT "(a2),a2\n"
"   cmpa.w  #0,a2\n"
"   beq.s   4f\n"
"   move.l  a0,0(a2,d0.w)\n"
"   move.l  a1," BP "(a2)\n"
"   move.l  a1," GTOPP "\n"
"   move.l  a2," GTOP "\n"
"   movea.l (sp)+,a2\n"
"   rts\n"
"4: movea.l (sp)+,a2\n"
"3: bsr.w   take\n"
"   bne.s   1b\n"
"noblock:\n"
"   cmpa.w  #0,a1\n"
"   bne.s   5f\n"                      /* the system stack */
"   jsr     (a0)\n"                    /* so nothing stays open */
"nomemory:\n"
"   move.l  #nomem,d0\n"
"   trap    #0\n"
"5: rts\n"

/* the same where the first free place is taken: d0.w = the first place of its block */
"_recfind:\n"
"   cmpa.l  " GTOPP ",a1\n"
"   beq.s   1f\n"
"   bsr.w   take\n"
"   beq.s   noblock\n"
"1: movea.l " GTOP ",a1\n"
"   lea     4(a1,d0.w),a1\n"
/* a0 = the routine, a1 = 4 above the first place of its block, d1.w = how many it has - 1.
   None is free only when an assembler jump has left the block: then the last one is taken */
"_recsrch:\n"
"1: move.l  -(a1),d0\n"
"   beq.s   2f\n"
"   cmp.l   a0,d0\n"                   /* reached again it keeps its place */
"   dbeq    d1,1b\n"
"2: move.l  a0,(a1)\n"
"   rts\n"

/* a1 = P, a0 = the handler, d0.w = its place.  A7 of the statement is 4(sp) */
"_recset:\n"
"   cmpa.l  " GTOPP ",a1\n"
"   bcc.s   3f\n"
"   tst.b   " INTS "\n"
"   bne.s   4f\n"
"   move.l  a2,-(sp)\n"                /* the first one of its call */
"   movea.l " GTOP ",a2\n"
"   movea.l " NEXT "(a2),a2\n"
"   cmpa.w  #0,a2\n"
"   beq.s   5f\n"
"   move.l  a1," BP "(a2)\n"
"   move.l  a1," GTOPP "\n"
"   move.l  a2," GTOP "\n"
"   movea.l a2,a1\n"
"   movea.l (sp)+,a2\n"
"1: adda.w  d0,a1\n"
"   move.l  a0,(a1)+\n"
"   clr.l   (a1)+\n"
"   lea     4(sp),a0\n"
"   move.l  a0,(a1)+\n"
"   tst.b   " CHK "\n"
"   bne.s   2f\n"
"   rts\n"
"2: btst    #0," CHK "\n"
"   beq.s   6f\n"
"   move.l  -4(a4),(a1)+\n"
"   move.l  -8(a4),(a1)+\n"
"6: bra.w   tell\n"
"3: bne.s   4f\n"
"   movea.l " GTOP ",a1\n"
"   bra.s   1b\n"
"5: movea.l (sp)+,a2\n"
"4: bsr.s   take\n"
"   bne.s   1b\n"
"   cmpa.w  #0,a1\n"
"   beq.w   nomemory\n"
"   rts\n"

/* the block of the call P = a1, which is not the newest one: a1 = it, NE.  EQ: a1 = 0: no
   memory, else the system stack.  Keeps the other registers */
"take:\n"
"   tst.b   " INTS "\n"
"   bne.s   5f\n"
"1: cmpa.l  " GTOPP ",a1\n"
"   bcc.s   8f\n"
"2: move.l  a2,-(sp)\n"
"   movea.l " GTOP ",a2\n"
"   move.l  " NEXT "(a2),-(sp)\n"
"   beq.s   6f\n"
"3: movea.l (sp)+,a2\n"
"   move.l  a1," BP "(a2)\n"
"   move.l  a1," GTOPP "\n"
"   move.l  a2," GTOP "\n"
"   movea.l a2,a1\n"
"   movea.l (sp)+,a2\n"
"   cmpa.w  #0,a1\n"
"   rts\n"
"8: bsr.s   stale\n"
"   cmpa.l  " GTOPP ",a1\n"
"   bne.s   2b\n"
"   movea.l " GTOP ",a1\n"
"   cmpa.w  #0,a1\n"
"   rts\n"
"5: move.l  a1,-(sp)\n"
UNLESS_SYSTEM("a1", "7f")
"   addq.l  #4,sp\n"
"   cmp.w   d0,d0\n"
"   rts\n"
"7: movea.l (sp)+,a1\n"
"   bra.s   1b\n"
"6: bsr.s   grow\n"
"   bne.s   3b\n"
"   addq.l  #4,sp\n"
"   movea.l (sp)+,a2\n"
"   suba.l  a1,a1\n"
"   cmpa.w  #0,a1\n"
"   rts\n"

/* eight blocks more behind the block a2, the last one: 4(sp) = the first of them, EQ: no
   memory */
"grow:\n"
"   movem.l d0-d1/a0-a1/a6,-(sp)\n"
"   bsr.w   piece\n"
"   move.l  #0x10001,d1\n"              /* MEMF_PUBLIC, MEMF_CLEAR */
"   movea.l 4.w,a6\n"
"   jsr     -198(a6)\n"                 /* AllocMem */
"   tst.l   d0\n"
"   beq.s   1f\n"
"   movea.l d0,a0\n"
"   lea     data+" PIECES "(pc),a1\n"
"   move.l  (a1),(a0)\n"
"   move.l  d0,(a1)\n"
"   addq.l  #4,a0\n"
"   movea.l a2,a1\n"
"   bsr.w   chain\n"
"   move.l  " NEXT "(a2),24(sp)\n"
"1: movem.l (sp)+,d0-d1/a0-a1/a6\n"
"   tst.l   4(sp)\n"
"   rts\n"

/* the blocks with P below a1 are free again without running: their calls have ended.  Keeps all
   registers.  Not on the system stack */
"stale:\n"
"   movem.l a0/a2,-(sp)\n"
"1: cmpa.l  " GTOPP ",a1\n"
"   bls.s   4f\n"
"   movea.l " GTOP ",a2\n"
"   tst.l   (a2)\n"
"   beq.s   4f\n"                      /* the main program's */
"   movea.l a2,a0\n"
"   suba.w  data+" NSTORE "(pc),a0\n"
"2: cmpa.l  a2,a0\n"
"   bcc.s   3f\n"
"   clr.l   (a0)+\n"
"   bra.s   2b\n"
"3: bsr.s   give\n"
"   bra.s   1b\n"
"4: movem.l (sp)+,a0/a2\n"
"   rts\n"

/* the newest block a0, whose places are empty, is free again, and its handlers go.  Changes
   a0 */
"give:\n"
"   tst.b   " HDL "\n"
"   bmi.s   2f\n"
"   beq.s   1f\n"
"   clr.l   " BH "(a0)\n"
"1: movea.l (a0),a0\n"
"   move.l  " BP "(a0)," GTOPP "\n"
"   move.l  a0," GTOP "\n"
"   rts\n"
"tell:\n"                               /* behind a handler that may have come or gone */
"   tst.b   " CHK "\n"
"   bmi.s   _rectell\n"
"   rts\n"
"2: move.l  d0,-(sp)\n"
"   move.w  data+" HEND "(pc),d0\n"
"3: sub.w   data+" HSIZE "(pc),d0\n"
"   clr.l   0(a0,d0.w)\n"
"   cmpi.w  #" BH ",d0\n"
"   bne.s   3b\n"
"   move.l  (sp)+,d0\n"
"   bsr.s   1b\n"
"   bra.s   tell\n"

/* An errtraplib with one handler: direct is its handler as long as there is one here, with a
   stack pointer of now.  Keeps every register */
"_rectell:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   suba.l  a0,a0\n"                   /* live or not: it takes the error */
"   bsr.w   handler\n"
"   beq.s   1f\n"
"   move.l  #direct,d0\n"
"   jsr     _blitz_tok+0x8000d201\n"    /* seterr, changes a0 */
"   bra.s   2f\n"
"1: jsr     _blitz_tok+0x8000d202\n"    /* clrerr, keeps everything */
"2: movem.l (sp)+,d0-d1/a0-a1\n"
"   rts\n"

/* a1 = P.  EQ: the newest block is that of this call, NE: it has none.  Keeps the registers;
   a1 is changed on the system stack */
"mine:\n"
"   cmpa.l  " GTOPP ",a1\n"
"   bls.s   2f\n"                      /* EQ: this one; below: none */
"   tst.b   " INTS "\n"
"   beq.s   1f\n"
"   move.l  a1,-(sp)\n"
UNLESS_SYSTEM("a1", "3f")
"   addq.l  #4,sp\n"
"   tst.b   " INTS "\n"                 /* NE */
"   rts\n"
"3: movea.l (sp)+,a1\n"
"1: bsr.w   stale\n"
"   cmpa.l  " GTOPP ",a1\n"
"2: rts\n"

/* --------------------------------------------------- the end of a block */

/* 4(sp) = K.w, its place.w */
"_recone:\n"
"   movem.l d0/a0-a1,-(sp)\n"
"   lea     20(sp),a1\n"
"   adda.w  16(sp),a1\n"
"   cmpa.l  " GTOPP ",a1\n"
"   bne.s   3f\n"
"1: movea.l " GTOP ",a1\n"
"   adda.w  18(sp),a1\n"
"   move.l  (a1),d0\n"
"   beq.s   2f\n"
"   clr.l   (a1)\n"
"   movea.l d0,a0\n"
"   jsr     (a0)\n"
"2: movem.l (sp)+,d0/a0-a1\n"
"   rts\n"
"3: bsr.s   mine\n"
"   beq.s   1b\n"
"   bra.s   2b\n"

/* 4(sp) = K.w, 6(sp) = the place furthest in.w, 8(sp) = their number.w */
"_recblk:\n"
"   movem.l d0-d1/a0-a1,-(sp)\n"
"   lea     26(sp),a1\n"
"   adda.w  20(sp),a1\n"
"   bsr.s   mine\n"
"   bne.s   1f\n"
"   movea.l " GTOP ",a0\n"
"   adda.w  22(sp),a0\n"
"   move.w  24(sp),d1\n"
"   bsr.s   run\n"
"1: movem.l (sp)+,d0-d1/a0-a1\n"
"   rts\n"

/* what waits in the d1.w places from a0, the one furthest in, upwards runs; changes d0, d1, a0 */
"run:\n"
"1: move.l  (a0)+,d0\n"
"   beq.s   2f\n"
"   clr.l   -4(a0)\n"
"   move.l  a0,-(sp)\n"
"   move.w  d1,-(sp)\n"
"   movea.l d0,a0\n"
"   jsr     (a0)\n"
"   move.w  (sp)+,d1\n"
"   movea.l (sp)+,a0\n"
"2: subq.w  #1,d1\n"
"   bne.s   1b\n"
"   rts\n"

/* 4(sp) = the number of places.w, 6(sp) = the address of the one furthest in */
"_recrun:\n"
"   movem.l d0-d1/a0,-(sp)\n"
"   move.w  16(sp),d1\n"
"   movea.l 18(sp),a0\n"
"   bsr.s   run\n"
"   movem.l (sp)+,d0-d1/a0\n"
"   rts\n"

/* mine for recout and recend: a1 = A7 of the statement, d0.w = K.  K = -1: the statement is
   one of the main program that no Gosub can run, so its block is meant, wherever A7 is (a For
   left by On..Goto), and no call of a subroutine runs: all other blocks are left by a Return
   without a test, also those with P above A7 (the statement is in a For, the Gosub was not) */
"mineat:\n"
"   tst.w   d0\n"
"   bmi.s   1f\n"
"   adda.w  d0,a1\n"
"   bra.w   mine\n"
"1: movea.w d0,a1\n"                  /* $FFFFFFFF, above each P */
"   bsr.w   stale\n"
"   cmp.w   d0,d0\n"                  /* EQ */
"   rts\n"

/* 4(sp) = K.w, or -1 (mineat), 6(sp) = the place furthest in.w, 8(sp) = their
   number.w, 10(sp) = the place of the handler.w.  A handler further in goes as well, each in
   front of the first place that is not inside its block */
"_recout:\n"
"   movem.l d0-d1/a0-a2,-(sp)\n"
"   move.w  24(sp),d0\n"
"   lea     32(sp),a1\n"
"   bsr.s   mineat\n"
"   bne.s   6f\n"
"   move.w  28(sp),d1\n"
"   beq.s   4f\n"
"   movea.l " GTOP ",a0\n"
"   adda.w  26(sp),a0\n"
"2: tst.l   (a0)+\n"
"   beq.s   3f\n"
"   move.l  a0,-(sp)\n"
"   move.w  d1,-(sp)\n"
"   subq.l  #4,a0\n"
"   bsr.w   one\n"
"   move.w  (sp)+,d1\n"
"   movea.l (sp)+,a0\n"
"3: subq.w  #1,d1\n"
"   bne.s   2b\n"
"4: movea.l " GTOP ",a1\n"
"   move.w  data+" HEND "(pc),d0\n"
"5: sub.w   data+" HSIZE "(pc),d0\n"
"   cmp.w   30(sp),d0\n"
"   blt.s   7f\n"
"   clr.l   0(a1,d0.w)\n"
"   bra.s   5b\n"
"7: bsr.w   tell\n"
"6: movem.l (sp)+,d0-d1/a0-a2\n"
"   rts\n"

/* 4(sp) = K.w, the place of the handler.w */
"_recclh:\n"
"   move.l  a1,-(sp)\n"
"   lea     12(sp),a1\n"
"   adda.w  8(sp),a1\n"
"   bsr.w   mine\n"
"   bne.s   1f\n"
"   movea.l " GTOP ",a1\n"
"   adda.w  10(sp),a1\n"
"   clr.l   (a1)\n"
"   bsr.w   tell\n"
"1: movea.l (sp)+,a1\n"
"   rts\n"

/* 4(sp) = the handler, 8(sp) = K.w, or -1 (mineat), 10(sp) = its place.w */
"_recend:\n"
"   movem.l d0-d1/a0-a2,-(sp)\n"
"   move.l  data+" LASTMSG "(pc),-(sp)\n"   /* the message; the handler is at 28, K at 32 */
"   beq.s   3f\n"
"   move.w  32(sp),d0\n"
"   tst.b   " INTS "\n"
"   beq.s   1f\n"
UNLESS_SYSTEM("a0", "1f")
"   bra.s   4f\n"
"1: lea     36(sp),a1\n"
"   bsr.w   mineat\n"
"   bne.s   4f\n"
"   movea.l " GTOP ",a2\n"
"   adda.w  34(sp),a2\n"
"   move.l  (a2),d1\n"
"   beq.s   4f\n"                      /* ClrErr in the handler: the last message */
"   clr.l   (a2)\n"
"   bsr.w   tell\n"
"   cmp.l   28(sp),d1\n"
"   bne.s   4f\n"
"   move.l  " MSG "(a2),(sp)\n"
"   bne.s   4f\n"
"3: addq.l  #4,sp\n"                   /* it took no error */
"   movem.l (sp)+,d0-d1/a0-a2\n"
"   rts\n"
"4: move.l  (sp)+,(sp)\n"              /* as d0 */
"   movem.l (sp)+,d0-d1/a0-a2\n"
"   trap    #0\n"
"   rts\n"

/* ---------------------------------------------------- the end of a call */

/* the CCR: a7, that of the call that ends, compared with GTOPP, which is not above it */
"_recdrop:\n"
"   bne.s   2f\n"
"1: move.l  a0,-(sp)\n"
"   bsr.s   callends\n"
"   movea.l (sp)+,a0\n"
"   rts\n"
"2: move.l  a1,-(sp)\n"
"   lea     4(sp),a1\n"
"   bsr.w   mine\n"
"   movea.l (sp)+,a1\n"                /* keeps the CCR */
"   beq.s   1b\n"
"   rts\n"

/* 4(sp) = K.w, or K + 1: the Gosub's entry has to be the newest one of the list, as at
   recret.  A7 of the statement is 6(sp) */
"_reccall:\n"
"   movem.l a0-a1,-(sp)\n"
"   lea     14(sp),a1\n"
"   adda.w  12(sp),a1\n"
"   btst    #0,13(sp)\n"
"   beq.s   1f\n"
"   subq.l  #1,a1\n"
"   lea     18(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   bne.s   3f\n"
"1: bsr.w   mine\n"
"   bne.s   2f\n"
"   bsr.s   callends\n"
"2: movem.l (sp)+,a0-a1\n"
"   rts\n"
"3: movem.l (sp)+,a0-a1\n"
"   bra.w   notgosub\n"

/* what waits in the newest block runs, the place furthest in first, and it is free again.
   ends: it is not the main program's; callends: that one stays.  Changes all registers but a4
   and a5, when nothing waits a0 only */
"callends:\n"
"   movea.l " GTOP ",a0\n"
"   tst.l   (a0)\n"
"   bne.s   2f\n"
"   bra.w   mains\n"                   /* a Return without a Gosub */
"ends:\n"
"   movea.l " GTOP ",a0\n"
"2:\n"
"   suba.w  data+" NSTORE "(pc),a0\n"
"1: tst.l   (a0)+\n"                   /* not 0 behind the places: the block before it */
"   beq.s   1b\n"
"   subq.l  #4,a0\n"
"   cmpa.l  " GTOP ",a0\n"
"   beq.w   give\n"
"   bsr.s   one\n"
"   bra.s   ends\n"

/* the place a0 of the newest block runs; a handler whose block it is not inside goes first */
"one:\n"
"   tst.b   " HDL "\n"
"   bne.s   2f\n"
"1: move.l  (a0),d0\n"
"   clr.l   (a0)\n"
"   movea.l d0,a0\n"
"   jmp     (a0)\n"
"2: movea.l " GTOP ",a1\n"              /* keeps the CCR */
"   bmi.s   4f\n"
"   move.l  " BH "(a1),d0\n"
"   beq.s   1b\n"
"   movea.l d0,a2\n"
"   movea.w -2(a2),a2\n"
"   adda.l  a1,a2\n"
"   cmpa.l  a2,a0\n"
"   bcs.s   1b\n"
"   clr.l   " BH "(a1)\n"
"   bra.s   1b\n"
"4: move.w  data+" HEND "(pc),d0\n"     /* the one furthest in first */
"3: sub.w   data+" HSIZE "(pc),d0\n"
"   cmpi.w  #" BH ",d0\n"
"   blt.s   1b\n"
"   tst.l   0(a1,d0.w)\n"
"   beq.s   3b\n"
"   movea.l 0(a1,d0.w),a2\n"
"   movea.w -2(a2),a2\n"
"   adda.l  a1,a2\n"
"   cmpa.l  a2,a0\n"
"   bcs.s   1b\n"
"   clr.l   0(a1,d0.w)\n"
"   bsr.w   tell\n"
"   bra.s   3b\n"

/* at entry: (sp) the own return address, 4(sp) the Gosub's, which is at A7 of the call,
   8(sp) the previous head of the list of Gosubs (gosublib) */
"_recpop:\n"
"   move.l  a0,-(sp)\n"
"   bsr.s   gosubends\n"
"   move.l  (a0),-4(a4)\n"
"   move.l  4(sp),(a0)\n"              /* the own return address */
"   movea.l (sp)+,a0\n"
"   addq.l  #8,sp\n"
"   rts\n"
"_recret:\n"
"   move.l  a0,-(sp)\n"
"   bsr.s   gosubends\n"
"   move.l  (a0),-4(a4)\n"
"   move.l  8(sp),(a0)\n"              /* the Gosub's return address */
"   move.l  4(sp),-(a0)\n"             /* the own return address */
"   movea.l (sp),a0\n"
"   addq.l  #8,sp\n"
"   rts\n"
/* the check and the end of the call; a0 = the previous head */
"gosubends:\n"
"   lea     16(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   bne.s   2f\n"
"   subq.l  #4,a0\n"
"   cmpa.l  " GTOPP ",a0\n"
"   bcs.s   1f\n"
"   move.l  a1,-(sp)\n"
"   movea.l a0,a1\n"
"   bsr.w   mine\n"
"   movea.l (sp)+,a1\n"
"   bne.s   1f\n"
"   bsr.w   ends\n"
"1: lea     16(sp),a0\n"
"   rts\n"
"2: addq.l  #4,sp\n"
"   movea.l (sp)+,a0\n"
"notgosub:\n"
"   move.l  #noreturn,d0\n"
"   trap    #0\n"

/* the procedure with the frame a4 ends: the blocks of its subroutines, P < a4 */
"_recproc:\n"
"   movem.l d0/a0-a3,-(sp)\n"
"   cmpa.l  " GTOPP ",a4\n"
"   bls.s   3f\n"
"   tst.b   " INTS "\n"
"   beq.s   1f\n"
UNLESS_SYSTEM("a0", "1f")
"   bra.s   3f\n"
"1: movea.l sp,a1\n"
"   bsr.w   stale\n"
"2: cmpa.l  " GTOPP ",a4\n"
"   bls.s   3f\n"
"   bsr.w   ends\n"
"   bra.s   2b\n"
"3: movem.l (sp)+,d0/a0-a3\n"
"   rts\n"

/* ------------------------------------------------- errors and the end */

/* all that lies further in than the block a3 runs, a3 = 0: everything.  Changes all registers but
   a3 and a5 */
"unwind:\n"
"   move.l  " PTOP ",d0\n"
"   cmp.l   " GTOPP ",d0\n"
"   bcs.s   frame\n"
"   movea.l " GTOP ",a1\n"
"   cmpa.l  a1,a3\n"
"   beq.s   1f\n"
"   bsr.s   outer\n"
"   tst.l   (a1)\n"
"   beq.s   mains\n"
"   move.l  a3,-(sp)\n"
"   bsr.w   ends\n"
"   movea.l (sp)+,a3\n"
"   bra.s   unwind\n"
"1: rts\n"

/* the main program's block: its places, then its handlers */
"mains:\n"
"   movea.l " GTOP ",a1\n"
"   movea.l a1,a0\n"
"   suba.w  data+" NMAIN "(pc),a0\n"
"1: cmpa.l  a1,a0\n"
"   bcc.s   2f\n"
"   tst.l   (a0)+\n"
"   beq.s   1b\n"
"   subq.l  #4,a0\n"
"   bsr.w   one\n"
"   bra.s   mains\n"
"2: move.w  data+" HEND "(pc),d0\n"
"3: subq.w  #4,d0\n"
"   cmpi.w  #" BH ",d0\n"
"   blt.w   tell\n"
"   clr.l   0(a1,d0.w)\n"
"   bra.s   3b\n"

/* the newest block is one in a frame, d0 = PTOP */
"frame:\n"
"   movea.l d0,a2\n"
"   subq.l  #1,a2\n"
"   bsr.s   outer\n"
"1: move.l  (a2)+,d0\n"
"   beq.s   1b\n"
"   btst    #0,d0\n"
"   bne.s   2f\n"
"   clr.l   -4(a2)\n"
"   move.l  a3,-(sp)\n"
"   movea.l d0,a0\n"
"   jsr     (a0)\n"
"   movea.l (sp)+,a3\n"
"   bra.s   unwind\n"
"2: move.l  d0," PTOP "\n"              /* the link: its procedure is left */
"   bra.s   unwind\n"

/* a4 of the newest block in a frame, without one the main program's.  Changes d0, a0 */
"outer:\n"
"   movea.l data+" ROOT "(pc),a4\n"
"   move.l  " PTOP ",d0\n"
"   addq.l  #1,d0\n"
"   beq.s   2f\n"
"   subq.l  #2,d0\n"
"   movea.l d0,a0\n"
"1: move.l  (a0)+,d0\n"
"   btst    #0,d0\n"
"   beq.s   1b\n"
"   movea.l a0,a4\n"                   /* a4 is behind the link, or behind the heads there */
"   btst    #0," CHK "\n"
"   beq.s   2f\n"
"   addq.l  #8,a4\n"
"2: rts\n"

/* the program ends */
"_recall:\n"
"   tst.b   " INTS "\n"
"   beq.s   1f\n"
UNLESS_SYSTEM("a0", "1f")
"   rts\n"
"1: movea.l sp,a1\n"
"   bsr.w   stale\n"
"   suba.l  a3,a3\n"
"   bra.w   unwind\n"
/* Ctrl-C, on the stack of the Print */
"_recctrlc:\n"
"   bsr.s   _recall\n"
"   move.l  data+" CTRLC "(pc),-(sp)\n"
"   rts\n"

/* the innermost handler of a call with P >= a0: a1 = its block, d1 = its place, NE; EQ: none.
   Changes a1, d1 */
"handler:\n"
"   movea.l " GTOP ",a1\n"
"1: cmpa.l  " BP "(a1),a0\n"
"   bhi.s   4f\n"
"   tst.b   " HDL "\n"
"   beq.s   5f\n"
"   bmi.s   2f\n"
"   tst.l   " BH "(a1)\n"
"   beq.s   4f\n"
"   moveq   #" BH ",d1\n"
"   add.l   a1,d1\n"
"5: rts\n"
"2: move.w  data+" HEND "(pc),d1\n"
"3: sub.w   data+" HSIZE "(pc),d1\n"
"   cmpi.w  #" BH ",d1\n"
"   blt.s   4f\n"
"   tst.l   0(a1,d1.w)\n"
"   beq.s   3b\n"
"   ext.l   d1\n"
"   add.l   a1,d1\n"
"   rts\n"
"4: move.l  (a1),d1\n"
"   movea.l d1,a1\n"
"   bne.s   1b\n"
"   rts\n"

/* does a Defer wait?  NE: yes; EQ: d1 = 0.  Changes d1, a1 */
"waits:\n"
"   move.l  " PTOP ",d1\n"
"1: addq.l  #1,d1\n"
"   beq.s   3f\n"
"   subq.l  #2,d1\n"
"   movea.l d1,a1\n"
"2: move.l  (a1)+,d1\n"
"   beq.s   2b\n"
"   btst    #0,d1\n"
"   bne.s   1b\n"                      /* the link */
"   moveq   #1,d1\n"
"4: rts\n"
"3: movea.l " GTOP ",a1\n"
"5: move.w  data+" NSTORE "(pc),d1\n"
"   tst.l   (a1)\n"
"   bne.s   6f\n"
"   move.w  data+" NMAIN "(pc),d1\n"
"6: neg.w   d1\n"
"   beq.s   8f\n"
"7: tst.l   0(a1,d1.w)\n"
"   bne.s   4b\n"
"   addq.w  #4,d1\n"
"   bne.s   7b\n"
"8: move.l  (a1),d1\n"
"   movea.l d1,a1\n"
"   bne.s   5b\n"
"   rts\n"

/* the hook of errtraplib's newtrap, in supervisor mode: d1 = where the program goes
   on, 0: the error goes to the trap handler before.  Behind the return address lies the
   frame of the TRAP #0: SR, PC.  Changes d1 only */
"choose:\n"
"   movem.l a0-a1/a5,-(sp)\n"
"   movea.l data+" PROGA5 "(pc),a5\n"
"   move    usp,a0\n"
"   bsr.w   handler\n"
"   beq.s   1f\n"
"   lea     data+" TAKER "(pc),a0\n"
"   move.l  d1,(a0)+\n"
"   move.l  a1,(a0)\n"                 /* TAKERB */
"   lea     start(pc),a0\n"
"   bra.s   2f\n"
"1: btst    #0,data+" DEBUGGED "(pc)\n"
"   bne.s   3f\n"
"   bsr.s   waits\n"
"   beq.s   4f\n"
"   move.l  18(sp),d1\n"
"   subq.l  #2,d1\n"
"   lea     data+" AGAIN "(pc),a0\n"
"   move.l  d1,(a0)\n"
"   lea     final(pc),a0\n"
"2: move.l  a0,d1\n"
"4: movem.l (sp)+,a0-a1/a5\n"
"   rts\n"
"3: moveq   #0,d1\n"
"   bra.s   4b\n"

/* memlib's err1 asks before it frees the program's memory (setlive): d0 = 0,
   when no handler will take an error its caller raises and no Defer waits.  Changes
   d0 only */
"live:\n"
"   movem.l d1/a0-a1/a5,-(sp)\n"
"   movea.l data+" PROGA5 "(pc),a5\n"
"   moveq   #0,d0\n"
UNLESS_SYSTEM("a0", "1f")
"   bra.s   4f\n"
"1: suba.l  a0,a0\n"                   /* one handler in errtraplib: live or not */
"   tst.b   " CHK "\n"
"   bmi.s   2f\n"
"   lea     20(sp),a0\n"              /* the caller's A7 */
"2: bsr.w   handler\n"
"   bne.s   3f\n"
"   bsr.w   waits\n"
"   beq.s   4f\n"
"3: moveq   #1,d0\n"
"4: movem.l (sp)+,d1/a0-a1/a5\n"
"   rts\n"

/* an error without a handler: the Defers, then the error again at its place */
"final:\n"
"   move.l  d0,-(sp)\n"
"   movea.l data+" PROGA5 "(pc),a5\n"
"   bsr.w   _recall\n"
"   move.l  (sp)+,d0\n"
"   move.l  data+" AGAIN "(pc),-(sp)\n"
"   rts\n"

/* the handler TAKER takes the error with the message d0; sp is that of the error */
"start:\n"
"   move.l  d0,-(sp)\n"
"   movea.l data+" PROGA5 "(pc),a5\n"
"   movea.l sp,a1\n"
"   cmpa.l  " GTOPP ",a1\n"
"   bls.s   1f\n"
"   bsr.w   stale\n"
"1: movea.l data+" TAKERB "(pc),a3\n"
"   move.l  " PTOP ",d0\n"              /* nothing further in: the usual case */
"   cmp.l   " GTOPP ",d0\n"
"   bcs.s   2f\n"
"   cmpa.l  " GTOP ",a3\n"
"   beq.s   3f\n"
"2: bsr.w   unwind\n"
"3: bsr.s   inside\n"
"   movea.l data+" ROOT "(pc),a4\n"
"4: cmpa.l  a2,a0\n"
"   bcc.s   took\n"
"   move.l  (a0)+,d0\n"
"   beq.s   4b\n"
"   clr.l   -4(a0)\n"
"   movem.l a0/a2,-(sp)\n"
"   movea.l d0,a0\n"
"   jsr     (a0)\n"
"   movem.l (sp)+,a0/a2\n"
"   bra.s   4b\n"

/* the places that lie inside the block of TAKER, which is in the block a3: from a0 up to,
   without, a2.  Changes d0 */
"inside:\n"
"   movea.l data+" TAKER "(pc),a2\n"
"   movea.l (a2),a2\n"
"   movea.w -2(a2),a2\n"
"   adda.l  a3,a2\n"
"   move.w  data+" NSTORE "(pc),d0\n"
"   tst.l   (a3)\n"
"   bne.s   1f\n"
"   move.w  data+" NMAIN "(pc),d0\n"
"1: movea.l a3,a0\n"
"   suba.w  d0,a0\n"
"   rts\n"

/* the same from an errtraplib that does not ask choose: what lies further in goes without
   running */
"direct:\n"
"   move.l  d0,-(sp)\n"
"   movea.l data+" PROGA5 "(pc),a5\n"
"   suba.l  a0,a0\n"
"   bsr.w   handler\n"
"   lea     data+" TAKER "(pc),a2\n"
"   move.l  d1,(a2)\n"
"   moveq   #-1,d0\n"
"   move.l  d0," PTOP "\n"
"   movea.l a1,a3\n"
"   movea.l " BP "(a1),a1\n"
"   bsr.w   stale\n"
"   bsr.s   inside\n"
"1: cmpa.l  a2,a0\n"
"   bcc.s   took\n"
"   clr.l   (a0)+\n"
"   bra.s   1b\n"

/* (sp) = the message */
"took:\n"
"   move.l  (sp)+,d0\n"
"   lea     data(pc),a1\n"
"   movea.l " TAKER "(a1),a0\n"
"   movea.l " HA7 "(a0),sp\n"
"   move.l  d0," MSG "(a0)\n"
"   move.l  d0," LASTMSG "(a1)\n"
"   movea.l " ROOT "(a1),a4\n"
"   btst    #0," CHK "\n"
"   beq.s   1f\n"
"   move.l  " GOSUBS "(a0),-4(a4)\n"
"   move.l  " FORS "(a0),-8(a4)\n"
"1: move.l  " MEMBASE "(a1),d1\n"
"   beq.s   2f\n"
"   movea.l d1,a1\n"
"   suba.l  a0,a0\n"                   /* down to the global list */
"   jsr     16(a1)\n"                  /* release, keeps d0 */
"   lea     data(pc),a1\n"
"   movea.l " TAKER "(a1),a0\n"
"2: movea.l (a0),a0\n"
"   tst.l   " SBASEAT "(a1)\n"
"   beq.s   3f\n"
"   movea.l " SBASE "(a1),a3\n"
"   movea.l " SBASEAT "(a1),a1\n"
"   move.l  a3,(a1)\n"
"3: jmp     (a0)\n"

/* ---------------------------------- procedures left without their end */

/* around a SetInt routine, where a5 can be anything: PTOP in the long at 4(sp) */
"_recsave:\n"
"   move.l  a5,-(sp)\n"
"   movea.l data+" PROGA5 "(pc),a5\n"
"   move.l  " PTOP ",8(sp)\n"
"   movea.l (sp)+,a5\n"
"   rts\n"
"_recback:\n"
"   move.l  a5,-(sp)\n"
"   movea.l data+" PROGA5 "(pc),a5\n"
"   move.l  8(sp)," PTOP "\n"
"   movea.l (sp)+,a5\n"
"   rts\n"

/* debuglib sets the stack pointer back to a0 behind a line of direct mode that has failed: the
   blocks below it go without running; the frames are still there.  a5 can be anything */
"reccut:\n"
"   movem.l d0/a0-a1/a5,-(sp)\n"
"   movea.l data+" PROGA5 "(pc),a5\n"
"   movea.l a0,a1\n"
"   bsr.w   stale\n"
"1: cmpa.l  " PTOP ",a1\n"
"   bls.s   3f\n"
"   movea.l " PTOP ",a0\n"
"   subq.l  #1,a0\n"
"2: move.l  (a0)+,d0\n"
"   btst    #0,d0\n"
"   beq.s   2b\n"
"   move.l  d0," PTOP "\n"
"   bra.s   1b\n"
"3: movem.l (sp)+,d0/a0-a1/a5\n"
"   rts\n"
);
