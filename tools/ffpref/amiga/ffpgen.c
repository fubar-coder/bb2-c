/*
 * ffpgen - the generator of the mathffp reference data (tools/ffpref,
 * README.md there): calls the mathffp.library of the running system by
 * its LVOs on 400 operands and writes every result with the condition
 * codes the call returned, as text.  Run by hand in the emulator (the
 * target ffp-rom-reference, tests/README.md "The FFP reference data"); its
 * output becomes tests/data/ffp-rom-reference.bin through `ffpref
 * convert`.
 *
 * Built from the generator of a tester's one-off comparison of 2026-12-07
 * (the decisions repository, tasks/ffp-rom-reference/t.c): the same
 * operands in the same order, with SPTst's operand in d1 (t.c passed it in
 * d0, its tst column has no meaning), the condition codes of every call,
 * SPFloor and SPCeil.  A division by 0 is not called: the ROM's
 * SPDiv traps on it (divide by zero, vector 5).
 *
 *   ffpgen [FILE]      (default TEST:ffp-rom.txt)
 *
 * Lines (hex results, %08lx; CC a hex digit N=8 Z=4 V=2 C=1 of the
 * condition codes after the call; X is not read):
 *   ver V.R
 *   count N
 *   U A neg R/CC abs R/CC tst I/CC fix I/CC floor R/CC ceil R/CC
 *   B A B add R/CC sub R/CC mul R/CC div R/CC cmp I/CC
 *   F I R/CC
 * with (d1, d0 the registers of the call):
 *   neg, abs, fix, floor, ceil  f(d0 = A)       tst  SPTst(d1 = A)
 *   add, sub, mul, cmp          f(d1 = A, d0 = B): SPSub gives B-A, SPCmp
 *                               the sign of A-B
 *   div                         SPDiv(d1 = B, d0 = A), A/B (only where A and
 *                               B are not 0, else 00000000/0)
 *   F                           SPFlt(d0 = I)
 */
#include <exec/types.h>
#include <exec/libraries.h>
#include <proto/exec.h>
#include <stdio.h>

struct Library *MathBase;

/* the condition codes of the last call */
static unsigned cc;

#define CCREAD "\n\tsmi %2\n\tseq %3\n\tsvs %4\n\tscs %5"
#define CCKEEP cc = (n ? 8u : 0u) | (z ? 4u : 0u) | (v ? 2u : 0u) | (c ? 1u : 0u)

/* d0 = LVO(d1 = r1, d0 = r0) */
#define CALL2(name, off)                                                                   \
    static unsigned long name(unsigned long r1, unsigned long r0)                          \
    {                                                                                      \
        register void *a6 __asm("a6") = MathBase;                                          \
        register unsigned long d1 __asm("d1") = r1;                                        \
        register unsigned long d0 __asm("d0") = r0;                                        \
        unsigned char n, z, v, c;                                                          \
        __asm volatile("jsr %%a6@(-" #off ":W)" CCREAD                                    \
                       : "+d"(d0), "+d"(d1), "=d"(n), "=d"(z), "=d"(v), "=d"(c)            \
                       : "a"(a6)                                                           \
                       : "a0", "a1", "cc", "memory");                                      \
        CCKEEP;                                                                            \
        return d0;                                                                         \
    }

CALL2(SPCmp, 42)
CALL2(SPTst2, 48)
CALL2(SPAdd, 66)
CALL2(SPSub, 72)
CALL2(SPMul, 78)
CALL2(SPDiv, 84)
CALL2(SPFix2, 30)
CALL2(SPFlt2, 36)
CALL2(SPAbs2, 54)
CALL2(SPNeg2, 60)
CALL2(SPFloor2, 90)
CALL2(SPCeil2, 96)

/* the one-operand functions: d0 = x, d1 its complement (they must not read it) */
static unsigned long SPFix(unsigned long x) { return SPFix2(~x, x); }
static unsigned long SPFlt(unsigned long x) { return SPFlt2(~x, x); }
static unsigned long SPAbs(unsigned long x) { return SPAbs2(~x, x); }
static unsigned long SPNeg(unsigned long x) { return SPNeg2(~x, x); }
static unsigned long SPFloor(unsigned long x) { return SPFloor2(~x, x); }
static unsigned long SPCeil(unsigned long x) { return SPCeil2(~x, x); }
/* SPTst: the operand in d1, d0 its complement */
static unsigned long SPTst(unsigned long x) { return SPTst2(x, ~x); }

static unsigned long seed = 12345;
static unsigned long rnd(void)
{
    seed = seed * 1103515245UL + 12345UL;
    return seed >> 8;
}

static unsigned long vals[600];
static int nv;

/* an operand (t.c's rule: no mantissa with the exponent byte's low 7 bits 0, no
   exponent without a mantissa) */
static void add(unsigned long v)
{
    if ((v & 0xFFFFFF00UL) && !(v & 0x7F))
        return;
    if (!(v & 0xFFFFFF00UL) && v)
        return;
    vals[nv++] = v;
}

/* FFP from mantissa m (top bit set), exponent e, sign s */
static unsigned long mk(unsigned long m, int e, int s)
{
    return (m & 0xFFFFFF00UL) | (s ? 0x80 : 0) | ((e + 64) & 0x7F);
}

/* "R/CC" of a result and the condition codes of its call */
static void put(FILE *f, const char *name, unsigned long r)
{
    fprintf(f, " %s %08lx/%x", name, r, cc);
}

/* an F line: SPFlt of v */
static void putf(FILE *f, long v)
{
    unsigned long r = SPFlt((unsigned long)v);

    fprintf(f, "F %ld %08lx/%x\n", v, r, cc);
}

static void puti(FILE *f, const char *name, long r)
{
    fprintf(f, " %s %ld/%x", name, r, cc);
}

int main(int argc, char **argv)
{
    static const long iv[] = { 1, -1, 2, 3, 7, 10, 100, 1000, 12345, 65535, 65536, 16777215, 16777216,
                               16777217, 2147483647L, -2147483647L - 1, -12345, 33333333, 999999999,
                               123456789, 1000000, 100000000L };
    static const long dv[] = { 1, 3, 10, 100, 1000, 1000000, 1000000000 };
    FILE *f;
    int i, j;

    MathBase = OpenLibrary((CONST_STRPTR) "mathffp.library", 0);
    if (!MathBase)
        return 20;
    f = fopen(argc > 1 ? argv[1] : "TEST:ffp-rom.txt", "w");
    if (!f) {
        CloseLibrary(MathBase);
        return 21;
    }
    fprintf(f, "ver %u.%u\n", (unsigned)MathBase->lib_Version, (unsigned)MathBase->lib_Revision);
    /* the operands: edges, powers of 2, Pi, 0.1, 0.3, 1/3, 2/3, ... */
    add(0);
    add(0x80000041UL);
    add(0x80000041UL | 0x80);
    add(0x80000042UL);
    add(0xA0000042UL);
    add(0xFFFFFF7FUL);
    add(0xFFFFFFFFUL);
    add(0x80000000UL | 0x01);
    add(0x80000000UL);
    add(0xC90FDB42UL);
    add(0xC90FDB42UL | 0x80);
    add(0xCCCCCD7DUL);
    add(0x99999A7FUL);
    add(0xAAAAAB7FUL);
    add(0xD5555580UL);
    add(0x80000001UL);
    for (i = -70; i <= 70; i += 3) {
        add(mk(0x80000000UL, i, 0));
        add(mk(0xFFFFFF00UL, i, 1));
        add(mk(0xB504F300UL, i, 0));
    }
    for (i = 0; i < (int)(sizeof iv / sizeof *iv); i++)
        add(SPFlt((unsigned long)iv[i]));
    /* decimal values through SPFlt and SPDiv */
    for (i = 0; i < 7; i++)
        for (j = 0; j < 7; j++)
            add(SPDiv(SPFlt(dv[i]), SPFlt(dv[j])));
    while (nv < 400) {
        unsigned long m = rnd() << 8 | 0x80000000UL;
        add(mk(m, (int)(rnd() % 100) - 50, rnd() & 1));
    }
    fprintf(f, "count %d\n", nv);
    for (i = 0; i < nv; i++) {
        unsigned long a = vals[i];

        fprintf(f, "U %08lx", a);
        put(f, "neg", SPNeg(a));
        put(f, "abs", SPAbs(a));
        puti(f, "tst", (long)SPTst(a));
        puti(f, "fix", (long)SPFix(a));
        put(f, "floor", SPFloor(a));
        put(f, "ceil", SPCeil(a));
        fputc('\n', f);
    }
    for (i = 0; i < nv; i++)
        for (j = 0; j < nv; j += (i < 60 ? 1 : 7)) {
            unsigned long a = vals[i], b = vals[j];

            fprintf(f, "B %08lx %08lx", a, b);
            put(f, "add", SPAdd(a, b));
            put(f, "sub", SPSub(a, b));
            put(f, "mul", SPMul(a, b));
            if ((b & 0xFFFFFF00UL) && (a & 0xFFFFFF00UL))
                put(f, "div", SPDiv(b, a));
            else
                fprintf(f, " div 00000000/0");
            puti(f, "cmp", (long)SPCmp(a, b));
            fputc('\n', f);
        }
    /* SPFlt on cubes and random whole numbers */
    for (i = -300; i <= 300; i++) {
        long v = (long)i * i * i;

        putf(f, v);
    }
    for (i = 0; i < 300; i++) {
        long v = (long)(rnd() << 7) * (i & 1 ? -1 : 1);

        putf(f, v);
    }
    fclose(f);
    CloseLibrary(MathBase);
    return 0;
}
