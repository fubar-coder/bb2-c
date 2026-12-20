/*
 * a4d0lib - a Blitz library for the bug-orig tests of calls with a
 * parameter in a4: library number 4 (no library of the CD or of this build
 * uses it).  A command of a Blitz library cannot have an argument in a4,
 * its arguments are in d0, d1, ...; the declaration of an AmigaOS call can
 * (BLITZ_OSCALL: a list of registers).  So the functions are such
 * calls, into a jump table of this library, whose address the init returns
 * as the base (a6).
 *
 *   TestCallA4D0(a,b)    a in a4, b in d0: an RTS, so the result is b
 *   TestCallA4D0A4(a,b)  the same registers, the result is a
 *   TestCallD0A4(a,b)    a in d0, b in a4: the result is b
 *   TestCallD0A4D0(a,b)  the same registers, an RTS: the result is a
 */
#include "blitzlib.h"

BLITZ_ENTRY_DECL(init);
void a4d0init(void);

BLITZ_OSLIBHEADER(4, init, BL_LONGRET, 0);

BLITZ_OSCALL(4, -2, "TestCallA4D0", "(a,b)", a4, d0);
BLITZ_OSCALL(4, -6, "TestCallA4D0A4", "(a,b)", a4, d0);
BLITZ_OSCALL(4, -6, "TestCallD0A4", "(a,b)", d0, a4);
BLITZ_OSCALL(4, -2, "TestCallD0A4D0", "(a,b)", d0, a4);

BLITZ_NULLSUB_AT(init, a4d0init, 0, 0);
BLITZ_LIBFIN();

/* the jump table (the base is its end) and the init behind it: d0 = the
   base */
BLITZ_ASM_BLOCK(a4d0,
"   .globl  _a4d0init\n"
"   move.l  a4,d0\n"                    /* -6: TestCallA4D0A4, TestCallD0A4 */
"   rts\n"
"   rts\n"                              /* -2: TestCallA4D0, TestCallD0A4D0 */
"_a4d0init:\n"
"   lea     _a4d0init(pc),a0\n"
"   move.l  a0,d0\n"
"   rts\n");
