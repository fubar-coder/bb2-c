/*
 * pcrel_broken - the check of the unit table with deliberately broken
 * input (ctest units_pcrel_broken, libs/tests/CMakeLists.txt): a library
 * built with blitz_library(... UNITS) whose routine PcrelA branches
 * PC-relative (bsr.w) into PcrelB, another section, so another unit.
 * Placed apart, the branch would miss: blitzlib units refuses it
 * (refusal 4) and the library is not built.  Built only by that test
 * (not part of ALL); system library 64028, tokens $D650-$D651.
 */
#include "blitzlib.h"

void PcrelA(void), PcrelB(void);

/* !syslibheader{64028,$d650,$d652,0,0,0,0,0} */
BLITZ_SYSLIBHEADER(64028, 0xd650, 0xd652, 0, 0, 0, 0, 0);
BLITZ_NULLSUB(PcrelA, 0, 0);            /* $D650 */
BLITZ_NULLSUB(PcrelB, 0, 0);            /* $D651 */
BLITZ_LIBFIN();

BLITZ_ASM_BLOCK(pcrela,
        "   .globl  _PcrelA\n"
        "_PcrelA:\n"
        "   bsr.w   _PcrelB\n"              /* into another unit: refused */
        "   addq.l  #1,d0\n"
        "   rts");

BLITZ_ASM_BLOCK(pcrelb,
        "   .globl  _PcrelB\n"
        "_PcrelB:\n"
        "   moveq   #1,d0\n"
        "   rts");
