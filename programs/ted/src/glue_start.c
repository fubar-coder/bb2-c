/*
 * glue_start.c - the start of the code hunk (must be the FIRST object of
 * the link; -nostartfiles: no libnix startup in front of it).
 *
 *   hunk+0  bsr.w edstart_stub    (ted.s:22 `bsr edstart`: DOS starts a
 *                                  standalone TED here)
 *   hunk+4  outside_stub           (ted.s:24 `outside`: blitz2 calls
 *                                  `jsr 8(BADDR(seg))` with a1 = edstruct)
 *
 * Standalone, exactly like the original: DOS jumps to +0, edstart (wbheader)
 * reads the arguments and returns with a1 = 0 (ted.s:137 `sub.l a1,a1 /
 * rts`) into +4, so outside runs with a1 = 0 and its final rts returns to
 * DOS.  External: blitz2 calls +4, outside returns a0 = tomain_stub, a1 =
 * comdata, d0 = 0 (Z=1); later blitz2 calls tomain_stub with a0 = file name
 * and gets control back when the editor ends.
 *
 * The bss is the unstored tail of the data hunk; edstart_stub clears it
 * (_bssclear) before any C code runs, outside_stub when a1 != 0 (an external
 * start: edstart did not run); tomain_stub runs after one of them.  On
 * Kickstart 1.x LoadSeg leaves such a tail as the memory was (#963).
 *
 * All three stubs use the REGSTUB frame (glue.h struct m68kregs): the C
 * part may change the saved registers; they are restored with the changes
 * and `tst.l d0` sets the flags.  tools/checkhunk.py checks the layout.
 */
#include "ted.h"

__asm__(
"   .text\n"
"   .even\n"
"   .globl  _begin\n"
"_begin:\n"
"   bsr.w   _edstart_stub\n"        /* hunk+0, 4 bytes */
"   .globl  _outside_stub\n"
"_outside_stub:\n"                  /* hunk+4 */
"   movem.l d0-d7/a0-a6,-(sp)\n"
"   move.l  a1,d0\n"                /* a1 = 0: standalone, edstart cleared it */
"   beq.s   1f\n"
"   bsr.w   _bssclear\n"
"1:\n"
GLUE_LOAD_A4
"   move.l  sp,-(sp)\n"
"   jsr     _outside_c\n"
"   addq.l  #4,sp\n"
"   movem.l (sp)+,d0-d7/a0-a6\n"
"   tst.l   d0\n"
"   rts\n"
"\n"
"   .globl  _tomain_stub\n"
"_tomain_stub:\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
GLUE_LOAD_A4
"   move.l  sp,-(sp)\n"
"   jsr     _tomain_c\n"
"   addq.l  #4,sp\n"
"   movem.l (sp)+,d0-d7/a0-a6\n"
"   tst.l   d0\n"
"   rts\n"
"\n"
/* edstart: called by the bsr at +0 with the DOS registers (d0/a0 = CLI
   arguments).  Returns into +4 with a1 = 0 (other registers as edstart_c
   left them in the frame). */
"_edstart_stub:\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
"   bsr.w   _bssclear\n"
GLUE_LOAD_A4
"   move.l  sp,-(sp)\n"
"   jsr     _edstart_c\n"
"   addq.l  #4,sp\n"
"   movem.l (sp)+,d0-d7/a0-a6\n"
"   sub.l   a1,a1\n"
"   rts\n"
"\n"
/* The bss is cleared here, before any C code runs: the data hunk's .bss
   is not stored in the file (-nostartfiles: no libnix startup), and
   Kickstart 1.x's LoadSeg leaves such a tail as the memory was (#963).
   Clobbers d0/a0/a1 (the callers saved them in their frame). */
"_bssclear:\n"
"   lea     __bss_start,a0\n"
"   lea     __end,a1\n"
"   cmp.l   a1,a0\n"
"   bcc.s   2f\n"
"1: clr.b   (a0)+\n"
"   cmp.l   a1,a0\n"
"   bcs.s   1b\n"
"2: rts\n"
);
