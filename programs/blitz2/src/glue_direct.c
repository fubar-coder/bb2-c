/*
 * glue_direct.c - direct mode trap (blitz2.s 3802-3877, chunk 03): the side
 * of the program's runner, which uses the compiler only through b2api.h (it
 * moves to the host with the run, change compiler-ui-to-ted, task 8.3).
 *
 * The debugger / runtime of a compiled program executes
 *     trap #15
 *     dc.l code, firstlocal, firstglobal, returned
 *     dc.w blitzmode
 * to compile one line of BASIC in "direct mode" and run it.
 *
 * directtrap (supervisor, vector VBR+$bc installed at blitz2.s 1705):
 *   skips the 18 parameter bytes, keeps PC/SR in ret15add/ret15cc and
 *   returns with rte to directdo (in the caller's user mode).
 * directdo: builds an rtr frame [ccr.w, ret15add.l], saves d0-d7/a0-a6 and
 *   calls the C part directdo_c, which has the line compiled
 *   (b2_direct).  A non-zero result replaces the frame's
 *   return address: rtr then enters the generated code, which ends with
 *   `jmp ret15add`.  On error directdo_c returns 0 (error text stored in
 *   the parameter block) and rtr returns straight to ret15add.
 * direxit: restores the ccr into the frame, the registers, rtr.
 */
#include "b2api.h"
#include "glue.h"

/* global: the assembler below writes them */
UBYTE *ret15add;                        /* 3802 the address behind the block */
UWORD ret15cc;                          /* 3803 the program's sr */

struct b2 *directb2;                    /* stmts.h */

extern void directtrap(void);

__attribute__((used)) APTR directdo_c(void)
{
    struct b2direct d;

    d.line = *(UBYTE **)(ret15add - 18);
    d.locals = *(APTR *)(ret15add - 14);
    d.globals = *(APTR *)(ret15add - 10);
    d.blitzmode = *(WORD *)(ret15add - 2);
    d.ret = ret15add;
    b2_direct(directb2, &d);
    *(const char **)(ret15add - 6) = d.error;
    return d.code;
}

__asm__(
"   .text\n"
"   .even\n"
"   .globl  _directtrap\n"
"_directtrap:\n"
"   add.l   #18,2(sp)\n"
"   move.l  2(sp),_ret15add\n"
"   move.w  (sp),_ret15cc\n"
"   move.l  #_directdo,2(sp)\n"
"   rte\n"
"\n"
"_directdo:\n"
"   move.l  _ret15add,-(sp)\n"
"   move.w  _ret15cc,-(sp)\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"    /* 15*4 */
GLUE_LOAD_A4                        /* a4 belongs to the compiled program */
"   jsr     _directdo_c\n"
"   tst.l   d0\n"
"   beq.s   1f\n"
"   move.l  d0,4*15+2(sp)\n"        /* install code address */
"1:\n"                              /* direxit */
"   move.w  _ret15cc,4*15(sp)\n"
"   movem.l (sp)+,d0-d7/a0-a6\n"
"   rtr\n"
);
