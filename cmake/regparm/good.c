/*
 * good.c - the input of the check that -mregparm changes no function that
 * assembler calls that must pass (blitzlib regparm, test
 * blitzlib_regparm_good in libs/CMakeLists.txt): a thunk and an alias of
 * functions with BL_REG on every parameter, a function without
 * parameters called from an assembler block, and a helper without BL_REG
 * that only C calls.
 */
#include "blitzlib.h"

extern ULONG ext(ULONG);

static ULONG helper(ULONG n, APTR p)
{
    return ext(n) + (ULONG)p;
}

static BLITZ_ROUTINE ULONG sum_c(ULONG n BL_REG(d0), APTR p BL_REG(a0))
{
    return helper(n, p) + helper(n + 1, p);
}
BLITZ_THUNK(sum, sum_c, "d0-d1/a0-a1");

ULONG BLITZ_ROUTINE plain_c(ULONG n BL_REG(d1))
{
    return helper(n, 0);
}
BLITZ_ALIAS(plain, plain_c);

static BLITZ_ROUTINE void noargs(void)
{
    ext(0);
}

BLITZ_ASM_BLOCK(block,
"   bsr     _noargs\n"
"   rts\n")
