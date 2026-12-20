/*
 * gosublib - system library 64020 ($D700-$D703), the port's, not in the
 * original: Return and Pop Gosub of a program compiled with runtime error
 * checking (#1439).  The compiler embeds it with compilerlib, so it works
 * with every library set; a program without Return and Pop Gosub gets
 * nothing of it.
 *
 * The active Gosubs of an invocation (the main program, a procedure, a
 * SetInt routine) form a list whose head is at -4(a4).  A Gosub pushes the
 * previous head, makes the address of that long the new head and calls:
 *
 *   entry + 0   the previous head, 0: none
 *   entry - 4   the return address
 *
 *   $D700 gosubret    Return, with the check
 *   $D701 gosubretnc  Return in a RunErrsOff section
 *   $D702 gosubpop    Pop Gosub, with the check
 *   $D703 gosubpopnc  Pop Gosub in a RunErrsOff section
 *
 * The check: the newest entry is the one on top of the stack.  It fails
 * without an active Gosub and with anything left on the stack since the
 * Gosub (an open For).  Error: "Return without Gosub".
 *
 * Registers: all kept but a0 of gosubret (as runerrlib's retchk); the CCR
 * is no result.  Assembler: the routines work on the caller's stack.
 */
#include "blitzlib.h"

void gosubret(void), gosubretnc(void), gosubpop(void), gosubpopnc(void);

/* !syslibheader{64020,$d700,$d704,0,0,0,0} */
BLITZ_SYSLIBHEADER7(64020, 0xd700, 0xd704, 0, BL_NORET, 0, 0);
BLITZ_NULLSUB(gosubret, 0, 0);          /* $D700 gosubret */
BLITZ_NULLSUB(gosubretnc, 0, 0);        /* $D701 gosubretnc */
BLITZ_NULLSUB(gosubpop, 0, 0);          /* $D702 gosubpop */
BLITZ_NULLSUB(gosubpopnc, 0, 0);        /* $D703 gosubpopnc */
BLITZ_LIBFIN();

/* At entry: (sp) the routine's own return address, 4(sp) the Gosub's,
   8(sp) the previous head. */
BLITZ_ASM_BLOCK(gosublib,
"returnmess: .asciz  \"Return without Gosub\"\n"
"   .even\n"
"returnerr:  move.l  #returnmess,d0\n"
"   trap    #0\n"
"   .globl  _gosubret,_gosubretnc,_gosubpop,_gosubpopnc\n"
"_gosubret:\n"
"   lea     8(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   bne.s   returnerr\n"
"_gosubretnc:\n"
"   move.l  8(sp),-4(a4)\n"
"   move.l  4(sp),8(sp)\n"              /* the Gosub's return address */
"   addq.l  #8,sp\n"
"   rts\n"
"_gosubpop:\n"
"   move.l  a0,-(sp)\n"
"   lea     12(sp),a0\n"
"   cmpa.l  -4(a4),a0\n"
"   movea.l (sp)+,a0\n"                 /* keeps the CCR */
"   bne.s   returnerr\n"
"_gosubpopnc:\n"
"   move.l  8(sp),-4(a4)\n"
"   move.l  (sp),8(sp)\n"               /* the own return address */
"   addq.l  #8,sp\n"
"   rts\n");
