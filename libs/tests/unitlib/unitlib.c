/*
 * unitlib - the test library of the linking by units (change
 * compilerlib-routine-linking, design D7): system library 64029 with the
 * tokens $D640-$D649, built with blitz_library(... UNITS) like
 * compilerlib, so that blitzlib units writes its table unitlib.lunits.
 * Its units have what compilerlib's have not: references between units
 * (a call, a chain, a helper shared by two entries, a cycle, a data unit
 * written by one entry and read by another, a constant table and a
 * pointer to its end, an error check that calls a helper of the normal
 * code).  Only the host test of the placement uses it
 * (tools/tests/test_libunits.cpp, "[files]"; ctest libunits_files): it is
 * in no library set and no compiler of the tree links it, so its code
 * never runs (the user's answer Q4 of the change, "F4 (b)").  No 32-bit
 * multiply or divide (no libgcc in a library).
 *
 * Number and tokens: 64029 is in no library set of the port, the CD or
 * AmiBlitz3, and $D640-$D649 lie in no token range of a system library
 * there; user library 172, whose block holds them, has at most 11 entries
 * ($D601-$D60B, AmiBlitz3's utilLibs).  `blitzlib numbers` checks the
 * number against acidlibs and deflibs in the build step.
 *
 *   $D640 UnitA      a call into another unit (unit_b)
 *   $D641 UnitChain  a chain of three units: UnitChain -> chain_b -> chain_c
 *   $D642 UnitH1     the helper unit `helper`, shared with UnitH2
 *   $D643 UnitH2
 *   $D644 UnitCyc    two units that call each other: UnitCyc <-> cyc_odd
 *   $D645 UnitCount  the data unit `counter`, written here
 *   $D646 UnitGet    and read here
 *   $D647 UnitTab    the constant table `unit_table`, reached by `lea abs.l`,
 *                    and the pointer unit_table_end to its end
 *   $D648 UnitLeaf   no reference; a PC-relative branch inside its unit
 *   $D649 UnitDiv    error check unitdivchk, which calls the normal helper
 *                    unit_divzero
 */
#include "blitzlib.h"

/* a unit of its own that the compiler keeps as a function */
#define UNIT __attribute__((noinline, noipa))

long UnitA(long x BL_REG(d0)), UnitChain(long x BL_REG(d0)), UnitH1(long x BL_REG(d0));
long UnitH2(long x BL_REG(d0)), UnitCyc(long n BL_REG(d0)), UnitCount(long x BL_REG(d0));
long UnitGet(void), UnitTab(long x BL_REG(d0)), UnitDiv(long a BL_REG(d0), long b BL_REG(d1));
void UnitLeaf(void), unitdivchk(void), unit_divzero(void);

/* !syslibheader{64029,$d640,$d64a,0,0,0,errors,0} */
BLITZ_SYSLIBHEADER(64029, 0xd640, 0xd64a, 0, 0, 0, BLITZ_ERROR_AREA, 0);
BLITZ_NULLSUB(UnitA, 0, 0);             /* $D640 */
BLITZ_NULLSUB(UnitChain, 0, 0);         /* $D641 */
BLITZ_NULLSUB(UnitH1, 0, 0);            /* $D642 */
BLITZ_NULLSUB(UnitH2, 0, 0);            /* $D643 */
BLITZ_NULLSUB(UnitCyc, 0, 0);           /* $D644 */
BLITZ_NULLSUB(UnitCount, 0, 0);         /* $D645 */
BLITZ_NULLSUB(UnitGet, 0, 0);           /* $D646 */
BLITZ_NULLSUB(UnitTab, 0, 0);           /* $D647 */
BLITZ_NULLSUB(UnitLeaf, 0, 0);          /* $D648 */
BLITZ_NULLSUB(UnitDiv, unitdivchk, 0);  /* $D649 */
BLITZ_LIBFIN();

/* ------------------------------------------------------------ a call */

UNIT static long unit_b(long x)
{
    return (x << 2) - x + 1;
}

long UnitA(long x BL_REG(d0))
{
    return unit_b(x) ^ 0x55;
}

/* ------------------------------------------------------------ a chain */

UNIT static long chain_c(long x)
{
    return x ^ 0x1234;
}

UNIT static long chain_b(long x)
{
    return chain_c(x + 7) + 1;
}

long UnitChain(long x BL_REG(d0))
{
    return chain_b(x << 1) - 3;
}

/* ------------------------------------------------- a helper shared by two */

UNIT static long helper(long x)
{
    return (x >> 1) + 9;
}

long UnitH1(long x BL_REG(d0))
{
    return helper(x) + 1;
}

long UnitH2(long x BL_REG(d0))
{
    return helper(x ^ 0xFF) - 1;
}

/* ------------------------------------------------------------ a cycle */

UNIT long cyc_odd(long n);

long UnitCyc(long n BL_REG(d0))
{
    return n > 0 ? cyc_odd(n - 1) + 2 : 1;
}

UNIT long cyc_odd(long n)
{
    return n > 0 ? UnitCyc(n - 1) + 3 : 0;
}

/* -------------------------------------------------- a data unit, shared */

static long counter = 1;

long UnitCount(long x BL_REG(d0))
{
    counter += x;
    return counter;
}

long UnitGet(void)
{
    return counter;
}

/* ------------------------------------- a constant table and its end */

static const short unit_table[8] = { 3, -1, 4, -1, 5, -9, 2, -6 };

/* a pointer to the end of unit_table: its long holds the offset behind
   the table, where the next unit may begin (volatile: read, not folded) */
static const short *const volatile unit_table_end = unit_table + 8;

long UnitTab(long x BL_REG(d0))
{
    const short *p;
    long s = 0;

    for (p = unit_table; p != unit_table_end; p++)
        s += *p ^ x;
    return s;
}

/* ------------------------------------------- a unit without references */

/* d0 = d0 * 16 + 1: a loop and a bsr inside the unit, PC-relative */
BLITZ_ASM_BLOCK(unitleaf,
        "   .globl  _UnitLeaf\n"
        "_UnitLeaf:\n"
        "   moveq   #3,d1\n"
        "1: add.l   d0,d0\n"
        "   dbra    d1,1b\n"
        "   bsr.s   2f\n"
        "   rts\n"
        "2: addq.l  #1,d0\n"
        "   rts");

/* ------------------------------------ an error check with a normal helper */

long UnitDiv(long a BL_REG(d0), long b BL_REG(d1))
{
    unsigned long n = (unsigned long)a, d = (unsigned long)b, q = 0, bit = 1;

    if (!d)
        return 0;
    while (d < n && !(d & 0x80000000UL)) {
        d <<= 1;
        bit <<= 1;
    }
    while (bit) {
        if (n >= d) {
            n -= d;
            q |= bit;
        }
        d >>= 1;
        bit >>= 1;
    }
    return (long)q;
}

/* the normal code's helper of the check: d0 = -1 (never run) */
void unit_divzero(void)
{
    __asm volatile("moveq #-1,d0" : : : "d0");
}

/* unitdivchk: a divisor 0 (d1) calls unit_divzero, a unit of the normal
   code; the error check area may reference the normal code (the other
   direction is refused) */
BLITZ_ERRCHK_ASM(unitdivchk,
        "   .globl  _unitdivchk\n"
        "_unitdivchk:\n"
        "   tst.l   d1\n"
        "   bne.s   1f\n"
        "   jsr     _unit_divzero\n"
        "1: rts");
