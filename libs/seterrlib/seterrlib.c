/*
 * seterrlib - system library 64010 ($D800-$D808), the port's, not in the
 * original: the registered SetErr handlers of a program (OpenSpec change
 * seterr-scope, #1466).  The compiler embeds it with compilerlib, so it
 * works with every library set; a program without a Defer and without a
 * SetErr that contains something gets nothing of it.
 *
 *   $D800 recset   SetErr: moveq #d,d0 : lea K(a7),a1 : lea handler(pc),a0 :
 *                  jsr recset : jmp behind the handler
 *   $D801 recclr   ClrErr, the end of a block, Pop, Goto: move.l #d<<16|K,-(a7) :
 *                  jsr recclr : addq.l #4,a7
 *   $D802 recend   End SetErr and ErrFail:
 *                  move.l #d<<16|K,-(a7) : pea handler(pc) : jsr recend :
 *                  addq.l #8,a7, with that handler, the d of its SetErr and K at
 *                  the statement
 *   $D803          free
 *   $D804 recdrop  Return: jmp recdrop in place of the rts; Pop Gosub: jsr
 *                  recdrop behind its code
 *   $D805 recret   Return with runtime error checking: jsr recret : rts
 *   $D806 recpop   Pop Gosub with it: jsr recpop
 *   $D807 rectop   no routine: P of the newest record, a long, its address and,
 *                  8 behind, its d, a word.  Where a block ends that has no SetErr
 *                  of its own the call of recclr stands behind a test of the two:
 *                  cmpi.w #d,rectop+8 : bge.s 1f : cmpa.l rectop,a7 : bls.s behind
 *                  : 1
 *   $D808 recdef   Defer (#1477): moveq #d,d0 (move.l from d = 128 on) : lea K(a7),a1 :
 *                  lea routine(pc),a0 : jsr recdef : jmp behind the routine, which
 *                  is the deferred statement and an rts.  Reserved so far: it
 *                  returns, and the statement never runs
 *
 * recdef, as the compiler (stmts.c dodefer) calls it and relies on it:
 *   in     d0.l the depth d, a1 = A7+K, a0 the routine, a4 the frame of the
 *          procedure (one with a Defer always has one), in the main program its a4;
 *          A7 of the statement is 4(sp).  Nothing else is on the stack
 *   out    d0, a0, a1 and the CCR are lost, everything else is kept
 *   the routine (jsr) needs a4 as it was at the Defer and a5 of the program; it
 *          may change every register but a4 and a5, uses the string work area from the
 *          string base on and leaves the stack as it was
 *
 * (The arguments are not behind the jsr: a debugger may run a library call
 * through with a replaced return address, docs/blitz2/call-frames.md.)
 * d is the number of blocks open around the statement in the source, K the
 * bytes they have on the stack there (programs/blitz2/src/errscope.h).
 *
 * The handlers are a stack, ordered by their place in the program: the call,
 * then the block in it (d).  A call is known by its part of the stack: with P,
 * the stack pointer at its SetErr, a handler belongs to
 *   P < A7           a call that has ended,
 *   A7 <= P <= A7+K  the running call,
 *   A7+K < P         a call around it.
 * Every statement removes from the top down to a place: recset and recclr
 * the handlers of the calls that have ended and those of the running call from
 * the depth d on; recset then adds its own, so it replaces that of its block.
 * With nothing to remove recclr returns after one or two comparisons, and the
 * test in front of its call needs no K: from an older handler to a newer one of the
 * same call d grows, so with a newest one of a smaller d there is none to
 * remove, unless that one belongs to a call that has ended (P < A7).
 *
 * recset changes d0, a0 and a1 (the original's SetErr d0 and a0); every other
 * routine keeps every register, d0 can hold the value of a Select.  The CCR is
 * lost.  On the system stack (a SetInt routine) nothing is changed: the
 * handlers are those of the interrupted program.
 *
 * recend removes as recclr does and raises the message of the handler's own
 * record again, the last message if that has gone already (ClrErr in the
 * handler).  A record of its own without a message: it took no error, and
 * the program goes on.  The handler is found by its address and not as the
 * one that took the last error: it can have called a subroutine that took
 * one of its own.  Before the first error it does nothing.  The error is
 * raised with TRAP #0
 * and the message in d0, the other registers as at the statement; on the
 * system stack the last message, the records left alone.
 *
 * A handler has a record of 32 bytes:
 *
 *   0  P
 *   4  d, a word (6: free)
 *   8  the record before it, the next one further out
 *   12 the record behind it, where the next handler goes, 0: no memory yet
 *   16 the handler's address
 *   20 the message of the error it took, 0: none
 *   24 with runtime error checking the head of the list of Gosubs,
 *   28 and that of the list of For loops (gosublib)
 *
 * In front of the first one stands the sentinel, with P = $FFFFFFFF and
 * d = -1: a search from the top ends there at the latest, and the newest record
 * is the sentinel when there is none.  The first eight records are part of the library, further
 * blocks of eight come from AllocMem, stay linked behind the last one and go
 * when the program ends.  Without memory for one recset raises "Out of Memory!"
 * and has changed nothing: a block is needed only when no record was removed.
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

void recset(void), recclr(void), recend(void);
void recdrop(void), recret(void), recpop(void), rectop(void), recdef(void);
void recinit(void), recfinit(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !syslibheader{64010,$d800,$d809,init,0,finit,0} */
BLITZ_SYSLIBHEADER7(64010, 0xd800, 0xd809, init, BL_NORET, finit, 0);
BLITZ_NULLSUB(recset, 0, 0);            /* $D800 recset */
BLITZ_NULLSUB(recclr, 0, 0);            /* $D801 recclr */
BLITZ_NULLSUB(recend, 0, 0);            /* $D802 recend */
BLITZ_NULLSUB_AT(free3, 0, 0, 0);       /* $D803, free: the others keep their numbers */
BLITZ_NULLSUB(recdrop, 0, 0);           /* $D804 recdrop */
BLITZ_NULLSUB(recret, 0, 0);            /* $D805 recret */
BLITZ_NULLSUB(recpop, 0, 0);            /* $D806 recpop */
BLITZ_NULLSUB(rectop, 0, 0);            /* $D807 rectop, data */
BLITZ_NULLSUB(recdef, 0, 0);            /* $D808 recdef */
BLITZ_NULLSUB_AT(init, recinit, 0, 0);
BLITZ_NULLSUB_AT(finit, recfinit, 0, 0);
BLITZ_LIBFIN();

/* The data, behind the label data; the compiler knows the first three (rectop): */
#define TOP    "4"              /* the newest record, the sentinel: none; at 0 its P */
#define TOPDEPTH "8"            /* its d, a word */
#define MODE   "10"             /* a byte: errtraplib does not ask choose; it makes the word negative */
#define CHK    "11"             /* a byte: runtime error checking */
#define ROOT   "12"             /* a4 of the main program */
#define LASTMSG "16"            /* the message of the last error taken, 0: none */
#define SBASEAT "20"            /* the address of the string base, 0: none */
#define SBASE  "24"             /* its value at the program's start */
#define MEMBASE "28"            /* memlib's jump table with release, 0: none */
#define FIRST  "48"             /* the first block, behind the sentinel at 32 */
/* a record: P at 0 */
#define DEPTH  "4"
#define PREV   "8"
#define NEXT   "12"
#define HANDLER "16"
#define MSG    "20"
#define GOSUBS "24"
#define FORS   "28"
#define RSIZE  "32"
#define BSIZE  "256"            /* a block: 8 records */
#define LASTNEXT "236"          /* NEXT of its last one: the block behind */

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
"   .globl  _recset,_recclr,_recend,_recinit,_recfinit\n"
"   .globl  _recdrop,_recret,_recpop,_rectop,_recdef\n"
"_rectop:\n"
"data:   .long   -1,0\n"
"   .word   -1,0\n"
"   .long   0,0,0,0,0\n"
"sentinel: .long -1,-1,0,0\n"
"   .space  " BSIZE "\n"
"nomem:  .asciz  \"Out of Memory!\"\n"
"   .even\n"
"noreturn: .asciz \"Return without Gosub\"\n"
"   .even\n"

"_recinit:\n"
"   movem.l d0/a0-a1/a3,-(sp)\n"        /* the arguments are at 20 */
"   lea     data(pc),a3\n"
"   move.l  a4," ROOT "(a3)\n"
"   clr.l   " LASTMSG "(a3)\n"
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
"   movem.l d0-d1/a0-a2/a6,-(sp)\n"
"   lea     sentinel(pc),a1\n"
"   bsr.s   settop\n"
"   move.l  4.w,a6\n"
"   move.l  data+" FIRST "+" LASTNEXT "(pc),d0\n"
"1: beq.s   2f\n"
"   move.l  d0,a1\n"
"   move.l  " LASTNEXT "(a1),-(sp)\n"
"   move.l  #" BSIZE ",d0\n"
"   jsr     -210(a6)\n"                 /* FreeMem */
"   move.l  (sp)+,d0\n"
"   bra.s   1b\n"
"2: movem.l (sp)+,d0-d1/a0-a2/a6\n"
"_recdef:\n"                          /* reserved: only the rts */
"   rts\n"

/* the eight records of the block a0 follow the record a1; d0, a0, a1 changed */
"link:\n"
"   moveq   #7,d0\n"
"1: move.l  a0," NEXT "(a1)\n"
"   move.l  a1," PREV "(a0)\n"
"   movea.l a0,a1\n"
"   lea     " RSIZE "(a0),a0\n"
"   dbf     d0,1b\n"
"   clr.l   " NEXT "(a1)\n"
"   rts\n"

/* the record a1 is the newest, the sentinel: none is left; a2 changed */
"settop:\n"
"   lea     data(pc),a2\n"
"   move.l  (a1),(a2)+\n"
"   move.l  a1,(a2)+\n"
"   move.w  " DEPTH "(a1),(a2)+\n"
"   tst.w   (a2)\n"
"   bmi.s   nohook\n"
"   rts\n"
/* an errtraplib that does not ask choose: its handler cleared with the last
   record */
"nohook:\n"
"   move.l  a0,-(sp)\n"
"   lea     sentinel(pc),a0\n"
"   cmpa.l  a0,a1\n"
"   bne.s   1f\n"
"   jsr     _blitz_tok+0x8000d202\n"    /* clrerr, keeps everything */
"1: movea.l (sp)+,a0\n"
"   rts\n"

/* a1: the newest record with a0 <= P, the sentinel: none */
"find:\n"
"   movea.l data+" TOP "(pc),a1\n"
"1: cmpa.l  (a1),a0\n"
"   bls.s   2f\n"
"   movea.l " PREV "(a1),a1\n"
"   bra.s   1b\n"
"2: rts\n"

/* recset needs a new block behind the newest record; without memory nothing has
   changed */
"grow:\n"
"   movem.l d0-d1/a0/a6,-(sp)\n"
"   move.l  #" BSIZE ",d0\n"
"   move.l  #0x10001,d1\n"              /* MEMF_PUBLIC, MEMF_CLEAR */
"   movea.l 4.w,a6\n"
"   jsr     -198(a6)\n"                 /* AllocMem */
"   move.l  d0,-(sp)\n"
"   beq.s   7f\n"
"   movea.l d0,a0\n"
"   movea.l data+" TOP "(pc),a1\n"
"   bsr.s   link\n"
"   movea.l (sp)+,a1\n"
"   movem.l (sp)+,d0-d1/a0/a6\n"
"   bra.w   store\n"
"7: addq.l  #4,sp\n"
"   movem.l (sp)+,d0-d1/a0/a6\n"
"   move.l  #nomem,d0\n"
"   trap    #0\n"
"   rts\n"

/* d0.w = d, a0 = the handler, a1 = A7+K; changes d0, a0, a1.  A7 of the
   statement is 4(sp) */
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
"   beq.s   grow\n"
"store:\n"
"   move.w  d0," DEPTH "(a1)\n"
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
/* the newest record belongs to this call or to one that has ended */
"inside:\n"
"   move.l  a2,-(sp)\n"
UNLESS_SYSTEM("a2", "1f")
"   movea.l (sp)+,a2\n"
"   rts\n"
"1: lea     8(sp),a2\n"
"   cmpa.l  data(pc),a2\n"
"   bhi.s   5f\n"
"   movea.l data+" TOP "(pc),a2\n"
"2: cmp.w   " DEPTH "(a2),d0\n"
"   bgt.s   4f\n"
"   movea.l " PREV "(a2),a2\n"
"3: cmpa.l  (a2),a1\n"
"   bcc.s   2b\n"
"4: movea.l " NEXT "(a2),a1\n"          /* a2 stays, the next one is free */
"   movea.l (sp)+,a2\n"
"   bra.w   add\n"
"5: movem.l a0-a1,-(sp)\n"
"   movea.l a2,a0\n"
"   bsr.w   find\n"
"   movea.l a1,a2\n"
"   movem.l (sp)+,a0-a1\n"
"   bra.s   3b\n"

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
"1: move.w  16(sp),d0\n"
"   movea.l data+" TOP "(pc),a1\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   bgt.s   6f\n"
UNLESS_SYSTEM("a1", "2f")
"   bra.s   6f\n"
"2: movea.l data+" TOP "(pc),a1\n"
"3: movea.l " PREV "(a1),a1\n"
"4: cmpa.l  (a1),a0\n"
"   bcs.s   5f\n"
"   cmp.w   " DEPTH "(a1),d0\n"
"   ble.s   3b\n"
"5: lea     data(pc),a0\n"
"   move.l  (a1),(a0)+\n"
"   move.l  a1,(a0)+\n"
"   move.w  " DEPTH "(a1),(a0)+\n"
"   tst.w   (a0)\n"
"   bmi.s   1f\n"
"6: movem.l (sp)+,d0/a1\n"
"7: movea.l (sp)+,a0\n"
"   rts\n"
"8:\n"                                  /* records of calls that have ended */
UNLESS_SYSTEM("a1", "9f")
"   bra.s   6b\n"
"9: move.l  a0,-(sp)\n"
"   lea     24(sp),a0\n"
"   bsr.w   find\n"
"   movea.l (sp)+,a0\n"
"   move.w  16(sp),d0\n"
"   bra.s   4b\n"
"1: bsr.w   nohook\n"
"   bra.s   6b\n"

/* 4(sp) = the handler, 8(sp) = d.w, 10(sp) = K.w; A7 of the statement is
   12(sp) */
"_recend:\n"
"   movem.l d0-d3/a0-a2,-(sp)\n"
"   move.l  data+" LASTMSG "(pc),d3\n"
"   beq.s   5f\n"
UNLESS_SYSTEM("a0", "1f")
"   bra.s   raise\n"
"1: lea     40(sp),a0\n"
"   bsr.w   find\n"
"   move.w  36(sp),d1\n"
"   adda.w  38(sp),a0\n"
"   move.l  32(sp),d2\n"
"2: cmpa.l  (a1),a0\n"
"   bcs.s   4f\n"
"   cmp.w   " DEPTH "(a1),d1\n"
"   bgt.s   4f\n"
"   cmp.l   " HANDLER "(a1),d2\n"
"   bne.s   3f\n"
"   move.l  " MSG "(a1),d3\n"
"   moveq   #0,d2\n"                    /* the newest one of this handler only */
"3: movea.l " PREV "(a1),a1\n"
"   bra.s   2b\n"
"4: bsr.w   settop\n"
"   tst.l   d3\n"
"   bne.s   raise\n"
"5: movem.l (sp)+,d0-d3/a0-a2\n"
"   rts\n"
/* the error with the message d3 */
"raise:\n"
"   move.l  d3,(sp)\n"                 /* as d0 */
"   movem.l (sp)+,d0-d3/a0-a2\n"
"   trap    #0\n"
"   rts\n"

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
"   cmpa.l  data(pc),sp\n"
"   bcc.s   2f\n"
"   rts\n"
"1: movea.l (sp)+,a0\n"
"   bra.s   notgosub\n"
"2: movem.l a0-a1,-(sp)\n"
UNLESS_SYSTEM("a0", "3f")
"   bra.s   5f\n"
"3: lea     8(sp),a0\n"
"   movea.l data+" TOP "(pc),a1\n"
"4: movea.l " PREV "(a1),a1\n"
"   cmpa.l  (a1),a0\n"
"   bcc.s   4b\n"
"   lea     data(pc),a0\n"
"   move.l  (a1),(a0)+\n"
"   move.l  a1,(a0)+\n"
"   move.w  " DEPTH "(a1),(a0)+\n"
"   tst.w   (a0)\n"
"   bpl.s   5f\n"
"   bsr.w   nohook\n"
"5: movem.l (sp)+,a0-a1\n"
"   rts\n"

/* the hook of errtraplib's newtrap, in supervisor mode: d1 = start, 0: no
   record is live.  Changes d1 only */
"choose:\n"
"   movem.l a0-a2,-(sp)\n"
"   move    usp,a0\n"
"   bsr.w   find\n"
"   move.l  (a1),d1\n"
"   addq.l  #1,d1\n"
"   beq.s   1f\n"                      /* the sentinel */
"   bsr.w   settop\n"
"   lea     start(pc),a0\n"
"   move.l  a0,d1\n"
"1: movem.l (sp)+,a0-a2\n"
"   rts\n"

/* memlib's err1 asks before it frees the program's memory (setlive): d0 = 0,
   when no handler will take an error its caller raises.  Changes d0 only */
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

/* the newest record takes the error with the message d0; the data at a1,
   since a3 belongs to the program */
"start:\n"
"   lea     data(pc),a1\n"
"   movea.l " TOP "(a1),a0\n"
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
