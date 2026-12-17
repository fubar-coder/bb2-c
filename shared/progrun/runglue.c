/*
 * runglue.c - the start of the compiled program and the VBR (see runglue.h).
 * 68000 code, MIT syntax.
 */
#include <proto/exec.h>
#include "runglue.h"

__asm__(
"   .text\n"
"   .even\n"
"   .globl  _run_enter\n"
"_run_enter:\n"
"   movem.l d2-d7/a2-a6,-(sp)\n"    /* 44 bytes; the arguments at 48(sp) */
"   movem.l 48(sp),a1/a2/a3\n"
"   move.l  a2,d2\n"
"   move.l  a3,a0\n"
"   moveq   #0,d0\n"
"   moveq   #0,d1\n"
"   moveq   #0,d3\n"
"   moveq   #0,d4\n"
"   moveq   #0,d5\n"
"   moveq   #0,d6\n"
"   move.l  #0x624c745a,d7\n"       /* 'bLtZ' force cli-type run */
"   suba.l  a2,a2\n"
"   suba.l  a3,a3\n"
"   suba.l  a4,a4\n"
"   suba.l  a5,a5\n"
"   move.l  4.w,a6\n"
"   jsr     (a1)\n"                 /* Run the thing! */
"   movem.l (sp)+,d2-d7/a2-a6\n"
"   rts\n"
);

__asm__(
"   .text\n"
"   .even\n"
"   .globl  _run_call\n"
"_run_call:\n"
"   movem.l d2-d7/a2-a6,-(sp)\n"    /* 44 bytes; the argument at 48(sp) */
"   move.l  48(sp),a0\n"
"   jsr     (a0)\n"
"   movem.l (sp)+,d2-d7/a2-a6\n"
"   rts\n"
);

/* the supervisor part: movec vbr,d0 / rte */
extern ULONG run_vbrsuper(void);
__asm__(
"   .text\n"
"   .even\n"
"_run_vbrsuper:\n"
"   .word   0x4e7a,0x0801\n"        /* movec vbr,d0 (68010+) */
"   rte\n"
);

ULONG run_getvbr(void)
{
    return Supervisor((ULONG (*)())run_vbrsuper);
}
