/*
 * broken.c - deliberately broken input of the check that -mregparm
 * changes no function that assembler calls (blitzlib regparm, test
 * blitzlib_regparm_broken in libs/CMakeLists.txt); not a library: only
 * its assembler output is checked.
 *   sum_c       a thunk's function with a parameter without BL_REG
 *   plain_c     an alias of a function without any BL_REG
 *   off         a C function that an assembler block calls with its
 *               argument in d0, without BL_REG (medlib's ChannelOff once)
 */
#include "blitzlib.h"

extern ULONG ext(ULONG);

static BLITZ_ROUTINE ULONG sum_c(ULONG n BL_REG(d0), APTR p)
{
    return ext(n) + (ULONG)p;
}
BLITZ_THUNK(sum, sum_c, "d0-d1/a0-a1");

ULONG BLITZ_ROUTINE plain_c(ULONG n)
{
    return ext(n);
}
BLITZ_ALIAS(plain, plain_c);

static BLITZ_ROUTINE void off(UWORD ch)
{
    ext(ch);
}

BLITZ_ASM_BLOCK(block,
"   moveq   #0,d0\n"
"   move.w  d7,d0\n"
"   bsr     _off\n"
"   rts\n")
