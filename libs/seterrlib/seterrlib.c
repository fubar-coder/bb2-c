/*
 * seterrlib - system library 64010 ($D800-$D80C), the port's, not in the
 * original: the registered SetErr handlers and Defers of a program (OpenSpec
 * changes seterr-scope, #1466, and scope-cleanup, #1477).  The compiler embeds
 * it with compilerlib, so it works with every library set; a program without a
 * Defer and without a SetErr that contains something gets nothing of it.
 *
 *   $D800 recset   SetErr: moveq #d,d0 : lea K(a7),a1 : lea handler(pc),a0 :
 *                  jsr recset : jmp behind the handler
 *   $D801 recclr   the end of a block, Pop, Goto; in a program without a Defer
 *                  ClrErr too: move.l #d<<16|K,-(a7) : jsr recclr : addq.l #4,a7
 *   $D802 recend   End SetErr and ErrFail:
 *                  move.l #d<<16|K,-(a7) : pea handler(pc) : jsr recend :
 *                  addq.l #8,a7, with that handler, the d of its SetErr and K at
 *                  the statement
 *   $D803 recclh   ClrErr in a program with a Defer, the arguments of recclr: the
 *                  Defers of the depth d stay
 *   $D804 recdrop  Return: jmp recdrop in place of the rts; Pop Gosub in a program
 *                  without a Defer: jsr recdrop behind its code
 *   $D805 recret   Return with runtime error checking: jsr recret : rts
 *   $D806 recpop   Pop Gosub with it: jsr recpop
 *   $D807 rectop   no routine: P of the newest entry, a long, its address and,
 *                  8 behind, its d, a word.  Where a block ends that has no SetErr
 *                  and no Defer of its own the call of recclr stands behind a test of
 *                  the two: cmpi.w #d,rectop+8 : bge.s 1f : cmpa.l rectop,a7 : bls.s
 *                  behind : 1
 *   $D808 recdef   Defer: moveq #d,d0 (move.l from d = 128 on) : lea K(a7),a1 :
 *                  lea routine(pc),a0 : jsr recdef : jmp behind the routine, which
 *                  is the deferred statement and an rts
 *   $D809 recproc  the end of a procedure with a Defer: cmpa.l rectop,a4 : bls.s
 *                  behind : jsr recproc.  A string Function moves the string base
 *                  behind its result around the jsr
 *   $D80A reccall  Pop Gosub, and with the layout of runtime error checking a Return
 *                  behind RunErrsOff, in a program with a Defer: jsr reccall in
 *                  front of the code that takes the return address off
 *   $D80B recall   End and the end of the source in a program with a Defer: jsr recall
 *                  in front of the code that ends the program
 *   $D80C recctrlc in a program with a Defer in place of runerrlib's ctrlcend
 *                  (fixjsrs, asmlibs.c), jumped to or called: Ctrl-C
 *
 * (The arguments are not behind the jsr: a debugger may run a library call
 * through with a replaced return address, docs/blitz2/call-frames.md.)
 * d is the number of blocks open around the statement in the source, K the
 * bytes they have on the stack there (programs/blitz2/src/errscope.h).
 *
 * Handlers and Defers are the entries of one stack, the chain, ordered by their
 * place in the program: the call, then the block in it (d).  A call is known by
 * its part of the stack: with P, the stack pointer at its statement, an entry
 * belongs to
 *   P < A7           a call that has ended,
 *   A7 <= P <= A7+K  the running call,
 *   A7+K < P         a call around it.
 * A block has at most one handler, and that is its newest entry: a Defer goes in
 * below it.  So everything is taken off from the top down to an entry that stays:
 *   recclr, at the end of a block, the entries of the running call from the depth d on;
 *   recdrop, recret, recpop, reccall those of the call that ends;
 *   recproc those of the procedure, P < A4, its subroutines included;
 *   recset, recdef, recclh, recend what lies deeper than d, left by a For without
 *          Pop For or an On..Goto; recset then replaces the handler of its block;
 *   recall, recctrlc all entries, and an error those above its handler.
 * A handler only goes, a Defer runs its statement.  Entries of calls that have
 * ended, by an RTS of the program, go first and without running: their frame
 * is gone.  With nothing to remove recclr returns after one or two comparisons,
 * and the test in front of its call needs no K: from an older entry to a newer one
 * of the same call d grows, so with a newest one of a smaller d there is none to
 * remove, unless that one belongs to a call that has ended (P < A7).
 *
 * The routine of a Defer (jsr) gets A4 as it was at the Defer, since it reads
 * its variables from there, and A5; it may change every other register, uses
 * the string work area from the string base on and leaves the stack as it was.
 * Its entry stays in the chain while it runs, with the kind 2 and the place of
 * the exit that runs it: the address of the entry that stays, 0 at the end of
 * the program.  What the statement opens itself lies above.  The entry goes
 * when the statement has ended, and with it what the statement has left above
 * it.  A Defer reached again while its entry is there, the same routine in the
 * same block and call, changes nothing.
 *
 * Registers.  recset and recdef change d0, a0 and a1 (the original's SetErr d0
 * and a0), every other routine keeps every register, as long as no Defer runs.
 * When one runs, d0, a4 and a5 are kept, and at the end of a procedure a3, the end
 * of its string.  The CCR is lost.  On the system stack (a SetInt routine) nothing
 * is changed and no Defer registered: the chain is that of the interrupted
 * program.  That may be interrupted anywhere: an entry is complete before
 * the head of the chain or the entry above it leads to it, and of the head (P, the
 * address, d, written in this order) only the address is followed.
 *
 * recend removes the handler of its block and raises the message of its
 * entry again, the last message if that has gone already (ClrErr in the
 * handler).  An entry of its own without a message: it took no error, and
 * the program goes on.  The handler is found by its address and not as the
 * one that took the last error: it can have called a subroutine that took
 * one of its own.  Before the first error it does nothing.  The error is
 * raised with TRAP #0
 * and the message in d0, the other registers as at the statement; on the
 * system stack the last message, the chain left alone.
 *
 * An entry is a record of 32 bytes:
 *
 *                 a handler                        a Defer
 *   0             P                                the same
 *   4  word       the kind, 0                      1, 2 while its statement runs
 *   6  word       d                                the same
 *   8             the entry before it, the         the same
 *                 next one further out
 *   12            the record behind it, 0: none    the same
 *   16            the handler's address            the routine
 *   20            the message of the error it      a4 at the Defer
 *                 took, 0: none
 *   24            with runtime error checking      while its statement runs the
 *                 the head of the list of Gosubs,  entry that stays
 *   28            that of the For loops            free
 *                 (gosublib)
 *
 * In front of the first one stands the sentinel, with P = $FFFFFFFF, d = -1 and
 * the kind 0: a search from the top ends there at the latest, and the newest entry
 * is the sentinel when there is none.  The records behind the newest entry are
 * free.  A Defer below the handler takes the first of them and moves it to its place,
 * so the records do not lie in the order of their addresses.  The first eight are part
 * of the library, further blocks of eight come from AllocMem, with a link of their
 * own in front, stay behind the last one and go when the program ends.  Without
 * memory for one nothing is registered: recdef runs the statement at once, and both
 * raise "Out of Memory!".
 *
 * recret and recpop are gosublib's gosubret and gosubpop with the removal in front
 * of all they change: a handler of the call that takes an error of a Defer finds
 * its call as it was and can leave it with Return.  The compiler uses the
 * four routines for the end of a call in a program in which a call can run a SetErr or
 * a Defer (errscope.h, errscope_tests), elsewhere gosublib's.
 *
 * An error: errtraplib's newtrap asks choose, in supervisor mode, for the
 * newest handler with A7 <= P (sethook, $D206).  choose changes nothing in the
 * chain; the program goes on at start, with the stack pointer of the error, which
 * takes off all above the handler (leave), then loads the registers of its
 * record and jumps to it with the message in d0.  No handler: with the debugger
 * the error goes to the trap handler before, and the chain stays, since the
 * program can go on.  Otherwise the program goes on at final, which takes
 * all entries off, loads the registers of the error and raises it again at its own
 * TRAP #0; the chain is empty then, and the trap handler before gets it.
 * leave takes two steps.  First each running entry drops the rest of its exit:
 * the Defers below it down to its place get an empty routine, handlers stay,
 * and nothing runs.  With the place 0 that ends at the handler that takes the
 * error, the first one below.  The empty ones below the handler go with their
 * block. Then the Defers that are left run, from the top down to the handler;
 * the running entries only go.
 * An errtraplib without sethook (the CD's) has one handler: recset registers
 * direct there, the removal of the last one clears it; the error goes to the newest
 * handler.  The stack pointer is that of a SetErr already, so the Defers above it
 * go without running; without a handler they stay.
 * Before the handler starts:
 * Fixed (#1470): start puts the string base, the library variable of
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
 * error raised in the release goes to the newest live handler, that is to start
 * again, with its own message.  release takes a list away before it frees its
 * blocks, so the next call goes on with the list below.
 * Fixed (#1472): memlib frees all memory of the program before it raises "Out
 * of Memory!".  The init gives it the address of live (setlive, membase + 20),
 * and it frees nothing when that finds a handler for the error or a Defer,
 * whose statement can still need its strings.
 *
 * The init gets four longs on the stack from the compiler (makeinits,
 * libcall.c): 4(sp) bit 0 runtime error checking, bit 1, only set in a program
 * with a Defer, the debugger (debuglib is linked), 8(sp) errtraplib's sethook,
 * 0 without it, 12(sp) the address of the string base, 0 in a program without
 * strings1lib, 16(sp) memlib's jump table, 0 without memlib or when its header
 * lacks BL_RECOVER (the CD's).  A program whose calls of ctrlcend go to
 * recctrlc has its address at 20(sp); in any other what lies there is never
 * used.  A program can run again without being loaded again, so it sets
 * everything.
 */
#include "blitzlib.h"

void recset(void), recclr(void), recend(void), recclh(void);
void recdrop(void), recret(void), recpop(void), rectop(void);
void recdef(void), recproc(void), reccall(void);
void recall(void), recctrlc(void);
void recinit(void), recfinit(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !syslibheader{64010,$d800,$d80d,init,0,finit,0} */
BLITZ_SYSLIBHEADER7(64010, 0xd800, 0xd80d, init, BL_NORET, finit, 0);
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
BLITZ_NULLSUB(reccall, 0, 0);           /* $D80A reccall */
BLITZ_NULLSUB(recall, 0, 0);            /* $D80B recall */
BLITZ_NULLSUB(recctrlc, 0, 0);          /* $D80C recctrlc */
BLITZ_NULLSUB_AT(init, recinit, 0, 0);
BLITZ_NULLSUB_AT(finit, recfinit, 0, 0);
BLITZ_LIBFIN();

/* The data, behind the label data; the compiler knows the first three (rectop): */
#define TOP    "4"              /* the newest entry, the sentinel: none; at 0 its P */
#define TOPDEPTH "8"            /* its d, a word */
#define MODE   "10"             /* a byte: errtraplib does not ask choose; it makes the word negative */
#define CHK    "11"             /* a byte: runtime error checking */
#define ROOT   "12"             /* a4 of the main program */
#define LASTMSG "16"            /* the message of the last error taken, 0: none */
#define SBASEAT "20"            /* the address of the string base, 0: none */
#define SBASE  "24"             /* its value at the program's start */
#define MEMBASE "28"            /* memlib's jump table with release, 0: none */
#define BLOCKS "32"             /* the blocks of AllocMem, 0: none */
#define TAKER  "36"             /* the handler that takes the error, the sentinel: none */
#define AGAIN  "40"             /* the TRAP #0 of an error without a handler */
#define PROGA5 "44"             /* a5 of the program */
#define CTRLC  "48"             /* runerrlib's ctrlcend */
#define DEBUGGED "52"           /* a byte: the debugger */
#define FIRST  "70"             /* the first records, behind the sentinel at 54 */
/* an entry: P at 0 */
#define KIND   "4"              /* a word: 0 a handler, 1 a Defer, 2 its statement runs */
#define DEPTH  "6"
#define PREV   "8"
#define NEXT   "12"
#define ROUTINE "16"            /* the handler's address or the routine of the Defer */
#define MSG    "20"             /* a handler's */
#define GOSUBS "24"
#define FORS   "28"
#define FRAMEA4 "20"            /* a Defer's */
#define PLACE  "24"
#define RSIZE  "32"
#define BSIZE  "260"            /* a block: the link to the one before, 8 records */
#define DEFERBIT "#16"          /* of d0: the kind 1 above d */

/* on to the local label ON unless sp lies in the system stack (SysStkLower to
   SysStkUpper), an address register changed.  sp is a few bytes below A7 of the
   statement, which makes no difference */
#define UNLESS_SYSTEM(reg, on) \
"   movea.l 4.w," reg "\n" \
"   cmpa.l  58(" reg "),sp\n" \
"   bcs.s   " on "\n" \
"   cmpa.l  54(" reg "),sp\n" \
"   bhi.s   " on "\n"

/* the entry a1 is the newest: the head, AT an address register with data, behind
   it on the word of MODE and CHK then */
#define SETHEAD(at) \
"   move.l  (a1),(" at ")+\n" \
"   move.l  a1,(" at ")+\n" \
"   move.w  " DEPTH "(a1),(" at ")+\n"

BLITZ_ASM_BLOCK(seterrlib,
"   .globl  _recset,_recclr,_recend,_recclh,_recinit,_recfinit\n"
"   .globl  _recdrop,_recret,_recpop,_rectop\n"
"   .globl  _recdef,_recproc,_reccall,_recall,_recctrlc\n"
"_rectop:\n"
"data:   .long   -1,0\n"
"   .word   -1,0\n"
"   .long   0,0,0,0,0,0,0,0,0,0\n"
"   .word   0\n"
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
"   move.l  a5," PROGA5 "(a3)\n"
"   move.l  36(sp)," CTRLC "(a3)\n"
"   btst    #1,23(sp)\n"
"   sne     " DEBUGGED "(a3)\n"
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
"   bsr.s   link\n"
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
"   movem.l d0-d1/a0-a1/a6,-(sp)\n"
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
"2: movem.l (sp)+,d0-d1/a0-a1/a6\n"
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

/* the entry a1 is the newest, the sentinel: none is left */
"settop:\n"
"   move.l  a0,-(sp)\n"
"   lea     data(pc),a0\n"
SETHEAD("a0")
"   tst.w   (a0)\n"
"   movea.l (sp)+,a0\n"                /* keeps the CCR */
"   bmi.s   nohook\n"
"   rts\n"
/* an errtraplib that does not ask choose: its handler cleared with the last
   one of the chain, whose newest entry is a1 */
"nohook:\n"
"   move.l  a1,-(sp)\n"
"   bsr.s   handler\n"
"   tst.w   " DEPTH "(a1)\n"
"   bpl.s   1f\n"                      /* not the sentinel */
"   jsr     _blitz_tok+0x8000d202\n"    /* clrerr, keeps everything */
"1: movea.l (sp)+,a1\n"
"   rts\n"

/* a1: the newest handler from the entry a1 on, the sentinel: none */
"1: movea.l " PREV "(a1),a1\n"
"handler:\n"
"   tst.w   " KIND "(a1)\n"
"   bne.s   1b\n"
"   rts\n"

/* a1: the newest entry with a0 <= P, the sentinel: none */
"find:\n"
"   movea.l data+" TOP "(pc),a1\n"
"1: cmpa.l  (a1),a0\n"
"   bls.s   2f\n"
"   movea.l " PREV "(a1),a1\n"
"   bra.s   1b\n"
"2: rts\n"

/* a new block behind the newest entry, which has no record behind it: a1 its first
   record, 0: no memory, and nothing has changed */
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

/* the entries down to a1, which stays, are taken off, the newest first, and the
   Defers among them run, but one whose statement runs already (the end of the
   program, an error) only goes; there is at least one entry.  unwindto: a0 = the
   place.  Keeps d0, a1, a3 and a4, and without a Defer every register but a0 and a2 */
"unwind:\n"
"   movea.l a1,a0\n"
"unwindto:\n"
"   movem.l d0/a0-a1/a3-a4,-(sp)\n"
"1: movea.l data+" TOP "(pc),a2\n"
"   cmpi.w  #1," KIND "(a2)\n"
"   bne.s   3f\n"
"   move.l  4(sp)," PLACE "(a2)\n"
"   move.w  #2," KIND "(a2)\n"
"   move.l  a2,-(sp)\n"
"   movem.l " ROUTINE "(a2),a0/a4\n"
"   jsr     (a0)\n"
"   movea.l (sp)+,a2\n"
"   movea.l " PREV "(a2),a1\n"
"   lea     data(pc),a0\n"
SETHEAD("a0")
"2: cmpa.l  8(sp),a1\n"
"   bne.s   1b\n"
"   movem.l (sp)+,d0/a0-a1/a3-a4\n"
"norun:\n"
"   rts\n"
"3: movea.l " PREV "(a2),a1\n"
"   bsr.w   settop\n"
"   bra.s   2b\n"

/* a0 = A7 of the statement, a1 = A7+K, d0.w = d: the entries of calls that have ended
   go, those of the running call deeper than d go and their Defers run.  a2 = the
   newest entry then; keeps d0, a0, a1, a3 and a4, without a Defer the others too.  Not
   on the system stack */
"trim:\n"
"   cmpa.l  data(pc),a0\n"
"   bls.s   1f\n"
"   move.l  a1,-(sp)\n"
"   bsr.w   find\n"
"   bsr.w   settop\n"
"   movea.l (sp)+,a1\n"
"1: movea.l data+" TOP "(pc),a2\n"
"2: cmpa.l  (a2),a1\n"
"   bcs.s   3f\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   bge.s   3f\n"
"   movea.l " PREV "(a2),a2\n"
"   bra.s   2b\n"
"3: cmpa.l  data+" TOP "(pc),a2\n"
"   beq.s   4f\n"
"   movem.l a0-a1,-(sp)\n"
"   movea.l a2,a1\n"
"   bsr.w   unwind\n"
"   movea.l a1,a2\n"
"   movem.l (sp)+,a0-a1\n"
"4: rts\n"

/* recset and recdef: d0 = d, a0 = the handler or the routine, a1 = A7+K; changes d0, a0,
   a1.  A7 of the statement is 4(sp).  The kind goes into d0 above d.  On with a1 = the
   record behind the newest entry, 0: a block is needed; to the label INSIDE when the newest
   entry belongs to this call or to one that has ended */
#define NEWENTRY(inside) \
"   cmpa.l  data(pc),a1\n" \
"   bcc.w   " inside "\n" \
"   movea.l 4.w,a1\n"                   /* UNLESS_SYSTEM, the short way first */ \
"   cmpa.l  58(a1),sp\n" \
"   bcs.s   1f\n" \
"   cmpa.l  54(a1),sp\n" \
"   bhi.s   1f\n" \
"   rts\n" \
"1: movea.l data+" TOP "(pc),a1\n" \
"   movea.l " NEXT "(a1),a1\n"

/* the end of both: P of the entry a1, and it is the newest; a0 behind d of the head */
#define ONTOP \
"   move.l  sp,d0\n" \
"   addq.l  #4,d0\n" \
"   move.l  d0,(a1)\n" \
"   lea     data(pc),a0\n" \
"   move.l  d0,(a0)+\n" \
"   move.l  a1,(a0)+\n" \
"   move.w  " DEPTH "(a1),(a0)+\n"

"_recdef:\n"
"   bset    " DEFERBIT ",d0\n"
NEWENTRY("inside")
"addcleanup:\n"
"   cmpa.w  #0,a1\n"
"   beq.w   full\n"
"cleanup:\n"
"   move.l  d0," KIND "(a1)\n"          /* and d */
"   move.l  a0," ROUTINE "(a1)\n"
"   move.l  a4," FRAMEA4 "(a1)\n"
ONTOP
"   rts\n"

"_recset:\n"
"   ext.l   d0\n"
NEWENTRY("inside")
"add:\n"
"   cmpa.w  #0,a1\n"
"   beq.s   full\n"
"store:\n"
"   move.l  d0," KIND "(a1)\n"
"   move.l  a0," ROUTINE "(a1)\n"
"   moveq   #0,d0\n"
"   move.l  d0," MSG "(a1)\n"
ONTOP
"   tst.w   (a0)\n"
"   bne.s   1f\n"
"   rts\n"
"1: tst.b   1(a0)\n"                   /* CHK */
"   beq.s   2f\n"
"   move.l  -4(a4)," GOSUBS "(a1)\n"
"   move.l  -8(a4)," FORS "(a1)\n"
"2: tst.w   (a0)\n"
"   bpl.s   3f\n"
"   pea     direct(pc)\n"
"   move.l  (sp)+,d0\n"
"   jsr     _blitz_tok+0x8000d201\n"    /* seterr, changes a0 */
"3: rts\n"

/* both again, without a record */
"full:\n"
"   bsr.w   grow\n"
"   cmpa.w  #0,a1\n"
"   beq.s   norecord\n"
"   btst    " DEFERBIT ",d0\n"
"   bne.w   cleanup\n"
"   bra.s   store\n"
"norecord:\n"
"   btst    " DEFERBIT ",d0\n"
"   beq.s   1f\n"
"   jsr     (a0)\n"                    /* so nothing stays open */
"1: move.l  #nomem,d0\n"
"   trap    #0\n"
"   rts\n"

"inside:\n"
"   move.l  a2,-(sp)\n"
"   lea     8(sp),a2\n"
"   cmpa.l  data(pc),a2\n"
"   bhi.s   6f\n"                      /* else P is in this call: not the system stack */
"   movea.l data+" TOP "(pc),a2\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   blt.s   6f\n"
"   bgt.s   1f\n"
"   btst    " DEFERBIT ",d0\n"
"   bne.s   3f\n"
"   tst.w   " KIND "(a2)\n"
"   bne.s   1f\n"
"   movea.l a2,a1\n"                   /* it replaces the handler of its block */
"   movea.l (sp)+,a2\n"
"   bra.w   store\n"
"1: movea.l " NEXT "(a2),a1\n"
"   movea.l (sp)+,a2\n"
"   btst    " DEFERBIT ",d0\n"
"   bne.s   2f\n"
"   bra.w   add\n"
"2: bra.w   addcleanup\n"
/* a Defer, and its block has entries: is it reached again? */
"3: cmpa.l  " ROUTINE "(a2),a0\n"
"   beq.s   5f\n"
"   movea.l " PREV "(a2),a2\n"
"   cmpa.l  (a2),a1\n"
"   bcs.s   4f\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   beq.s   3b\n"
"4: movea.l data+" TOP "(pc),a2\n"
"   tst.w   " KIND "(a2)\n"
"   bne.s   1b\n"
"   bsr.s   below\n"
"5: movea.l (sp)+,a2\n"
"   rts\n"
/* what lies deeper goes first */
"6:\n"
UNLESS_SYSTEM("a2", "7f")
"   movea.l (sp)+,a2\n"
"   rts\n"
"7: move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   bsr.w   trim\n"
"   movea.l (sp)+,a0\n"
"   movea.l (sp)+,a2\n"
"   btst    " DEFERBIT ",d0\n"
"   beq.w   _recset\n"
"   bra.w   _recdef\n"

/* the newest entry a2 is the handler of the block of a Defer, which goes in below
   it: d0 its kind and d, a0 its routine.  A7 of the statement is 12(sp) */
"below:\n"
"   movea.l " NEXT "(a2),a1\n"
"   cmpa.w  #0,a1\n"
"   bne.s   1f\n"
"   bsr.w   grow\n"
"   cmpa.w  #0,a1\n"
"   beq.w   norecord\n"
"1: move.l  d0," KIND "(a1)\n"
"   move.l  a0," ROUTINE "(a1)\n"
"   move.l  a4," FRAMEA4 "(a1)\n"
"   lea     12(sp),a0\n"
"   move.l  a0,(a1)\n"
"   movea.l " PREV "(a2),a0\n"
"   move.l  a0," PREV "(a1)\n"
"   move.l  a1," NEXT "(a0)\n"
"   movea.l " NEXT "(a1),a0\n"          /* the free record behind */
"   move.l  a2," NEXT "(a1)\n"
"   move.l  a0," NEXT "(a2)\n"
"   cmpa.w  #0,a0\n"
"   beq.s   2f\n"
"   move.l  a2," PREV "(a0)\n"
"2: move.l  a1," PREV "(a2)\n"          /* now it is in the chain */
"   rts\n"

/* 4(sp) = d.w, 6(sp) = K.w; A7 of the statement is 8(sp) */
"_recclr:\n"
"   movem.l d0/a0-a1,-(sp)\n"           /* d is at 16, K at 18 */
"1: movea.l data+" TOP "(pc),a1\n"
"   lea     20(sp),a0\n"
"   cmpa.l  (a1),a0\n"
"   bhi.w   7f\n"
"   adda.w  18(sp),a0\n"                /* A7+K */
"   cmpa.l  (a1),a0\n"
"   bcs.s   4f\n"
"   move.w  16(sp),d0\n"                /* P is in this call: not the system stack */
"   cmp.w   " DEPTH "(a1),d0\n"
"   bgt.s   4f\n"
"   tst.w   " KIND "(a1)\n"
"   bne.s   5f\n"
"2: movea.l " PREV "(a1),a1\n"
"   cmpa.l  (a1),a0\n"
"   bcs.s   3f\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   bgt.s   3f\n"
"   tst.w   " KIND "(a1)\n"
"   beq.s   2b\n"
"   bra.s   6f\n"
"3: lea     data(pc),a0\n"
SETHEAD("a0")
"   tst.w   (a0)\n"
"   bmi.s   8f\n"
"4: movem.l (sp)+,d0/a0-a1\n"
"   rts\n"
/* the newest entry is a Defer; the usual case: the only one */
"5: movea.l a1,a2\n"
"   movea.l " PREV "(a2),a1\n"
"   cmpa.l  (a1),a0\n"
"   bcs.s   9f\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   bgt.s   9f\n"
"6: movea.l " PREV "(a1),a1\n"          /* more than one: down to which? */
"   cmpa.l  (a1),a0\n"
"   bcs.s   10f\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   ble.s   6b\n"
"10: bsr.w  unwind\n"
"   bra.s   4b\n"
"9: move.l  a1," PLACE "(a2)\n"
"   move.w  #2," KIND "(a2)\n"
"   move.l  a2,-(sp)\n"
"   movea.l " ROUTINE "(a2),a0\n"
"   jsr     (a0)\n"
"   movea.l (sp)+,a2\n"
"   movea.l " PREV "(a2),a1\n"
"   lea     data(pc),a0\n"
SETHEAD("a0")
"   move.l  (sp)+,d0\n"
"   addq.l  #8,sp\n"
"   rts\n"
"7:\n"                                  /* entries of calls that have ended */
UNLESS_SYSTEM("a1", "11f")
"   bra.s   4b\n"
"11: bsr.w  find\n"
"   bsr.w   settop\n"
"   bra.w   1b\n"
"8: bsr.w   nohook\n"
"   bra.s   4b\n"

/* the arguments of recclr */
"_recclh:\n"
"   movem.l d0/a0-a2,-(sp)\n"           /* d is at 20, K at 22 */
"   lea     24(sp),a0\n"
"   movea.l a0,a1\n"
"   adda.w  22(sp),a1\n"
"   cmpa.l  data(pc),a1\n"
"   bcs.s   2f\n"
UNLESS_SYSTEM("a2", "1f")
"   bra.s   2f\n"
"1: move.w  20(sp),d0\n"
"   bsr.w   trim\n"
"   bsr.s   own\n"
"   bne.s   2f\n"
"   movea.l " PREV "(a2),a1\n"
"   bsr.w   settop\n"
"2: movem.l (sp)+,d0/a0-a2\n"
"   rts\n"

/* EQ: the newest entry a2 is the handler of the block d0.w, a1 = A7+K */
"own:\n"
"   cmpa.l  (a2),a1\n"
"   bcs.s   1f\n"
"   cmp.w   " DEPTH "(a2),d0\n"
"   bne.s   1f\n"
"   tst.w   " KIND "(a2)\n"
"1: rts\n"

/* 4(sp) = the handler, 8(sp) = d.w, 10(sp) = K.w; A7 of the statement is
   12(sp) */
"_recend:\n"
"   movem.l d0-d1/a0-a2,-(sp)\n"
"   move.l  data+" LASTMSG "(pc),-(sp)\n"   /* the message; the handler is at 28, d at 32, K at 34 */
"   beq.s   3f\n"
UNLESS_SYSTEM("a0", "1f")
"   bra.s   raise\n"
"1: lea     36(sp),a0\n"
"   movea.l a0,a1\n"
"   adda.w  34(sp),a1\n"
"   move.w  32(sp),d0\n"
"   bsr.w   trim\n"
"   bsr.s   own\n"
"   bne.s   raise\n"
"   move.l  " ROUTINE "(a2),d1\n"
"   cmp.l   28(sp),d1\n"
"   bne.s   2f\n"
"   move.l  " MSG "(a2),(sp)\n"
"2: movea.l " PREV "(a2),a1\n"
"   bsr.w   settop\n"
"   tst.l   (sp)\n"
"   bne.s   raise\n"
"3: addq.l  #4,sp\n"
"   movem.l (sp)+,d0-d1/a0-a2\n"
"   rts\n"
"raise:\n"
"   move.l  (sp)+,(sp)\n"              /* as d0 */
"   movem.l (sp)+,d0-d1/a0-a2\n"
"   trap    #0\n"
"   rts\n"

/* at entry: (sp) the own return address, 4(sp) the Gosub's, which is A7 of the call,
   8(sp) the previous head of the list of Gosubs (gosublib) */
"_recpop:\n"
"   move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   bne.s   notgosub\n"
"   cmpa.l  data(pc),a0\n"
"   bhi.s   2f\n"
"1: move.l  (a0),-4(a4)\n"
"   move.l  4(sp),(a0)\n"              /* the own return address */
"   movea.l (sp)+,a0\n"
"   addq.l  #8,sp\n"
"   rts\n"
"2: bsr.s   gosubends\n"
"   lea     12(sp),a0\n"
"   bra.s   1b\n"
"notgosub:\n"
"   movea.l (sp)+,a0\n"
"   move.l  #noreturn,d0\n"
"   trap    #0\n"
"_recret:\n"
"   move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   bne.s   notgosub\n"
"   cmpa.l  data(pc),a0\n"
"   bhi.s   2f\n"
"1: move.l  (a0),-4(a4)\n"
"   move.l  8(sp),(a0)\n"              /* the Gosub's return address */
"   move.l  4(sp),-(a0)\n"             /* the own return address */
"   movea.l (sp),a0\n"
"   addq.l  #8,sp\n"
"   rts\n"
"2: bsr.s   gosubends\n"
"   lea     12(sp),a0\n"
"   bra.s   1b\n"

/* a7 is A7 of the call that ends, or behind its end already */
"_recdrop:\n"
"   cmpa.l  data(pc),sp\n"
"   bcc.s   1f\n"
"   rts\n"
"1: movem.l a0-a1,-(sp)\n"             /* keeps the CCR */
"   lea     8(sp),a0\n"
"2: bsr.s   callends\n"
"3: movem.l (sp)+,a0-a1\n"
"   rts\n"
/* 4(sp) is A7 of the call */
"_reccall:\n"
"   movem.l a0-a1,-(sp)\n"
"   lea     12(sp),a0\n"
"   cmpa.l  data(pc),a0\n"
"   bcc.s   2b\n"
"   bra.s   3b\n"
/* a0 is 4 behind A7 of the call; keeps a1 */
"gosubends:\n"
"   move.l  a1,-(sp)\n"
"   subq.l  #4,a0\n"
"   cmpa.l  data(pc),a0\n"
"   bsr.s   callends\n"
"   movea.l (sp)+,a1\n"
"   rts\n"

/* the call whose A7 is a0 ends: its entries, P = a0, go and their Defers run; those with
   P < a0 are left from calls that have ended.  The CCR: a0 compared with the newest P,
   which is not above it.  Changes a0 and a1, and without a Defer nothing else */
"callends:\n"
"   beq.s   1f\n"                      /* P = A7: not the system stack */
UNLESS_SYSTEM("a1", "1f")
"   rts\n"
"1: movea.l data+" TOP "(pc),a1\n"
"2: tst.w   " KIND "(a1)\n"
"   bne.s   4f\n"
"   movea.l " PREV "(a1),a1\n"
"   cmpa.l  (a1),a0\n"
"   bcc.s   2b\n"
"   lea     data(pc),a0\n"
SETHEAD("a0")
"   tst.w   (a0)\n"
"   bmi.w   nohook\n"
"3: rts\n"
"4: cmpa.l  data(pc),a0\n"
"   beq.s   5f\n"
"   bsr.w   find\n"
"   bsr.w   settop\n"
"   cmpa.l  (a1),a0\n"
"   bne.s   3b\n"
"5: movea.l data+" TOP "(pc),a1\n"
"6: movea.l " PREV "(a1),a1\n"
"   cmpa.l  (a1),a0\n"
"   beq.s   6b\n"
"   bra.w   unwind\n"

/* the procedure with the frame a4 ends: its entries, P < a4, are Defers */
"_recproc:\n"
"   movem.l a0-a1,-(sp)\n"
"   lea     12(sp),a0\n"
"   cmpa.l  data(pc),a0\n"
"   bls.s   2f\n"                      /* P is in this call: not the system stack */
UNLESS_SYSTEM("a1", "1f")
"   bra.s   3f\n"
"1: bsr.w   find\n"
"   bsr.w   settop\n"
"2: movea.l a4,a0\n"
"   bsr.w   find\n"
"   cmpa.l  data+" TOP "(pc),a1\n"
"   beq.s   3f\n"
"   bsr.w   unwind\n"
"3: movem.l (sp)+,a0-a1\n"
"   rts\n"

/* the program ends: all entries go, those of calls that have ended without running */
"_recall:\n"
UNLESS_SYSTEM("a0", "1f")
"   rts\n"
"1: lea     4(sp),a0\n"
"   bsr.w   find\n"
"   bsr.w   settop\n"
"   suba.l  a0,a0\n"
"   lea     sentinel(pc),a1\n"
"   cmpa.l  data+" TOP "(pc),a1\n"
"   bne.w   unwindto\n"
"   rts\n"
/* Ctrl-C, on the stack of the Print */
"_recctrlc:\n"
"   bsr.s   _recall\n"
"   move.l  data+" CTRLC "(pc),-(sp)\n"
"   rts\n"

/* the hook of errtraplib's newtrap, in supervisor mode: d1 = where the program goes
   on, 0: the error goes to the trap handler before.  Behind the return address lies the
   frame of the TRAP #0: SR, PC.  Changes d1 only */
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
"   lea     data(pc),a0\n"
"   move.l  a1," TAKER "(a0)\n"
"   move.l  (a1),d1\n"
"   addq.l  #1,d1\n"
"   beq.s   5f\n"                      /* the sentinel */
"   lea     start(pc),a0\n"
"3: move.l  a0,d1\n"
"4: movem.l (sp)+,a0-a1\n"
"   rts\n"
"5: cmpa.l  " TOP "(a0),a1\n"
"   beq.s   4b\n"                      /* nothing to run, d1 = 0 */
"   tst.b   " DEBUGGED "(a0)\n"
"   bne.s   4b\n"
"   move.l  14(sp),d1\n"
"   subq.l  #2,d1\n"
"   move.l  d1," AGAIN "(a0)\n"
"   lea     final(pc),a0\n"
"   bra.s   3b\n"

/* memlib's err1 asks before it frees the program's memory (setlive): d0 = 0,
   when no handler will take an error its caller raises and no Defer waits.  Changes
   d0 only */
"live:\n"
"   movem.l a0-a1,-(sp)\n"
"   moveq   #0,d0\n"
UNLESS_SYSTEM("a0", "1f")
"   bra.s   3f\n"
"1: lea     data(pc),a1\n"
"   lea     12(sp),a0\n"              /* the caller's A7 */
"   tst.w   " MODE "(a1)\n"
"   bpl.s   2f\n"
"   suba.l  a0,a0\n"                  /* the newest one takes it, live or not */
"2: bsr.w   find\n"
"   move.l  (a1),d0\n"
"   addq.l  #1,d0\n"                  /* 0: the sentinel */
"3: movem.l (sp)+,a0-a1\n"
"   rts\n"

/* an error leaves all above TAKER: a0 = its A7, d1 = the place.  Keeps nothing but
   the stack; a5 may be any at the error */
"leave:\n"
"   movea.l data+" PROGA5 "(pc),a5\n"
"   move.l  d1,-(sp)\n"
"   bsr.w   find\n"
"   bsr.w   settop\n"
"   lea     norun(pc),a3\n"
/* what the running ones had still to do is dropped */
"1: cmpa.l  data+" TAKER "(pc),a1\n"
"   beq.s   5f\n"
"   cmpi.w  #2," KIND "(a1)\n"
"   bne.s   4f\n"
"   movea.l a1,a0\n"
"   move.l  " PLACE "(a1),d1\n"
"2: movea.l " PREV "(a0),a0\n"
"   cmpa.l  d1,a0\n"
"   beq.s   4f\n"
"   tst.w   " KIND "(a0)\n"
"   beq.s   3f\n"
"   move.l  a3," ROUTINE "(a0)\n"
"   bra.s   2b\n"
"3: tst.l   d1\n"
"   bne.s   2b\n"                      /* a handler in between stays */
"4: movea.l " PREV "(a1),a1\n"
"   bra.s   1b\n"
/* the rest runs */
"5: movea.l (sp)+,a0\n"
"   cmpa.l  data+" TOP "(pc),a1\n"
"   bne.w   unwindto\n"
"   rts\n"

/* an error without a handler: the Defers, then the error again at its place */
"final:\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
"   lea     60(sp),a0\n"
"   moveq   #0,d1\n"
"   bsr.s   leave\n"
"   movem.l (sp)+,d0-d7/a0-a6\n"
"   move.l  data+" AGAIN "(pc),-(sp)\n"
"   rts\n"

/* the same from an errtraplib that does not ask choose */
"direct:\n"
"   movea.l data+" TOP "(pc),a1\n"
"   bsr.w   handler\n"
"   bsr.w   settop\n"
"   movea.l a1,a0\n"
"   lea     data(pc),a1\n"
"   bra.s   took\n"
/* the handler TAKER takes the error with the message d0; sp is that of the error */
"start:\n"
"   lea     data(pc),a1\n"
"   movea.l " TAKER "(a1),a0\n"
"   cmpa.l  " TOP "(a1),a0\n"
"   beq.s   took\n"
"   move.l  a0,d1\n"
"   movea.l sp,a0\n"
"   move.l  d0,-(sp)\n"
"   bsr.w   leave\n"
"   move.l  (sp)+,d0\n"
"   lea     data(pc),a1\n"
"   movea.l " TOP "(a1),a0\n"
/* a0 is the handler, a1 the data, since a3 belongs to the program */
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
"3: movea.l " ROUTINE "(a0),a0\n"
"   tst.l   " SBASEAT "(a1)\n"
"   beq.s   2f\n"
"   move.l  " SBASE "(a1),a3\n"
"   move.l  " SBASEAT "(a1),a1\n"
"   move.l  a3,(a1)\n"
"2: jmp     (a0)\n"
);
