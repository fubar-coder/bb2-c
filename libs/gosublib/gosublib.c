/*
 * gosublib - system library 64020 ($D700-$D702), the port's, not in the
 * original: the checked Return and Pop Gosub (#1439) and the check of Next
 * and Pop For (#1440) of a program compiled with runtime error checking.
 * The compiler embeds it with compilerlib, so it works with every library
 * set; a program without one of these statements in a checked section gets
 * nothing of it.  In a RunErrsOff section the compiler emits Return and Pop
 * Gosub inline and no check for the loops (docs/blitz2/call-frames.md).
 *
 * The active Gosubs of an invocation (the main program, a procedure, a
 * SetInt routine) form a list whose head is at -4(a4).  A Gosub pushes the
 * previous head, makes the address of that long the new head and calls:
 *
 *   entry + 0   the previous head, 0: none
 *   entry - 4   the return address
 *
 *   $D700 gosubret    Return: the compiler emits `jsr gosubret` and `rts`
 *   $D701 gosubpop    Pop Gosub: `jsr gosubpop`
 *   $D702 nextchk     Next, Pop For: a2 = the entry of the loop they belong
 *                     to in the list of open For loops (head at -8(a4)),
 *                     then `jsr nextchk`
 *
 * The check: the newest entry is the one on top of the stack.  It fails
 * without an active Gosub and with anything left on the stack since the
 * Gosub (an open For).  Error: "Return without Gosub".  Both routines
 * take the entry out of the list and return to their caller with RTS;
 * gosubret leaves the Gosub's return address on top of the stack for the
 * caller's RTS.
 *
 * nextchk: the loop's entry is the newest one.  Error: "Next without For".
 * The compiler takes the loop from the stack and out of the list.
 *
 * Registers: all kept but a0 of gosubret (as runerrlib's retchk); the CCR
 * is no result.  Assembler: the routines work on the caller's stack.
 */
#include "blitzlib.h"

void gosubret(void), gosubpop(void), nextchk(void);

/* !syslibheader{64020,$d700,$d703,0,0,0,0} */
BLITZ_SYSLIBHEADER7(64020, 0xd700, 0xd703, 0, BL_NORET, 0, 0);
BLITZ_NULLSUB(gosubret, 0, 0);          /* $D700 gosubret */
BLITZ_NULLSUB(gosubpop, 0, 0);          /* $D701 gosubpop */
BLITZ_NULLSUB(nextchk, 0, 0);           /* $D702 nextchk */
BLITZ_LIBFIN();

/* At entry: (sp) the routine's own return address, 4(sp) the Gosub's,
   8(sp) the previous head. */
BLITZ_ASM_BLOCK(gosublib,
"returnmess: .asciz  \"Return without Gosub\"\n"
"   .even\n"
"nextmess:   .asciz  \"Next without For\"\n"
"   .even\n"
"returnerr:  move.l  #returnmess,d0\n"
"   trap    #0\n"
"nexterr:    move.l  #nextmess,d0\n"
"   trap    #0\n"
"   .globl  _gosubret,_gosubpop,_nextchk\n"
"_gosubret:\n"
"   lea     8(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   bne.s   returnerr\n"
"   move.l  (a0),-4(a4)\n"
"   move.l  4(sp),(a0)\n"               /* the Gosub's return address */
"   move.l  (sp)+,(sp)\n"               /* the own return address */
"   rts\n"
"_gosubpop:\n"
"   move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   movea.l (sp)+,a0\n"                 /* keeps the CCR */
"   bne.s   returnerr\n"
"   move.l  8(sp),-4(a4)\n"
"   move.l  (sp),8(sp)\n"               /* the own return address */
"   addq.l  #8,sp\n"
"   rts\n"
"_nextchk:\n"
"   cmpa.l  -8(a4),a2\n"
"   bne.s   nexterr\n"
"   rts\n");
