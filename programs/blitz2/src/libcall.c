/*
 * libcall.c - chunk 07, blitz2.s 10684-12135:
 * number fetch, code push/pull, library call / init code generation,
 * compile-time constant evaluation, include reader, Data poking and the
 * CNIF/CSIF compare helpers.  See notes/survey-07.md and libcall.h.
 */
#include "blitz2.h"
#include "exprtype.h"
#include "exprtree.h"
#include "exprarith.h"
#include <proto/exec.h>
#include <proto/dos.h>
#include <string.h>

/* asm `tst.b debugga`: tests the high byte of the word (big endian) */
#define DEBUGGA_B ((debugga & 0xff00) != 0)

/* mathffp LVOs (asm: jsr -n(a6) with a6 = maths) */
#define SPFlt (-36)

/* long read of a template (two words, no type punning) */
static inline ULONG tl(const UWORD *p)
{
    return ((ULONG)p[0] << 16) | p[1];
}

/* ===================================================================
 * register results
 * =================================================================== */

/* asm d3/d6 of the number fetch.  They stay globals (file-local): the
   fetch routines set them at any depth of the recursive evaluator (eval ->
   getelement -> fetchnum...), and evalconst2 hands them as d3/d6 into the
   generated code and reads d6 back after it ran (the float flag of the
   constant), like the asm. */
static ULONG numval;    /* asm d3: value (int or FFP) */
static WORD numfloat;   /* asm d6: 0 int, != 0 float */

/* No asm counterpart (#1186, a port defect of the #1177 fix): a decimal
   literal with a point or an exponent that the byte sizing of consttype2
   made a whole number (litcut, set by consttype2; since the fix of #1188
   only a whole-valued one, 2.0 or 1e2): the leaf's ELF_CUT, for the
   comparison it may be the left operand of (eval.c ownleft) */
static BOOL litcut;

BOOL datafrac;          /* libcall.h */
BOOL datadecset;        /* libcall.h */
BOOL datapoint;         /* libcall.h */
int64_t datadec;        /* libcall.h */

/* Fixed (#1070): the literal consttype2 sizes next is negated (litneg in
   libcall.h); consttype2 takes it and clears it */
BOOL litneg;

/* the constant fetched next is a $ or % pattern (libcall.h) */
BOOL litpattern;

/* No asm counterpart (the warning quickwrap; the notation of a whole
   constant, #1321): the evaluation of evalconst2 fetched a pattern, a $ or
   % number or a pattern #constant (litpat); evalconstpat its result
   (libcall.h) */
static BOOL litpat;
BOOL evalconstpat;

/* No asm counterpart (the typing pass, eval.c p5constleaf):
   the whole number consttype2 sized last, before a Float type made it an
   FFP value */
static ULONG constint;

/* No asm counterpart (type-system-rework task 3.3, #1231; the typing
   pass): the fraction digits and the exponent of the decimal literal
   fetched last (its written value is decsig * 10^(litexp - litdigits +
   decdropped)), so that the exactness of a literal with a point in 16.16
   is judged on what is written, not on its FFP value (13333.2 is not
   exact, its FFP value is: spec compiler/expression-types, "A constant
   with a point is read by its operands"); set by fetchnum, fetchpoint2,
   dothee */
static int litdigits, litexp;
static int decdigits;           /* the digits fetchdec read last */

/* No asm counterpart (#1239): the digits of the decimal literal fetched
   last as one digit string, those of the whole part and of the fraction
   alike (3.14159265 is 314159265 and 8 fraction digits), beside numval:
   the leading significant digits (at most 19), the digits behind them and
   whether one of these was not 0; set by fetchdec from decstart on.  The
   value of a literal with a point or an exponent is computed from them
   (decffp). */
static uint64_t decsig;
static int decsigdigits, decdropped;
static BOOL decrest;
/* fetchdec's numval overflowed: a shift the asm refuses (bcs overerr), an
   add that carried (the asm does not check it: the value wraps) */
static BOOL decshift, deccarry;
/* the whole part of the literal is 2^32 or more (litinexact) */
static BOOL litbig;

/* No asm counterpart (#1250): the significant digits of the decimal
   literal fetched last, as decsig's but not limited to 19 (the cut
   48.16 value needs up to 15 whole and 16 fraction digits): the first
   DECBUF of them, the number of digits behind them and whether one of
   these was not 0; set by fetchdec from decstart on.  decvalid: the
   number fetched last is a decimal literal whose digits these are (set by
   fetchnum and fetchfrac, cleared by fetchnum3), not a $ or % pattern, a
   #constant or a value evalconst computed. */
#define DECBUF NUMSTATE_DECBUF
static UBYTE decbuf[DECBUF];
static int decbufn, decbufdropped;
static BOOL decbufrest, decvalid;
/* the constant consttype2 sized last is such a literal (its decvalid) */
static BOOL litdec;

/* libcall.h numsave/numrestore (#1360): the number fetch's state around
   getchar's constant maker */
void numsave(struct numstate *s)
{
    s->decsig = decsig;
    s->numval = numval;
    s->numfloat = numfloat;
    s->litneg = litneg;
    s->litbig = litbig;
    s->decrest = decrest;
    s->decshift = decshift;
    s->deccarry = deccarry;
    s->decbufrest = decbufrest;
    s->litdigits = litdigits;
    s->litexp = litexp;
    s->decdigits = decdigits;
    s->decsigdigits = decsigdigits;
    s->decdropped = decdropped;
    s->decbufn = decbufn;
    s->decbufdropped = decbufdropped;
    memcpy(s->decbuf, decbuf, sizeof decbuf);
}

void numrestore(const struct numstate *s)
{
    decsig = s->decsig;
    numval = s->numval;
    numfloat = s->numfloat;
    litneg = s->litneg;
    litbig = s->litbig;
    decrest = s->decrest;
    decshift = s->decshift;
    deccarry = s->deccarry;
    decbufrest = s->decbufrest;
    litdigits = s->litdigits;
    litexp = s->litexp;
    decdigits = s->decdigits;
    decsigdigits = s->decsigdigits;
    decdropped = s->decdropped;
    decbufn = s->decbufn;
    decbufdropped = s->decbufdropped;
    memcpy(decbuf, s->decbuf, sizeof decbuf);
}

/* the value n / 10^(k - e) (n: the digits, k of them behind the point,
   trailing zeros dropped; e: the exponent) is not exact in 16.16 */
static BOOL inexact16(uint64_t n, int k, int e)
{
    uint64_t p5 = 1;
    int t, i, tz;

    if (k > 12)
        return TRUE;
    t = k - e;                  /* the value is n / 10^t */
    if (t <= 0 || !n)
        return FALSE;
    if (t > 27)
        return TRUE;            /* 5^t beyond n */
    for (i = 0; i < t; i++)
        p5 *= 5;
    if (n % p5)
        return TRUE;
    for (tz = 0; !(n & 1); tz++)
        n >>= 1;
    return tz + 16 < t;
}

/* the written value of the literal is not exact in 16.16 (also where it
   is beyond what this judges: then a Float, as a value not exact) */
static BOOL litinexact(void)
{
    uint64_t n;
    int k;

    /* the digit string; a whole part from 2^32 or a digit not 0 beyond
       the 19 kept is beyond what this judges */
    if (litbig || decrest)
        return TRUE;
    n = decsig;
    k = litdigits - decdropped;         /* the fraction digits in n */
    while (k > 0 && !(n % 10)) {
        n /= 10;
        k--;
    }
    return inexact16(n, k, litexp);
}


static ULONG fetchnum3(ULONG val, UWORD tsf, UWORD *type, BOOL data);
static int64_t litq48(unsigned *flags);
static BOOL decbeyond(void);
static ULONG consttype2(UWORD *type, ULONG val, BOOL data);
static ULONG fetchpoint2(UWORD *type, BOOL data, BOOL frac);
static void dothee(void);
static UWORD fetchdec(UWORD c, ULONG *divisorp);

/* No asm counterpart (#1239): a new digit string (decsig) */
static void decstart(void)
{
    decsig = 0;
    decsigdigits = decdropped = 0;
    decrest = FALSE;
    decbufn = decbufdropped = 0;
    decbufrest = FALSE;
}

/* No asm counterpart (#1250): the written value of the digit string with
   fracdigits digits behind the point and the exponent dexp as 48.16, the
   magnitude cut down (exprarith_dec_q48); *flags EXA_OVF (a whole part
   of 2^47 or more), EXA_INEXACT (not a multiple of 1/65536) */
static int64_t decq48(int fracdigits, int dexp, unsigned *flags)
{
    int e = dexp - fracdigits + decbufdropped;  /* the value is decbuf * 10^e */
    int wn = decbufn + e;                       /* the digits of the whole part */
    uint64_t whole = 0, frac = 0;
    ULONG w9 = 0;
    BOOL rest = decbufrest;
    int i;

    if (wn > 15) {                              /* 10^15 and more */
        *flags |= EXA_OVF;
        return 0;
    }
    for (i = 0; i < wn && i < 9; i++)           /* up to 9 digits in 32 bits */
        w9 = w9 * 10 + (i < decbufn ? decbuf[i] : 0);
    whole = w9;
    for (; i < wn; i++)
        whole = whole * 10 + (i < decbufn ? decbuf[i] : 0);
    if (wn >= decbufn) {
        /* no digit kept behind the point (a whole literal): the whole
           part alone, as exprarith_dec_q48 gives it with a fraction of 0,
           without its 16 steps of long division in 64 bits */
        if (whole >= (uint64_t)1 << 47) {
            *flags |= EXA_OVF;
            return 0;
        }
        if (rest)
            *flags |= EXA_INEXACT;
        return (int64_t)(whole << 16);
    }
    for (i = wn; i < wn + 16; i++)              /* the first 16 fraction digits */
        frac = frac * 10 + (i >= 0 && i < decbufn ? decbuf[i] : 0);
    for (i = wn + 16 > 0 ? wn + 16 : 0; i < decbufn; i++)
        if (decbuf[i])
            rest = TRUE;
    return exprarith_dec_q48(whole, frac, 16, rest, flags);
}

/* No asm counterpart (#1239): the FFP value of the digit string with
   fracdigits digits behind the point and the exponent litexp, the nearest
   Float; "Numeric Over Flow" above the largest one */
static ULONG decffp(int fracdigits)
{
    unsigned fl = 0;
    ULONG v = exprarith_dec_ffp(decsig, litexp - fracdigits + decdropped, decrest, &fl);

    if (fl & EXA_OVF)
        overerr();
    return v;
}

/* ===================================================================
 * number fetch
 * =================================================================== */

/* blitz2.s:10701 fetchdata .datado - dispatch on the first char */
static ULONG datado(UWORD c, UWORD *type)
{
    if (c == '$')
        return fetchhex(type, TRUE);
    if (c == '%')
        return fetchbin(type, TRUE);
    /* .doit */
    if (c != '.')
        return fetchnum(c, type, TRUE);
    return fetchfrac(c, type, TRUE);
}

/* No asm counterpart (#1328): the Data value just fetched, whose first
   character is c and whose sign neg is, is written in decimal (not with $
   or %) and its written value is a whole number up to 2^47-1 in magnitude
   (with a point or without): that value, signed, into datadec (datadecset;
   dodata takes it as a Data.l value) */
static void datawhole(UWORD c, BOOL neg)
{
    unsigned fl = 0;
    int64_t m;

    if (c == '$' || c == '%')
        return;
    m = litq48(&fl);
    if ((fl & (EXA_OVF | EXA_INEXACT)) || (m & 0xffff))
        return;
    datadec = neg ? -(m >> 16) : m >> 16;
    datadecset = TRUE;
    datapoint = numfloat != 0;
}

/* blitz2.s:10686 fetchdata - fetch number and update type if necessary! */
ULONG fetchdata(UWORD *type, ULONG *raw)
{
    UWORD c;
    ULONG val;

    /* (asm: dfetch = -1; C passes data = TRUE down the fetch routines) */
    datafrac = FALSE;
    datapoint = FALSE;
    datadecset = FALSE;
    c = getchar3();
    if (c != '-') {
        litneg = FALSE;
        val = datado(c, type);
        *raw = numval;
        datawhole(c, FALSE);
        return val;
    }
    c = getchar3();
    litneg = TRUE;                  /* Fixed (#1070) */
    val = datado(c, type);
    *raw = numval;
    datawhole(c, TRUE);
    if (*type < T_FLOAT)
        return (ULONG)-(LONG)val;
    /* .nfp: negate floating point data! */
    return val ^ 0x80;          /* bchg #7,d0 (FFP sign bit) */
}

/* blitz2.s:10709 fetchfrac */
ULONG fetchfrac(UWORD c, UWORD *type, BOOL data)
{
    (void)c;
    numval = 0;
    decstart();
    litbig = FALSE;
    return fetchpoint2(type, data, TRUE);
}

/* blitz2.s:10712 fetchnum */
ULONG fetchnum(UWORD c, UWORD *type, BOOL data)
{
    ULONG divisor, val;
    UWORD tsf;

    numval = 0;
    decstart();
    c = fetchdec(c, &divisor);
    /* Fixed (#1239): the original refused a number with a point or an
       exponent whose whole part is 8388608 or more ("Numeric Over Flow"),
       although its value is a Float (fetchpoint's and this check: its
       digits go to FFP through a Long and SPFlt, exact below 2^24), and a
       whole part from 2^32 wrapped (the add of fetchdec is not checked:
       4294967296.0 was 0.0).  DIFF: every number with a point or an
       exponent is the nearest Float of its digit string (decffp), also
       where the original's path (SPFlt of the whole part and of the
       fraction, SPDiv by 10^digits, SPAdd, SPMul or SPDiv by the power of
       ten) gives the neighbouring Float (1.3: $A6666641, the original
       $A6666741), so that a lone literal and the same literal in a
       constant expression are equal (kind B, docs/blitz2/deviations.md) */
    litbig = decshift || deccarry;
    if (c == '.')
        return fetchpoint2(type, data, FALSE);  /* fetchpoint */
    c |= 32;
    if (c != 'e') {
        /* a whole number: numval holds its low 32 bits (the asm's
           fetchdec refuses a shift that overflows, bcs overerr, and does
           not check its adds, so a literal whose add carried wrapped
           silently: r.l=4294967296 was 0, Data.l 4294967297 1).
           Fixed (#1328): a whole literal from 2147483648 up to 2^47-1 is
           read as the decimal calculation of its value, as 2147483647+1
           (#1321); the originals took the Long of its low 32 bits
           everywhere (NPrint 2147483648 printed -2147483648), the port
           refused one from 2^32 until then (#1248) (the typing pass: its
           written value as a 48.16 constant where no whole value is
           needed, its low 32 bits with the warning decwrap where one is;
           a Data value: dodata); beyond 2^47-1 it is "Numeric Over Flow"
           everywhere, and from 2^32 where the typing pass does not read
           the constant (not a Data value) */
        unsigned fl = 0;
        int64_t m = decq48(0, 0, &fl);

        if ((fl & EXA_OVF) || (m >= (int64_t)1 << 48 && !data && !p5takesconst()))
            overerr();
        decvalid = TRUE;            /* #1250 */
        return fetchnum2(numval, type, data);
    }
    numfloat = -1;
    litdigits = litexp = 0;
    dothee();
    /* Fixed (#1294): the original multiplied by the power of ten with
       SPMul, which saturates to the largest Float when the exponent of its
       product reaches $80 before the product is normalized (9E+18 was
       $FFFFFF7F, 9.5E+18 too, without an error); decffp gives the nearest
       Float and "Numeric Over Flow" above the largest one */
    numval = decffp(0);
    c = reget();
    tsf = *type;
    decvalid = TRUE;                /* #1250 */
    val = consttype2(type, c, data);
    return fetchnum3(val, tsf, type, data);
}

/* blitz2.s:10737 fetchpoint2 - now a float.  in: numval = whole part;
   frac: the number began with the point (fetchfrac).  The value is the
   nearest Float of the digit string (decffp; the original's FFP steps:
   fetchnum) */
static ULONG fetchpoint2(UWORD *type, BOOL data, BOOL frac)
{
    ULONG divisor, val;
    UWORD c, tsf;

    numfloat = -1;
    litdigits = litexp = 0;
    c = getchar3();
    if (!tstnum(c)) {
        /* Fixed (#10): "1." is the float 1, as "1.0"; the original wanted
           a digit after the point.  A point alone and a point before a
           letter or '_' ("4.w") stay syntax errors. */
        if (frac || tstalpha(c) || c == '_')
            syntaxerr();
        numval = decffp(0);
        goto pskip2;
    }
    numval = 0;
    c = fetchdec(c, &divisor);      /* get int frac */
    litdigits = decdigits;
    /* Fixed (#1239): the original refused a fraction of 8388608 or more
       ("Numeric Over Flow": 3.14159265, 2.147483647e9), its Long wrapped
       on a carry, and the divisor 10^digits wrapped from 10 digits
       (0.0000000001 was about 7.09e-10).  Fixed (#11): the exponent is
       read after a fraction of value 0 too ("1.0e5"); the original's
       .pskip went past this check and left the 'e' unread */
    c = reget();
    c |= 32;
    if (c == 'e')
        dothee();                   /* E Something! */
    numval = decffp(litdigits);
pskip2:
    c = reget();
    tsf = *type;
    decvalid = TRUE;                /* #1250 */
    val = consttype2(type, c, data);
    return fetchnum3(val, tsf, type, data);
}

/* blitz2.s:10804 getsign - 1 or 2 exponent digits into litexp (asm d4:
   the FFP 10^n of the table facts, blitz2.s:10822) */
static void getsign(UWORD c)
{
    UWORD power;

    if (!tstnum(c))
        syntaxerr();
    power = c - 48;
    c = getchar3();
    if (tstnum(c)) {
        power = power * 10 + (UWORD)(c - 48);
        getchar3();
    }
    /* .skip: power=number E+10 */
    if (power > 18)
        overerr();
    litexp = power;
}

/* blitz2.s:10775 dothee - Suss stuff after the E: the exponent into
   litexp (the asm multiplies or divides the FFP value so far by the
   power of ten; decffp takes it from litexp) */
static void dothee(void)
{
    UWORD c = getchar3();

    if (c == '-') {
        c = getchar3();
        getsign(c);
        litexp = -litexp;
        return;
    }
    if (c == '+')                   /* .pos */
        c = getchar3();
    /* .pos2 */
    getsign(c);
}

/* blitz2.s:10833 fetchdec - numval = numval*10 + digits; *d5 = 10^digits
   (divisor for frac convert!).  Returns the next (non digit) char.
   DIFF (#1239): an overflow of numval is not refused here: decshift and
   deccarry say it happened, the caller decides once the character after
   the digits is known (fetchnum: a whole number refuses the shift as the
   asm does).  The digits also go on the digit string (decsig). */
static UWORD fetchdec(UWORD c, ULONG *divisorp)
{
    ULONG divisor = 1, twice, sum;
    UWORD d;

    decdigits = 0;
    decshift = deccarry = FALSE;
    do {
        d = (UWORD)(c - 48);
        decdigits++;
        divisor = divisor * 10;     /* unchecked, as the asm */
        /* only the shifts are overflow checked (bcs overerr) */
        if (numval & 0x80000000)
            decshift = TRUE;
        numval <<= 1;
        twice = numval;
        if (numval & 0x80000000)
            decshift = TRUE;
        numval <<= 1;
        if (numval & 0x80000000)
            decshift = TRUE;
        numval <<= 1;
        sum = numval + twice;
        if (sum < twice)
            deccarry = TRUE;
        numval = sum + d;
        if (numval < sum)
            deccarry = TRUE;
        if (decsig || d) {          /* leading zeros are not significant */
            if (decsigdigits < 19) {
                decsig = decsig * 10 + d;
                decsigdigits++;
            } else {
                decdropped++;
                if (d)
                    decrest = TRUE;
            }
            if (decbufn < DECBUF)       /* #1250 */
                decbuf[decbufn++] = (UBYTE)d;
            else {
                decbufdropped++;
                if (d)
                    decbufrest = TRUE;
            }
        }
        c = getchar3();
    } while (tstnum(c));
    *divisorp = divisor;
    return c;
}

/* no asm counterpart; replaces blitz2.s:10860-10888 fetchnum3's .doit,
   .word and .long - the code of the constant's leaf l (the action's p):
   move.w/move.l #value,D(regat): the byte a byte value is compared with
   sign-extended (#978, ELF_SIGNEXT, only a Word leaf: byteconst), the FFP
   value of a literal made a whole number that is a comparison's left
   operand (#1186, ELF_FFP), the low word of a later array index (#1179,
   ELF_NARROW: move.w).  It uses only the leaf and the emitter's state; it
   leaves the code in l->start..l->end. */
static void constemit(struct expract *a)
{
    struct exprnode *l = a->p;
    ULONG at = pc, val = l->value;

    if (l->lflags & ELF_SIGNEXT)    /* compared with a byte value (#978) */
        val |= 0xff00;              /* a Word leaf: move.w */
    if (l->lflags & ELF_FFP) {      /* #1186: the Float it is */
        pokewd((UWORD)(regat << 9) | 0x203c);
        pokel(l->aux);
        l->start = at;
        l->end = pc;
        return;
    }
    switch (l->tafter) {
    case T_BYTE:
    case T_WORD:
        /* .word */
        pokewd((UWORD)(regat << 9) | 0x303c);
        pokewd((UWORD)val);
        break;
    case T_LONG:
    case T_QUICK:
        if (l->lflags & ELF_NARROW) {   /* a later index: its low word */
            pokewd((UWORD)(regat << 9) | 0x303c);
            pokewd((UWORD)val);
            break;
        }
        /* fall through */
    case T_FLOAT:
        /* .long */
        pokewd((UWORD)(regat << 9) | 0x203c);
        pokel(val);
        break;
    default:
        mismatcherr();
    }
    l->start = at;
    l->end = pc;
}

/* Fixed (#1179): the last constant built is a Word value (its code a
   move.l of 0..32767), for the forthstack of the build (getelement2) */
BOOL constword;

/* blitz2.s:10856 fetchnum3 - return the value (Data), or end the
   constant's parse part: its leaf (the value, the type so far tsf it was
   read under, the type it is now and its facts) built (constemit, its
   code) and released; returns the next char.  data: the asm flag dfetch
   (10854), set by fetchdata and cleared here; C passes it down the fetch
   routines. */
static ULONG fetchnum3(ULONG val, UWORD tsf, UWORD *type, BOOL data)
{
    struct exprnode *l;
    struct p5lit lit = { 0, FALSE, FALSE };
    BOOL inexact;

    if (data) {
        litpattern = FALSE;
        litdec = FALSE;
        return val;
    }
    inexact = numfloat && litinexact();
    if (litdec) {
        /* #1250: the literal's written value for its reading as a Quick
           or a 48.16 constant (a whole one only beyond the Long range),
           and whether it is exact in 16.16 from the same digits */
        unsigned fl = 0;
        int64_t m = litq48(&fl);

        if (!(fl & EXA_OVF) && (numfloat || m >= (int64_t)1 << 47)) {
            lit.q = m;
            lit.qset = TRUE;
            if (numfloat)
                inexact = (fl & EXA_INEXACT) != 0;
        }
        if (numfloat && !decrest) {
            /* its written value as digits and a decimal exponent (the
               typing pass's decimal value in a Float-class fold, change
               constant-fold-pass-values design D2.1) */
            lit.dset = TRUE;
            lit.dsig = decsig;
            lit.dexp = litexp - litdigits + decdropped;
        }
    }
    litdec = FALSE;
    l = exprtree_new(EXN_LEAF);
    l->op = ELK_CONST;
    l->value = val;
    l->aux = numval;                /* the FFP value of a literal with a point */
    l->tbefore = tsf;
    l->own = (UBYTE)*type;
    l->tafter = *type;
    if (numfloat)
        l->lflags |= ELF_POINT;
    if (litcut)
        l->lflags |= ELF_CUT;
    if (elemconst())
        l->lflags |= ELF_FOLD;
    if (l->tafter < T_BYTE || l->tafter > T_FLOAT)
        mismatcherr();
    constword = !numfloat && (l->tafter == T_LONG || l->tafter == T_QUICK) && val <= 32767;
    emitact(constemit, l, 0, 0);
    p5constleaf(l, numfloat != 0, inexact, litpattern, constint, numval, &lit);  /* the typing pass */
    if (litpattern)
        litpat = TRUE;              /* evalconst2: its #constant a pattern */
    litpattern = FALSE;
    constrec(l);
    exprtree_release(l);
    return reget();
}



/* blitz2.s:10902 fetchnum2 - no frac */
ULONG fetchnum2(ULONG num, UWORD *type, BOOL data)
{
    ULONG val;
    UWORD tsf = *type;

    numval = num;
    numfloat = 0;
    /* d0 only matters on consttype2's float paths (numfloat != 0) */
    val = consttype2(type, lastchar, data);
    return fetchnum3(val, tsf, type, data);
}

/* no asm counterpart: the size of a whole number (exprtype_constfacts) */
static UBYTE constsize(ULONG v)
{
    if ((LONG)v <= 127 && (LONG)v >= -128)
        return T_BYTE;
    if ((LONG)v <= 32767 && (LONG)v >= -32768)
        return T_WORD;
    return T_LONG;
}

/* No asm counterpart (#1250): the written value of the decimal literal
   fetched last (decvalid) as 48.16, the magnitude cut down; *flags EXA_* */
static int64_t litq48(unsigned *flags)
{
    return numfloat ? decq48(litdigits, litexp, flags) : decq48(0, 0, flags);
}

/* No asm counterpart (#1328): the whole decimal literal fetched last is
   beyond the Long range by its magnitude (2147483648 and more; its
   written value, not numval) */
static BOOL decbeyond(void)
{
    unsigned fl = 0;

    return decq48(0, 0, &fl) >= (int64_t)1 << 47 || (fl & EXA_OVF);
}

/* No asm counterpart; replaces .quick2 for a decimal literal (decvalid):
   its written value as a Quick in *q; FALSE when it is beyond the Quick
   range (a Float, which the conversion to a Quick destination saturates;
   a Data value, data, is then "Bad Data", as in the original), where a
   negated (neg) Data value may be -32768.
   Fixed (#1250): the original took the literal's FFP value (24 bits of
   mantissa) cut down to 1/65536, so a Quick literal of 128 and more could
   lose its low fraction bits or round up ("q=30000.3" was $75304D00, the
   written value cut down $75304CCC; "q=32767.9999" the FFP value 32768.0,
   which wrapped, #1070).  The value is now read from the digits. */
static BOOL quickexact(BOOL neg, BOOL data, ULONG *q)
{
    unsigned fl = 0;
    int64_t m = litq48(&fl);

    if (!(fl & EXA_OVF)
        && (m < (int64_t)32768 << 16
            || (data && neg && m == (int64_t)32768 << 16 && !(fl & EXA_INEXACT)))) {
        *q = (ULONG)m;              /* (Data.q -32768.0: $80000000, negated by fetchdata) */
        return TRUE;
    }
    return FALSE;
}

/* blitz2.s:10913 consttype2 - size the constant numval (int if numfloat == 0,
   else FFP) to *type (0 = decide).  Returns the value (asm d0); *type =
   final type.  `val` = the asm d0 on entry (normally the current char);
   no path reads it (#12), so it is not read.  data: the constant is a Data
   value (fetchdata; asm dfetch), for
   the Byte sizing (#1188).  The type is exprtype_element's (exprtype.c)
   from the constant's facts; the facts of a literal with a point are
   computed where the rule of the type so far reads them (under a Byte and
   a Quick: the whole part, the fraction), from the digits of the literal. */
static ULONG consttype2(UWORD *type, ULONG val, BOOL data)
{
    UWORD tsf = *type;
    struct exprtype_constfacts k = { 0 };
    struct exprtype_elem e;
    ULONG whole = numval, q = 0;
    BOOL neg = litneg, dec = decvalid;

    (void)val;
    decvalid = FALSE;
    litdec = dec;                   /* fetchnum3 */
    litneg = FALSE;
    litcut = FALSE;                 /* #1186 */
    datafrac = FALSE;
    constint = numval;              /* the typing pass (p5constleaf) */

    k.point = numfloat != 0;
    k.data = data;
    if (!k.point)
        k.size = constsize(numval);
    else if (tsf == T_BYTE) {
        /* Fixed (#1250): the whole part and whether the literal is whole
           from its digits, not from its FFP value ("Data.b 2.99999999"
           was 3, its FFP value 3.0; "b.b=2.00000001" the Byte 2) */
        unsigned fl = 0;
        int64_t m = litq48(&fl);
        BOOL w = !(fl & EXA_INEXACT) && !(m & 0xffff);

        k.fix = !(fl & EXA_OVF) && (m >> 16) <= 0x7fffffff;
        whole = (ULONG)(m >> 16);
        k.size = constsize(whole);
        k.whole = !data && w;
        datafrac = data && !w;
    } else if (tsf == T_QUICK) {
        k.fix = TRUE;
        k.qfit = quickexact(neg, data, &q);
    }
    e = exprtype_element(tsf, 0, &k);
    switch (e.result) {
    case 0:
        mismatcherr();
    case T_FLOAT:
        /* blitz2.s:11011 numdofloat; under a Float the whole number to
           FFP first (float_) */
        if (!k.point && data && dec && decbeyond()) {
            /* Fixed (#1328): a Data.f value written in decimal from
               2147483648 up is the Float of its written value, as
               f.f=3000000000 (Data.f 3000000000 was the Float of the Long
               -1294967296, as in the original) */
            unsigned fl = 0;

            numval = exprarith_dec_ffp(decsig, decdropped, decrest, &fl);
        } else if (!k.point)
            numval = ffpcall(SPFlt, numval, 0, NULL);   /* int to float */
        val = numval;
        break;
    case T_QUICK:
        /* .quick2, or .qint: swap d0.  Fixed (#1208): the whole number
           is the integer part of the Quick (numval << 16), its fraction
           0.  The original swapped the words, which is that only for 0
           to 32767: a negative number kept $FFFF in the half that
           became the fraction, so On (-1) was $FFFFFFFF and #c=-3 was
           $FFFDFFFF (test compiler-quick-negative-const).  A number
           outside -32768..32767 stays a Long, as in the original (.qint
           to .byte2: exprtype_element).  A literal was not affected:
           its minus sign is a neg of the positive Quick. */
        val = k.point ? q : numval << 16;
        break;
    default:
        /* Byte, Word, Long: the whole number (Fixed (#978): a constant
           from 128 to 255 becomes a positive word ($0090), here as in the
           original; compared with a byte value, which varcont
           sign-extends ($FF90), it is the sign-extended byte (binopbuild:
           ELF_SIGNEXT, constemit); every other byte context (a.b=200)
           keeps it.  Data reads the '-' of a value itself (fetchdata), so
           "Data.q -32768" sizes the integer 32768 under a Quick and leaves
           as a long; dodata takes it as the Quick -32768 (Fixed (#1074),
           tokens1.c).) */
        val = k.point ? whole : numval;
        break;
    }
    litcut = e.litcut;              /* #1186: a whole-valued literal */
    *type = e.result;
    return val;
}

/* ===================================================================
 * code generation
 * =================================================================== */

/* blitz2.s:11126 muld1 .once - lsl.l #n,D(regat) (n = 0 means 8) */
static void muld1once(UWORD n)
{
    pokewd((UWORD)(n << 9) | 0xe188 | regat);
}

/* blitz2.s:11106 muld1 - generate code for #mul.w*regat */
void muld1(UWORD mul)
{
    UWORD bits = 0, shift = 0;
    WORD bit;

    for (bit = 15; bit >= 0; bit--) { /* .shloop (dbf) */
        if (mul & (1U << bit)) {
            bits++;
            shift = bit;
        }
    }
    if (bits != 1) {
        /* .domul */
        pokewd((UWORD)(regat << 9) | 0xc0fc);
        pokewd(mul);
        return;
    }
    if (shift == 0)
        return;
    if (shift < 8) {
        muld1once(shift);
        return;
    }
    /* Fixed (#15): the original went on into a second lsl #8 after the
       first shift also for shift == 8 (x256 became x65536); the shift
       by shift - 8 is made only when it is not 0 */
    if (shift > 8)
        muld1once(shift - 8);
    muld1once(0);
}

/* blitz2.s:11280 makesize - create code for #size into d0 */
static void makesize(ULONG size)
{
    pokewd(0x203c);
    pokel(size);
}

/* blitz2.s:11269 makessize */
static void makessize(void)
{
    makesize((ULONG)stringwork);
}

/* blitz2.s:11272 makevsize - create code for amount of variables in d0 */
static void makevsize(void)
{
    ULONG size = (UWORD)(varoff - 0x8000);

    if (size == 0)
        size = 8;
    makesize(size);
}

/* blitz2.s:11288 findhilib - find highest lib# under *libnum, set *libnum to
   this bl number.  asm: ne if found (a2 = bl), eq if not. */
static BOOL findhilib(UWORD *libnum, struct blitzlib **found)
{
    UWORD best = 0;
    struct blitzlib *bl;

    for (bl = firstlib; bl; bl = bl->next) {
        UWORD n = (UWORD)bl->libnum;
        if (*libnum <= n)
            continue;
        if (best >= n)
            continue;
        best = n;
        *found = bl;
    }
    *libnum = best;
    return best != 0;
}

/* blitz2.s:11307 findlolib - find lowest lib# above *libnum, set *libnum to
   this bl number.  asm: ne if found, eq if not. */
static BOOL findlolib(UWORD *libnum, struct blitzlib **found)
{
    UWORD best = 0xffff;
    struct blitzlib *bl;

    for (bl = firstlib; bl; bl = bl->next) {
        UWORD n = (UWORD)bl->libnum;
        if (*libnum >= n)
            continue;
        if (best <= n)
            continue;
        best = n;
        *found = bl;
    }
    *libnum = best;
    return best != 0xffff;
}

/* DIFF (#1439): the main program's frame with runtime error checking, as
   `link a4,#-8` with a4 = 0 in front of the program's code would make it:
   (a4) 0, the mark of the topmost frame, 4(a4) the program's return address,
   -4(a4) the head of the list of Gosubs, -8(a4) that of the list of open
   For loops (#1440).  It is emitted inside the init
   subroutine, whose return address R is on top, and changes only a4 (the
   registers hold the start's values for later inits). */
static void rootframe(void)
{
    pokel(0x2f172f17UL);                /* move.l (a7),-(a7) three times: R */
    pokewd(0x2f17);
    pokel(0x42af0004UL);                /* clr.l 4(a7): the head of the loops */
    pokel(0x42af0008UL);                /* clr.l 8(a7): the head of the Gosubs */
    pokel(0x42af000cUL);                /* clr.l 12(a7): the saved a4 */
    pokel(0x49ef000cUL);                /* lea 12(a7),a4 */
}

/* an address in the variable area at off, or 0, as an argument on the stack */
static void pushvar(UWORD off)
{
    if (off) {
        pokewd(0x486d);                 /* pea x(a5) */
        pokewd(off);
    } else
        pokewd(0x42a7);                 /* clr.l -(a7) */
}

/* the routine tok of a library as an argument, 0: the program does not have it.  The
   headers say whether it is there: a token does not, since b2findtoke takes the first
   library with the token's range */
static void pushtoke(BOOL there, UWORD tok)
{
    ULONG at;

    if (there) {
        at = tokecode(tok, 0);
        pokewd(0x4879);                 /* pea routine */
        addoff();
        pokel(at);
    } else
        pokewd(0x42a7);                 /* clr.l -(a7) */
}

/* no asm counterpart (changes seterr-scope, defer-block-heads): the longs the init of
   seterrlib takes on the stack, from the last one on (libs/seterrlib, its header): setcut of
   a debuglib of the program that has it; the sizes in a Defer block and the blocks at the start
   of the variable area (dblkvars); the stack pointer of the main program: under the
   arguments lies the return address of this init subroutine (rootframe); runerrlib's
   ctrlcend, where a program with a Defer can be ended by Ctrl-C (fixjsrs, #1477); the jump
   table of a memlib that has release (its library variable, #1471); the address of
   the string base (the library variable of strings1lib, whose init has run: makeinits
   goes down, #1470); sethook of an errtraplib that has it; the flags.  All libraries of
   the program are known here; memlib is only looked at, so this neither links it
   nor gives a procedure a local list.  Returns their bytes */
static UWORD seterrargs(void)
{
    const struct blitzlib *bl;
    UWORD flags = chklayout ? 1 : 0;

    if (chklayout && !makeexec)
        flags |= 2;
    if (intsused)
        flags |= 4;
    bl = findlibnoerr(debuglib);
    pushtoke(bl && (bl->flags & (LIBF_USED | LIBF_RECOVER)) == (LIBF_USED | LIBF_RECOVER), setcut);
    pokewd(0x2f3c);                     /* move.l #end<<16|handler,-(a7) */
    pokewd(dblkend());
    pokewd(dblkhandler());
    pokewd(0x2f3c);                     /* move.l #main<<16|store,-(a7) */
    pokewd(4 * errscope.given.places);
    pokewd(4 * errscope.given.storeplaces);
    pushvar(dblkstore());
    pushvar(dblkmain());
    pokel(0x486f0018UL);                /* pea 24(a7): behind these five and the return address */
    bl = findlibnoerr(runerrlib);
    pushtoke(errscope_defers() && bl && (bl->flags & LIBF_USED) && bl->lasttoken > ctrlcend, ctrlcend);
    bl = findlibnoerr(65530);
    if (bl && (bl->flags & (LIBF_USED | LIBF_RECOVER)) == (LIBF_USED | LIBF_RECOVER)) {
        pokewd(0x2f2d);                 /* move.l x(a5),-(a7) */
        pokewd((UWORD)bl->varoff);
    } else
        pokewd(0x42a7);                 /* clr.l -(a7) */
    bl = findlibnoerr(65235);
    pushvar(bl && (bl->flags & LIBF_USED) ? (UWORD)bl->varoff : 0);
    bl = findlibnoerr(errtraplib);
    pushtoke(bl && (bl->flags & LIBF_RECOVER), sethook);
    pokel(0x48780000UL | flags);        /* pea n.w */
    return 44;
}

/* blitz2.s:11140 makeinits - make any initialing jsr's */
void makeinits(void)
{
    ULONG start = pc;
    BOOL frame = chklayout;             /* the root frame is still to come */
    UWORD libnum = 0xffff, n, args = 0;
    struct blitzlib *bl = NULL;

    while (findhilib(&libnum, &bl)) {
        if (!(bl->flags & LIBF_USED))
            continue;
        if (bl->initsub == 0)
            continue;
        n = (UWORD)bl->libnum;
        /* behind varslib's init, the highest: the others find the frame */
        if (frame && n != allocvars) {
            rootframe();
            frame = FALSE;
        }
        if (n == allocvars) {
            makevsize();
        } else if (n == debuglib) {
            /* pass flag in d0 : non zero=auto run */
            pokewd((b2opts.autorun & B2OPT_ON) ? 0x70ff : 0x7000);
        } else if (n == 65235) {
            makessize();
        } else if (n == 65035) {
            /* .isexit */
            pokewd(0x203c);
            addoff();
            pokel(endop);
        } else if (n == 64535) {
            pokewd(0x203c);
            addoff();
            pokel(data2at);
        } else if (n == dhandlerlib) {
            /* the BPTR itself: the module is loaded before the compile */
            pokewd(0x203c);         /* move.l #x,d0 (?) */
            if (hostdbug)           /* fixed (#1433): for a module loaded later */
                dbugat = (BPTR *)pc;
            pokel(hostdbug ? (ULONG)*hostdbug : 0);     /* dseg */
        } else if (n == seterrlib) {
            args = seterrargs();
        }
        /* .more */
        lasta6 = -1;
        makelibsub(bl, bl->initsub);
        if (n == seterrlib)
            pokel(0x4fef0000UL | args); /* lea args(a7),a7 */
        if ((UWORD)bl->libnum == allocvars && intdata1) {
            pokewd(putidata1[0]);
            addoff();
            pokel(intdata1);
        }
        /* .notvar2 */
        if (bl->varkind == 0)
            continue;
        pokewd(bl->varkind < 0 ? 0x3b40 : 0x2b40); /* move.w/.l d0,x(a5) */
        pokewd((UWORD)bl->varoff);
        if ((UWORD)bl->libnum != 65530)
            continue;
        if (numstatic) {
            datastart(staticdata, (UWORD)numstatic);
            tokejsr2(alstat);
        }
        /* .nostats */
        if (maxsused) {
            datastart(maxsat, (UWORD)maxsused);
            tokejsr2(setmaxs);
        }
    }
    /* .done: misc inits */
    if (pc == start) {
        noinits = (noinits & 0xffff0000) | 8;       /* move #8,noinits+2 */
        return;
    }
    /* .yi */
    noinits &= 0xffff0000;                          /* clr noinits+2 */
    if (!nomemleft) {
        W_(pcat) = 0x4eb9;                          /* jsr start.l */
        L_(pcat + 2) = start;
        addoff2(2);
    }
    pokewd(0x4e75);                                 /* rts */
}

/* blitz2.s:11263-11267 prepd1 / putidata1 / prepint */
UWORD prepd1[] = {
    0x222D, 0x0000,                    /* +0   prepd1 move.l 0(a5),d1 */
    0x23CD, 0x0000, 0x0000,            /* +4   putidata1 move.l a5,0 */
    0x247C, 0x0000, 0x0000,            /* +10  prepint move.l #0,a2 */
};

/* blitz2.s:11327 makefinits - create jsr's to FINIT routines from libs.
   also calculate the REGAT variables for inits! */
void makefinits(void)
{
    UWORD libnum = 0, n, size, sh;
    struct blitzlib *bl = NULL;
    UBYTE *e, *regs;
    ULONG loop;

    varoff = (varoff + 1) & ~1;
    while (findlolib(&libnum, &bl)) {
        if (!(bl->flags & LIBF_USED))
            continue;
        /* .skipvar */
        e = LIBMAX_E(bl);
        if (W_(e - 2)) {
            /* A max lib, possible multiple frees! */
            regs = (UBYTE *)bl + 6 + L_(e - 10);
            /* .plop: skip the reg pairs, 0 terminated */
            for (;;) {
                UWORD w = W_(regs);
                regs += 2;
                if (w == 0)
                    break;
                regs += 2;
            }
            if (L_(regs + 4)) {
                /* Something to Do! */
                pokewd(freemax[0]);                 /* move.w #x,-(a7) */
                pokewd(W_(e - 4));                  /* x (max) */
                pokel(((ULONG)free_[0] << 16) | W_(e - 6)); /* move.l x(a5),a3 */
                loop = pc;
                sh = W_(e - 2) & 63;                /* lsl d2,d1 (mod 64) */
                size = sh < 16 ? (UWORD)(1 << sh) : 0;
                makelibsub(bl, L_(e - 10));
                pokewd(freemax3[0]);                /* lea x(a3),a3 */
                pokewd(size);
                pokel(tl(freemax2));                /* subq #1,(a7) / bne.w */
                pokewd((UWORD)(loop - pc));
                pokewd(freemax4[0]);                /* addq #2,a7 */
            }
        }
        /* .nomax */
        if (bl->finitsub == 0)
            continue;
        /* check special cases! */
        n = (UWORD)bl->libnum;
        if (n == allocvars)
            makevsize();
        else if (n == 65235)
            makessize();
        /* .more */
        lasta6 = -1;
        makelibsub(bl, bl->finitsub);
    }
}

/* blitz2.s:11407-11414 freemax templates */
UWORD freemax[] = {
    0x3F3C, 0x0000,                    /* +0   freemax move #0,-(a7) */
    0x5357,                            /* +4   freemax2 subq #1,(a7) */
    0x6600, 0xFFFC,                    /* +6   bne freemax2 */
    0x544F,                            /* +10  freemax4 addq #2,a7 */
    0x47EB, 0x0000,                    /* +12  freemax3 lea 0(a3),a3 */
};

/* blitz2.s:11416 chkstak */
void chkstak(void)
{
    if (DEBUGGA_B && !makeexec)
        tokejsr(stchk);
}

/* blitz2.s:11427 tokejsr2 (.skip) */
struct blitzlib *tokejsr2(UWORD token)
{
    /* (stchk skipping for executables commented out in the asm) */
    lasta6 = -1;
    return tokejsr(token);
}

/* blitz2.s:11434 tokejsr - make a jsr (or simple reg get) from d1 */
struct blitzlib *tokejsr(UWORD token)
{
    struct blitzlib *bl;
    UBYTE *sub = b2findtoke(token, &bl);

    return makelibsub(bl, (ULONG)(sub - (UBYTE *)bl));
}

/* blitz2.s:11464 libisat - lib of the call being generated.  DIFF: not a
   global any more; makelibsub/userjsr/cutejsr pass it down to doajsr2 as
   the parameter `bl` (the asm pushed and restored the global around
   every nested call, so the value seen is the same). */

static void makelsub3(struct blitzlib *bl, UBYTE *sub);

/* blitz2.s:11444 userjsr - a2 = lib base, a1 = start of #parameters */
struct blitzlib *userjsr(struct blitzlib *bl, UBYTE *params)
{
    UBYTE *sub;

    sub = params + 2 + (W_(params) & 255);
    sub = (UBYTE *)(((ULONG)sub + 1) & ~1UL);
    /* makelsub2 */
    makelsub3(bl, sub);
    return bl;
}

/* blitz2.s:11459 cutejsr */
struct blitzlib *cutejsr(struct blitzlib *bl, UBYTE *sub)
{
    makelsub3(bl, sub);             /* makelsub2 */
    return bl;
}

/* blitz2.s:11466 makelibsub - lib in a2, sub offset in d1.
   blitz2.s:11471 makelsub2 (pops the caller-pushed libisat) is the
   save/restore around makelsub3 here and in userjsr/cutejsr. */
struct blitzlib *makelibsub(struct blitzlib *bl, ULONG off)
{
    makelsub3(bl, (UBYTE *)bl + 6 + off);
    return bl;
}

static UBYTE *fetchregs(UBYTE *p);
static void doajsrrout(struct blitzlib *bl, ULONG off);
static void doajsr(struct blitzlib *bl, ULONG off);
static void makebtst(UWORD tok);

/* no asm counterpart; the test of toreg's start: whether the mode the
   register entry *regspec is for (bit 15 Blitz mode, bit 14 Amiga mode,
   cleared here) is on, so that the register is loaded */
static BOOL regspecon(UWORD *regspec)
{
    if (*regspec < 0xff00) {
        if (*regspec & 0x8000) {
            *regspec &= ~0x8000;
            return blitzmode < 0;
        }
        if (*regspec & 0x4000) {
            *regspec &= ~0x4000;
            return blitzmode >= 0;
        }
    }
    return TRUE;
}

/* no asm counterpart (#1443): whether the register list of a call
   (fetchregs) loads a4 */
static BOOL loadsa4(const UBYTE *p)
{
    UWORD regspec;

    for (; W_(p); p += 4) {
        regspec = W_(p + 2);
        if (regspecon(&regspec) && (regspec >> 8) == 0x14)
            return TRUE;
    }
    return FALSE;
}

static void makelsub4(struct blitzlib *bl, UBYTE *sub);

/* blitz2.s:11474 makelsub3.  Fixed (#1443, intended deviation): a register
   list that loads a4 (windowslib's Window with BitMap#).  The original
   does not save a4: after the call it holds the parameter instead of the
   base of the local variables.  For such a call: move.l a4,-(a7) before
   the registers are loaded, move.l (a7)+,a4 (d0 and the flags stay) behind
   the routine and its error checks; a2, above the parameters on the stack,
   is set before (libjsrcode).  No library loads a4 and pushes a parameter
   ($FF, makeregop) in one list, so a4 is on top again after the call.
   Every other call is compiled as before. */
static void makelsub3(struct blitzlib *bl, UBYTE *sub)
{
    BOOL a4 = loadsa4(sub);

    if (a4)
        pokewd(0x2f0c);             /* move.l a4,-(a7) */
    makelsub4(bl, sub);
    if (a4)
        pokewd(0x285f);             /* move.l (a7)+,a4 */
}

/* blitz2.s:11474 makelsub3, the registers and the routine */
static void makelsub4(struct blitzlib *bl, UBYTE *sub)
{
    ULONG before, rout, after;

    sub = fetchregs(sub);
    if (DEBUGGA_B) {
        if ((L_(sub) | L_(sub + 8)) & ~1UL) {
            before = L_(sub);       /* error check before the routine */
            sub += 4;
            if (before & 1) {
                if (blitzmode >= 0)
                    blitzerr();
                if (DEBUGGA_B)
                    makebtst(inblitz);
                before &= ~1UL;     /* .skiptt2 */
            }
            /* .skiptt */
            doajsr(bl, before);
            rout = L_(sub);
            sub += 4;
            doajsrrout(bl, rout);
            after = L_(sub);        /* error check after the routine */
            doajsr(bl, after);
            return;                 /* .more */
        }
    }
    /* .norerr */
    if (B_(sub + 3) & 1) {
        /* Here, the routine can only run in Blitz Mode */
        if (blitzmode >= 0)
            blitzerr();
    }
    /* .penis */
    doajsrrout(bl, L_(sub + 4));
}

/* blitz2.s:11518 doajsrrout - Here, we suss out bit 0 to see if this can
   only happen in Amiga mode. */
static void doajsrrout(struct blitzlib *bl, ULONG off)
{
    if (off & 1) {
        if (blitzmode < 0)
            amigaerr();
        if (DEBUGGA_B)
            makebtst(inamiga);
        off &= ~1UL;                /* .doajsr2 */
    }
    doajsr(bl, off);
}

static void doajsr2(struct blitzlib *bl, ULONG off);

/* blitz2.s:11535 doajsr - asm: Z flag from the caller's tst.l/move.l d1 */
static void doajsr(struct blitzlib *bl, ULONG off)
{
    if (off)
        doajsr2(bl, off);
}

/* blitz2.s:11635 inline - inline code length (asm name: inline).  Kept
   global on purpose: a nested makebtst (below) recurses into doajsr2 and
   clears it, as in the original (a local would change the generated
   code in debug mode). */
static UWORD inline_;

/* blitz2.s:11541 doajsr2 - d1 is an offset from start of lib (libisat) */
static void doajsr2(struct blitzlib *bl, ULONG off)
{
    UWORD w;

    if (cfetchmode) {
        /* constant evaluation: jsr straight into the lib in memory */
        pokewd(0x4eb9);
        pokel(libcodeaddr(bl, off));
        return;
    }
    /* .nfetch: the asm's a0 is the code at off (libread) */
    inline_ = 0;
    for (;;) {                      /* .cute */
        w = libcodew(bl, off);
        if ((w >> 8) != 0xa0)
            break;                  /* .ugly */
        if ((w & 0xff) != 1) {
            /* .iszero: here, code can be made inline. */
            inline_ = libcodew(bl, off + 2);
            off += 4;
            continue;
        }
        /* .isone: here, a blitzmode variation is available.
           Original: makebtst recurses into doajsr2, which clears the
           global inline length of this call (at worst jsr instead of inline). */
        if (blitzmode < 0) {
            if (DEBUGGA_B)
                makebtst(inblitz);
            /* .nobrerr */
            off = libcodel(bl, off + 2);
        } else {
            /* .inamiga */
            if (DEBUGGA_B)
                makebtst(inamiga);
            /* .noarerr */
            off += 6;
        }
    }
    /* .ugly */
    if (inline_) {
        /* here, we copy the inline code: pokecode2 from off to off +
           inline_ (at least one word) */
        LONG end = (LONG)off + (WORD)inline_;
        do {
            pokewd(libcodew(bl, off));
            off += 2;
        } while ((LONG)off < end);
        return;
    }
    /* .notin; DIFF (change compilerlib-routine-linking): the address
       from libunitaddr, which places the unit of a library with a unit
       table at its first call */
    pokewd(0x4eb9);
    addoff();
    pokel(libunitaddr(bl, off));
}

/* blitz2.s:11608 makebtst - emit tst.w blitzflag(a5) + jsr check tok */
static void makebtst(UWORD tok)
{
    pokewd(tstmode[0]);
    pokewd((UWORD)getbbase());
    tokejsr(tok);
}

/* blitz2.s:11619 getbbase - this return returns varoff for blitzmode flag
   in d1; it will create blitzoff if necessary */
WORD getbbase(void)
{
    if (blitzoff == -1) {
        strletflush();                  /* the libraries before it (eval.h) */
        varoff = (varoff + 1) & ~1;
        blitzoff = varoff;
        varoff += 2;
    }
    return blitzoff;
}

/* The library uses of a call (no asm counterpart): what makelsub3 uses
   of libraries and of the variables (the libraries its register list
   loads, the blitz mode flag and the error check routines of the runtime
   error checking), and the errors it raises (blitzerr, amigaerr), in its
   order, without code.  An expression is built before its code is
   written (exprtree.h); its calls use their libraries while it is built,
   at the moment the code that calls them is read, as the original did:
   in the same order with the variables, which share their offsets
   (varoff). */

static void jsruse3(struct blitzlib *bl, UBYTE *sub);

/* no asm counterpart; makebtst's uses: the blitz mode flag, the check
   routine */
static void btstuse(UWORD tok)
{
    getbbase();
    tokuse(tok);
}

/* no asm counterpart; doajsr2's uses: a blitz mode variation's check */
static void ajsruse(struct blitzlib *bl, ULONG off)
{
    UWORD w;

    if (!off || cfetchmode)
        return;
    for (;;) {
        w = libcodew(bl, off);
        if ((w >> 8) != 0xa0)
            return;
        if ((w & 0xff) != 1) {
            off += 4;
            continue;
        }
        if (blitzmode < 0) {
            if (DEBUGGA_B)
                btstuse(inblitz);
            off = libcodel(bl, off + 2);
        } else {
            if (DEBUGGA_B)
                btstuse(inamiga);
            off += 6;
        }
    }
}

/* no asm counterpart; doajsrrout's uses and error */
static void ajsrroutuse(struct blitzlib *bl, ULONG off)
{
    if (off & 1) {
        if (blitzmode < 0)
            amigaerr();
        if (DEBUGGA_B)
            btstuse(inamiga);
        off &= ~1UL;
    }
    ajsruse(bl, off);
}

/* no asm counterpart; makelsub3's uses and errors: fetchregs (toreg: the
   library of each register, not those the blitz or amiga mode skips;
   maxerr for a maximum item checked), then the routines */
static void jsruse3(struct blitzlib *bl, UBYTE *sub)
{
    UWORD libnum, regspec;
    ULONG before;

    for (;;) {
        libnum = W_(sub);
        sub += 2;
        if (libnum == 0)
            break;
        regspec = W_(sub);
        sub += 2;
        if (!regspecon(&regspec))
            continue;
        uselib(libnum);
        if ((UBYTE)regspec != 0 && (UBYTE)regspec != 3 && (UBYTE)regspec != 4
            && (BYTE)regspec < 0 && DEBUGGA_B)
            tokuse(maxerr);
    }
    if (DEBUGGA_B && ((L_(sub) | L_(sub + 8)) & ~1UL)) {
        before = L_(sub);
        sub += 4;
        if (before & 1) {
            if (blitzmode >= 0)
                blitzerr();
            btstuse(inblitz);
            before &= ~1UL;
        }
        ajsruse(bl, before);
        ajsrroutuse(bl, L_(sub));
        ajsruse(bl, L_(sub + 4));
        return;
    }
    if ((B_(sub + 3) & 1) && blitzmode >= 0)
        blitzerr();
    ajsrroutuse(bl, L_(sub + 4));
}

void tokuse(UWORD token)
{
    struct blitzlib *bl;
    UBYTE *sub = b2findtoke(token, &bl);

    jsruse3(bl, sub + 6);
}

void userjsruse(struct blitzlib *bl, UBYTE *params)
{
    UBYTE *sub = params + 2 + (W_(params) & 255);

    jsruse3(bl, (UBYTE *)(((ULONG)sub + 1) & ~1UL));
}

/* blitz2.s:11633 tstmode */
UWORD tstmode[] = {
    0x4A6D, 0x0000,                    /* +0   tstmode tst 0(a5) */
};

WORD blitzoff = -1;                 /* 11636 */
WORD blitzmode;                     /* 11637 +=amiga, -=blitz */

static void toreg(UWORD libnum, UWORD regspec);

/* blitz2.s:11639 fetchregs - (libnum.w, regspec.w) pairs, 0 terminated;
   returns the pointer past the terminator */
static UBYTE *fetchregs(UBYTE *p)
{
    UWORD libnum, regspec;

    for (;;) {
        libnum = W_(p);
        p += 2;
        if (libnum == 0)
            return p;
        regspec = W_(p);
        p += 2;
        toreg(libnum, regspec);
    }
}

/* blitz2.s:11803 .theretest - tst.l 0(a5) / bne.w .ttskip / moveq #1,d0 /
   trap #0 */
static UWORD theretest[] = {
    0x4AAD, 0x0000, 0x6600, 0x0006, 0x7001, 0x4E40
};

static UWORD makeregop(UWORD reg);

/* blitz2.s:11680 toreg .sendmd - move.w #(maxinfo word + add),reg */
static void sendmd(struct blitzlib *bl, UWORD regspec, LONG off, UWORD add)
{
    UWORD reg = regspec >> 8;
    UWORD op = 0x303c;              /* move.w #x,dn */

    if (reg & 0x80) {
        op = 0x307c;                /* move.w #x,an */
        /* original: bit 7 means An here, bit 4 in makeregop - so this
           a6 test can never be true (no library needs it). */
        if (reg == 0x16)
            lasta6 = -1;
    }
    /* .skipad */
    op |= (reg & 7) << 9;
    pokewd(op);
    pokewd(W_((UBYTE *)bl + bl->maxinfo + off) + add);
}

/* blitz2.s:11647 toreg - libnum=lib num, regspec.b=reg num */
static void toreg(UWORD libnum, UWORD regspec)
{
    struct blitzlib *bl;
    UBYTE *e;
    UWORD reg, maxoff, dn, op;
    WORD sh;

    if (!regspecon(&regspec))       /* not for the mode that is on */
        return;
    /* .yeah */
    bl = uselib(libnum);
    reg = regspec >> 8;
    switch ((UBYTE)regspec) {
    case 0:
        goto norm;
    case 4:
        sendmd(bl, regspec, -6, 4);
        return;
    case 3:
        /* O.K., we are going to send the current maximum settings. */
        sendmd(bl, regspec, -4, 0);
        return;
    }

    /* .notnmax */
    if (reg == 0x16)
        lasta6 = -1;
    /* .isnta6 */
    maxoff = (UWORD)LIBMAX_VAROFF(bl);
    pokewd(makeregop(reg));
    if ((BYTE)regspec < 0) {
        /* <0 - the rest is a register spec.
           this reg is used to calc a max item (must be dn) */
        pokewd(maxoff);             /* move.l x(a5),dn */
        e = LIBMAX_E(bl);
        dn = regspec & 7;
        if (DEBUGGA_B) {
            pokewd((UWORD)(dn << 9) | 0xb07c);      /* cmp #x,dn */
            pokewd(W_(e - 4));
            pokel(tl(maxchk));                      /* bcs */
            tokejsr(maxerr);
        }
        /* .norerr */
        sh = (WORD)W_(e - 2);       /* shift amount */
        if (objlong(e)) {
            /* Fixed (#939): a long offset (see objlong, tokens1.c) */
            objlongcode(dn, (UWORD)sh);
            op = (dn & 7) | maxdo[0] | 0x100;
            op |= (regspec << 1) & 0xe00;
            pokewd(op);             /* adda.l dn,an */
            return;
        }
        while ((UWORD)sh >= 9) {    /* .shloop */
            pokewd(dn | lsldn[0]);  /* lsl.w #8,dn (count field 0) */
            sh -= 8;
        }
        /* .simp */
        if (sh)
            pokewd(dn | (UWORD)((sh & 7) << 9) | lsldn[0]);
        /* .simp2: Shifts are done, add'em to the opcode. */
        op = (dn & 7) | maxdo[0];
        op |= (regspec << 1) & 0xe00;
        pokewd(op);                 /* adda.w dn,an */
        return;
    }
    /* .skippy1 */
    if ((UBYTE)regspec != 1) {
        /* select used of a max block */
        maxoff += 4;
        if (DEBUGGA_B) {
            pokewd(maxoff);
            pokel(((ULONG)theretest[0] << 16) | maxoff);
            pokel(tl(&theretest[2]));
            pokel(tl(&theretest[4]));
            return;
        }
    }
    /* .skippy: select base of a max block */
    pokewd(maxoff);
    return;

norm:
    if ((UBYTE)reg == 0x16) {
        if ((UWORD)bl->varoff == (UWORD)lasta6)
            return;                 /* .sk */
        lasta6 = bl->varoff;
    }
    /* .nota6 */
    op = makeregop(reg);
    if (bl->varkind < 0) {
        if (op == stackop[0])
            stackuse -= 2;
        op |= 0x1000;               /* .notst: move.w */
    }
    /* .long */
    pokewd(op);
    pokewd((UWORD)bl->varoff);
}

/* blitz2.s:11829-11839 lsldn / maxchk / maxdo / stackopuse / stackop */
UWORD lsldn[] = {
    0xE148,                            /* +0   lsldn lsl #8,d0 */
    0x6500, 0x0008,                    /* +2   maxchk bcs .ok */
    0x4EB9, 0x0000, 0x0000,            /* +6   jsr 0 */
    0xD0C0,                            /* +12  maxdo add d0,a0 */
    0x0000,                            /* +14  stackopuse dc 0 */
    0x2F2D, 0x0000,                    /* +16  stackop move.l 0(a5),-(a7) */
};

/* blitz2.s:11841 makeregop - make move x(a5),dn/an based on d2 */
static UWORD makeregop(UWORD reg)
{
    UWORD t;

    if ((UBYTE)reg == 0xff) {
        stackuse += 4;
        return stackop[0];
    }
    /* .notst */
    t = (reg & 0x10) ? regtransa[0] : regtransd[0];
    return (UWORD)((reg & 7) << 9) | t;
}

/* blitz2.s:11861 ifchar - return eq=1 if <,=,> */
BOOL ifchar(UWORD *c)
{
    if (*c < 60 || *c > 62)
        return FALSE;
    *c -= 60;
    return TRUE;
}

/* ===================================================================
 * constant evaluation
 * =================================================================== */

/* blitz2.s:11871 evalconst */
ULONG evalconst(UWORD *c)
{
    bakup();
    return evalconst2(c);
}

/* blitz2.s:11880 evalconst2 - evaluate a constant at a5...  get long
   into d3 */
ULONG evalconst2(UWORD *c)
{
    UWORD s_regat = regat;
    ULONG s_pc, s_libat;
    WORD s_nomemleft, s_lasta6, s_cfetchmode;
    UWORD ch;
    struct exprunit outer;
    BOOL s_litpat = litpat;

    exprsuspend(&outer);
    litpat = FALSE;
    regat = 0;
    s_pc = pc;
    s_libat = libat;
    s_nomemleft = nomemleft;
    s_lasta6 = lasta6;
    s_cfetchmode = cfetchmode;
    if (s_cfetchmode == 0)
        oldlibat = libat;
    /* no code is written (the
       original wrote it into the constant buffer and ran it) */
    nomemleft = 0;
    lasta6 = -1;
    cfetchmode = -1;

    constknown = FALSE;
    arreval();
    /* a pattern when at least one $ or % number or pattern #constant took
       part (the user's decision of 2026-12-10, round first-release, Q20
       of decimal-constant-intent;
       before: only of patterns, Q14 of 2026-11-29) */
    evalconstpat = litpat;
    litpat = s_litpat || litpat;

    /* the value the typing pass
       folded (evalunit refuses one it does not know); no code is written
       or run */
    numval = constvalue;
    constknown = FALSE;

    cfetchmode = s_cfetchmode;
    lasta6 = s_lasta6;
    nomemleft = s_nomemleft;
    libat = s_libat;
    pc = s_pc;
    condcmppc = 0;                  /* a comparison of the constant ran elsewhere */
    regat = s_regat;
    exprresume(&outer);
    ch = reget();
    if (c)
        *c = ch;
    return numval;
}

/* blitz2.s:11881 evalconst3 (same address as evalconst2) */
ULONG evalconst3(UWORD *c)
{
    return evalconst2(c);
}

ULONG oldlibat;                     /* 11934 */

/* ===================================================================
 * includes
 * =================================================================== */

/* Fixed (#17): what may follow the closing quote of a quoted IncDir path
   or include name - the line end or a comment, and with colon a ':' or
   Else that ends the statement (doline goes on with it, lastchar).
   Anything else is a syntax error.  blitz2.s copies the rest of the line, also
   after ':', into the path or name. */
static void quoteend(BOOL colon)
{
    UWORD c = getchar3();

    if (c == 0 || (colon && eos(c)))   /* ':' or Else end the statement */
        return;
    syntaxerr();
}

/* blitz2.s:11936 doincdir */
void doincdir(UWORD c)
{
    char *dst = incdir;
    BOOL quoted = c == '"';

    for (;;) {
        if (c != '"') {
            /* Fixed (#16): a path that does not fit into incdir (95
               characters and the 0) is refused; blitz2.s writes on into
               the data behind it */
            if (c && dst == incdir + sizeof incdir - 1)
                pathlongerr();
            *dst++ = (char)c;
            if (c == 0)
                return;
            if (c & 0x8000)
                syntaxerr();
        } else if (quoted && !quoteflag) {
            *dst = 0;               /* Fixed (#17): the closing quote */
            quoteend(TRUE);
            return;
        }
        c = getchar3();             /* .skip */
    }
}

/* blitz2.s:11947 makeiname - create include name */
WORD makeiname(BOOL colon)
{
    UBYTE *dst = namebuff;
    char *src = incdir;
    WORD len = -1;
    WORD dirlen;
    BOOL device = FALSE;
    BOOL first = TRUE;
    BOOL quoted = FALSE;
    UWORD c;

    /* Fixed (#325): blitz2.s copies incdir and the name without a limit,
       beyond 127 characters past namebuff (into namebuff2, then what
       follows).  Here the copy stops at the end of namebuff2 (incdir has
       at most 95 characters, #16), and a name that is longer than 127
       characters without the incdir a device drops (#341) is "Path too
       Long".  Fixed (#17): a quoted name ends at its closing quote
       (quoteend); an unquoted one is the rest of the line, as in
       blitz2.s. */
    do {
        len++;
    } while ((*dst++ = (UBYTE)*src++) != 0);
    dst--;
    dirlen = len;
    bakup();
    for (;; first = FALSE) {
        c = getchar3();
        if (c & 0x8000)
            syntaxerr();
        if ((UBYTE)c == '"') {
            if (first)
                quoted = TRUE;
            else if (quoted && !quoteflag) {
                *dst = 0;
                quoteend(colon);
                break;
            }
            continue;
        }
        if ((UBYTE)c && dst == namebuff + sizeof namebuff - 1)
            pathlongerr();
        *dst++ = (UBYTE)c;
        if ((UBYTE)c == 0)
            break;
        if ((UBYTE)c == ':')
            device = TRUE;
        len++;
    }
    /* Fixed (#341): a name with a device or assign (':') is used as it
       is - blitz2.s puts incdir in front of every name */
    if (device && dirlen) {
        memmove(namebuff, namebuff + dirlen, (size_t)(len - dirlen) + 1);
        len -= dirlen;
    }
    if (len > 127)
        pathlongerr();              /* Fixed (#325) */
    if (len == 0)
        syntaxerr();
    return len;
}

/* blitz2.s:12014 imakeend - remember the start of the following line */
static void imakeend(struct include *inc, UBYTE *line)
{
    UBYTE *p = line;

    while (*p++)
        ;
    inc->ptr = p;
    srcptr = line;
    host_incline(inc);
}

/* blitz2.s:12020 closeinc - close the current include; returns TRUE if
   there are more includes (asm: bne readinc) */
static BOOL closeinc(struct include *inc)
{
    host_incdone(inc);
    Close(inc->fh);
    FreeMem(inc->buf, INCLEN);
    firstinc = inc->next;
    FreeMem(inc, inc->len);
    return --numincs != 0;
}

/* blitz2.s:11972 readinc - do include next line.  a5=position in buffer */
BOOL readinc(void)
{
    struct include *inc;
    UBYTE *line, *end, *p, *src, *dst;
    LONG got;

    for (;;) {
        inc = firstinc;
        line = inc->ptr;
        end = inc->buf + (WORD)inc->nbuf;   /* end of buffer! */
        for (p = line; p < end; ) {
            if (*p++ == 0) {
                imakeend(inc, line);
                return TRUE;
            }
        }
        /* blitz2.s:11988 readpend - o.k., no 0's past where we're at! */
        dst = inc->buf;
        for (src = line; src < end; )
            *dst++ = *src++;
        inc->nbuf = (UWORD)(dst - inc->buf); /* chars in there */
        if (!host_incread(inc, dst, (LONG)(UWORD)((INCLEN - 1) - inc->nbuf), &got))
            got = Read(inc->fh, dst, (LONG)(UWORD)((INCLEN - 1) - inc->nbuf));
        if (got < 0)
            readerr();
        inc->nbuf += (UWORD)got;
        if (inc->nbuf == 0) {
            if (closeinc(inc))
                continue;           /* bne readinc */
            return FALSE;           /* asm: Z=1 */
        }
        line = inc->buf;
        line[inc->nbuf] = 0;
        imakeend(inc, line);
        return TRUE;
    }
}

/* blitz2.s:12037 freexincs */
void freexincs(void)
{
    struct xinclude *cur = firstxinc, *node;

    firstxinc = NULL;
    while (cur) {
        node = cur;
        cur = cur->next;
        FreeMem(node, node->len);
    }
}

/* blitz2.s:12050 freeincs */
void freeincs(void)
{
    struct include *cur = firstinc, *node;

    firstinc = NULL;
    while (cur) {
        host_incdone(cur);
        if (cur->fh)
            Close(cur->fh);
        /* .noclose */
        if (cur->buf)
            FreeMem(cur->buf, INCLEN);
        /* .skip */
        node = cur;
        cur = cur->next;
        FreeMem(node, node->len);
    }
}

/* ===================================================================
 * Data
 * =================================================================== */

/* blitz2.s:12074 pokedata2l - poke a long into data2! */
void pokedata2l(ULONG l)
{
    pokedata2((UWORD)(l >> 16));
    pokedata2((UWORD)l);
}

/* blitz2.s:12081 pokedata2 - poke a word into data2 (data staements) */
void pokedata2(UWORD w)
{
    if (data2 < allat)
        W_(data2) = w;
    else
        nomemleft = -1;             /* .over */
    data2 += 2;
}

/* blitz2.s:12094 pokedata2b */
void pokedata2b(UBYTE b)
{
    if (data2 < allat)
        B_(data2) = b;
    else
        nomemleft = -1;             /* .over */
    data2 += 1;
}

/* ===================================================================
 * CNIF / CSIF
 * =================================================================== */

/* blitz2.s:12104 getsp - get a string parameter for conditional stuff
   into a0 (getsp2 = loop entry) */
void getsp(UWORD c, UBYTE *buf)
{
    if (c != '"')
        syntaxerr();
    for (;;) {
        c = getchar3();
        if ((UBYTE)c == '"')
            break;
        if (c == 0)
            syntaxerr();
        *buf++ = (UBYTE)c;
    }
    *buf = 0;
}

/* blitz2.s:12118 numcom - tst.l d3 */
int numcom(ULONG value)
{
    if ((LONG)value < 0)
        return -1;
    return value != 0;
}

/* blitz2.s:12121 strcom - compare strings. set flags accordingly */
int strcom(void)
{
    BYTE *s1 = (BYTE *)namebuff, *s2 = (BYTE *)namebuff2;
    BYTE ch;

    for (;;) {
        ch = *s1++;
        if (ch == 0)
            break;
        if (ch != *s2)              /* cmp.b: signed byte compare */
            return ch < *s2 ? -1 : 1;
        s2++;
    }
    /* .short */
    if (*s2 == 0)
        return 0;
    /* .lt: cmp #1,d0 with d0.b = 0 -> "less".  DIFF: the asm compared the
       whole word, whose high byte was left over from earlier code. */
    return -1;
}
