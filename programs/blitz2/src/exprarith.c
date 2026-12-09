/*
 * exprarith.c - the arithmetic of the formats blitz2 computes in (exprarith.h).
 * No asm counterpart: the computations of the routines the compiled code
 * calls, in C for the compiler's constant folding and as the oracle of the
 * emulator tests; where each one is from: libs/acidlibs/ldivlib.c
 * (qdivide, ldivide: the original's restoring loop), lmullib.c and the
 * Quick multiplication of the port's libraries (qmul: the magnitudes'
 * product), modlib (domodword, domodlong, domodquick), libs/compilerlib
 * (mixmult, qqmult, lqdiv; #1178), libs/acidlibs/floatquicklib.c (qutofl's
 * rule, also for a 48.16 value to a Float) and design decision 9 of
 * expr-tree-5-operand-typing (48.16).
 */
#include "exprarith.h"

/* ------------------------------------------------- 128-bit magnitudes */

struct u128 {
    uint64_t hi, lo;
};

static struct u128 mul64(uint64_t a, uint64_t b)
{
    uint64_t al = a & 0xffffffffu, ah = a >> 32, bl = b & 0xffffffffu, bh = b >> 32;
    uint64_t ll = al * bl, lh = al * bh, hl = ah * bl, hh = ah * bh;
    uint64_t mid = (ll >> 32) + (lh & 0xffffffffu) + (hl & 0xffffffffu);
    struct u128 r;

    r.lo = (mid << 32) | (ll & 0xffffffffu);
    r.hi = hh + (lh >> 32) + (hl >> 32) + (mid >> 32);
    return r;
}

static struct u128 shr128(struct u128 a, unsigned n)
{
    if (n >= 64) {
        a.lo = a.hi >> (n - 64);
        a.hi = 0;
    } else if (n) {
        a.lo = (a.lo >> n) | (a.hi << (64 - n));
        a.hi >>= n;
    }
    return a;
}

/* a / d (d > 0) by shift and subtract: the quotient's low 128 bits */
static struct u128 div128(struct u128 a, uint64_t d)
{
    struct u128 q = { 0, 0 };
    uint64_t r = 0;
    int i;

    for (i = 127; i >= 0; i--) {
        uint64_t bit = i >= 64 ? (a.hi >> (i - 64)) & 1 : (a.lo >> i) & 1;
        int carry = (r >> 63) != 0;

        r = (r << 1) | bit;
        if (carry || r >= d) {
            r -= d;
            if (i >= 64)
                q.hi |= (uint64_t)1 << (i - 64);
            else
                q.lo |= (uint64_t)1 << i;
        }
    }
    return q;
}

static uint64_t mag(int64_t v)
{
    return v < 0 ? (uint64_t)0 - (uint64_t)v : (uint64_t)v;
}

/* the magnitude m with sign neg as an int64_t modulo 2^64; EXA_OVF when
   it does not fit */
static int64_t signed64(struct u128 m, int neg, unsigned *flags)
{
    uint64_t v = m.lo;

    if (m.hi || v > (uint64_t)INT64_MAX + (neg ? 1u : 0u))
        *flags |= EXA_OVF;
    if (neg)
        v = (uint64_t)0 - v;
    return (int64_t)v;
}

/* floor(v / 65536) */
static int64_t floor16(int64_t v)
{
    int64_t q = v / 65536, r = v % 65536;

    return r < 0 ? q - 1 : q;
}

/* the bits of type t (a Byte and a Word as the low word, sign-extended:
   the byte path computes in words) */
static int32_t keep(int64_t w, unsigned t, unsigned *flags)
{
    int64_t lo = t == ET_BYTE ? -128 : t == ET_WORD ? -32768 : INT32_MIN;
    int64_t hi = t == ET_BYTE ? 127 : t == ET_WORD ? 32767 : INT32_MAX;

    if (w < lo || w > hi)
        *flags |= EXA_OVF;
    if (t == ET_BYTE || t == ET_WORD)
        return (int16_t)(uint16_t)(uint64_t)w;
    return (int32_t)(uint32_t)(uint64_t)w;
}

/* ------------------------------------------------- today's routines */

/* ldivlib's loop ('loop): the magnitudes; the divisor shifted right out
   of d1 into d3 from the top, then one quotient bit per step where d3
   fits the remainder; steps 32 (ldivide) or 48 (qdivide, the 16 fraction
   bits with the divisor's low bits lost: the last bit); quotient bits
   above bit 31 lost.  A divisor 0: the largest number with the dividend's
   sign (#200). */
static uint32_t divide(uint32_t d0, uint32_t d1, int steps, unsigned *flags)
{
    uint32_t d3 = 0, d4 = 0;
    int neg = 0, i;

    if (!d1) {
        *flags |= EXA_DIV0;
        return (int32_t)d0 >= 0 ? 0x7fffffffu : 0x80000001u;
    }
    if ((int32_t)d1 < 0) {
        d1 = 0u - d1;
        neg = 1;
    }
    if ((int32_t)d0 < 0) {
        d0 = 0u - d0;
        neg = !neg;
    }
    for (i = 0; i < steps; i++) {
        d4 <<= 1;
        d3 = (d3 >> 1) | ((d1 & 1) << 31);
        d1 >>= 1;
        if (!d1 && d3 && d0 >= d3) {
            d0 -= d3;
            d4 |= 1;
        }
    }
    return neg ? 0u - d4 : d4;
}

/* DIVS.W d1,d0: the quotient in the low word, the remainder in the high
   word; an overflow leaves d0 as it was (domodword's BVS takes that case:
   Fixed #1237, in modword below); a divisor 0 traps (d0 kept) */
static uint32_t divs(uint32_t d0, int16_t d1, unsigned *flags)
{
    int64_t q, r;

    if (!d1) {
        *flags |= EXA_TRAP;
        return d0;
    }
    q = (int64_t)(int32_t)d0 / d1;
    r = (int64_t)(int32_t)d0 % d1;
    if (q > 32767 || q < -32768)
        return d0;
    return ((uint32_t)(uint16_t)r << 16) | (uint16_t)q;
}

/* domodword (domodbyte): EXT.L d0, DIVS d1,d0, SWAP d0, the remainder
   plus the divisor (in words) when it is not 0 and of the other sign: the
   floor Mod (#1197).  Fixed (#1237): the one DIVS overflow of two Words,
   -32768 / -1, takes domodword's BVS path after the DIVS: swap d0, clr.w
   d0 and return - the remainder 0 in the low word, the quotient wrapped
   to 16 bits in the high word (d0 = $80000000) */
static int32_t modword(int32_t a, int16_t b, unsigned *flags)
{
    uint32_t d0 = divs((uint32_t)(int32_t)(int16_t)a, b, flags);

    if ((int16_t)a == -32768 && b == -1) {      /* the DIVS overflow: bvs.s */
        d0 = (d0 << 16) | (d0 >> 16);           /* swap d0 (d0 = $FFFF8000) */
        d0 &= 0xffff0000u;                      /* clr.w d0 */
        return (int16_t)(uint16_t)d0;           /* the remainder 0 */
    }
    d0 = (d0 << 16) | (d0 >> 16);
    if ((int16_t)d0 && ((int16_t)d0 ^ b) < 0)
        d0 = (d0 & 0xffff0000u) | (uint16_t)((uint16_t)d0 + (uint16_t)b);
    return (int16_t)(uint16_t)d0;
}

int32_t exprarith_whole(unsigned op, unsigned t, int32_t a, int32_t b, unsigned *flags)
{
    uint32_t x = (uint32_t)a, y = (uint32_t)b;

    switch (op) {
    case ETO_ADD:
        if (t == ET_BYTE || t == ET_WORD)
            return (int16_t)(uint16_t)(x + y);  /* add.w (a Word sum then ext.l) */
        return (int32_t)(x + y);
    case ETO_SUB:
        if (t == ET_BYTE || t == ET_WORD)
            return (int16_t)(uint16_t)(x - y);
        return (int32_t)(x - y);
    case ETO_MUL:
        if (t == ET_BYTE)
            return (int16_t)(uint16_t)(uint32_t)((int32_t)(int16_t)x * (int32_t)(int16_t)y);
        if (t == ET_WORD)
            return (int32_t)(int16_t)x * (int32_t)(int16_t)y;   /* muls.w */
        return (int32_t)(uint32_t)((uint64_t)x * y);
    case ETO_DIV:
        if (t == ET_BYTE || t == ET_WORD)
            return (int16_t)(uint16_t)divs((uint32_t)(int32_t)(int16_t)x, (int16_t)y, flags);
        return (int32_t)divide(x, y, 32, flags);
    case ETO_MOD:
        if (t == ET_BYTE || t == ET_WORD)
            return modword(a, (int16_t)y, flags);
        {
            /* domodlong: q = ldivide(a, b), a - q * b, + b if not 0 and
               of the other sign (#1197); b 0: the dividend */
            unsigned f = 0;
            uint32_t q, r;

            if (!y)
                return a;
            q = divide(x, y, 32, &f);
            r = x - (uint32_t)((uint64_t)q * y);
            if (r && (int32_t)(r ^ y) < 0)
                r += y;
            return (int32_t)r;
        }
    default: return a;
    }
}

int32_t exprarith_q16(unsigned op, int32_t a, int32_t b, unsigned *flags)
{
    uint32_t x = (uint32_t)a, y = (uint32_t)b;

    switch (op) {
    case ETO_ADD: return (int32_t)(x + y);
    case ETO_SUB: return (int32_t)(x - y);
    case ETO_MUL: {
        /* qmul: bits 16..47 of the product of the magnitudes, signed */
        int neg = (a < 0) != (b < 0);
        uint32_t m = (uint32_t)(((uint64_t)(a < 0 ? 0u - x : x) * (b < 0 ? 0u - y : y)) >> 16);

        return (int32_t)(neg ? 0u - m : m);
    }
    case ETO_DIV: return (int32_t)divide(x, y, 48, flags);
    case ETO_MOD: {
        int32_t r;

        if (!b) {
            *flags |= EXA_TRAP;
            return a;
        }
        r = b == -1 ? 0 : a % b;
        if (r && (r ^ b) < 0)
            r = (int32_t)((uint32_t)r + y);     /* the floor Mod (#1197) */
        return r;
    }
    default: return a;
    }
}

int32_t exprarith_qmod_today(int32_t a, int32_t b, unsigned *flags)
{
    /* the two SWAPs of domodquick, then domodword on the whole parts */
    return modword((int16_t)((uint32_t)a >> 16), (int16_t)((uint32_t)b >> 16), flags);
}

/* ------------------------------------------------------------- 48.16 */

int64_t exprarith_q48(unsigned op, int64_t a, int64_t b, unsigned *flags)
{
    switch (op) {
    case ETO_ADD:
    case ETO_SUB: {
        uint64_t r = op == ETO_ADD ? (uint64_t)a + (uint64_t)b : (uint64_t)a - (uint64_t)b;

        if (op == ETO_ADD ? (b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)
                          : (b < 0 && a > INT64_MAX + b) || (b > 0 && a < INT64_MIN + b))
            *flags |= EXA_OVF;
        return (int64_t)r;
    }
    case ETO_MUL: return signed64(shr128(mul64(mag(a), mag(b)), 16), (a < 0) != (b < 0), flags);
    case ETO_DIV: {
        struct u128 n;

        if (!b) {
            *flags |= EXA_DIV0;
            return exprarith_q48_div0(a, ET_LONG);
        }
        n.hi = mag(a) >> 48;
        n.lo = mag(a) << 16;
        return signed64(div128(n, mag(b)), (a < 0) != (b < 0), flags);
    }
    case ETO_MOD: {
        int64_t r;

        if (!b) {
            *flags |= EXA_TRAP;     /* q48mod's DIVU.W by 0, as a Quick Mod */
            return a;
        }
        r = b == -1 ? 0 : a % b;
        if (r && (r ^ b) < 0)
            r = (int64_t)((uint64_t)r + (uint64_t)b);   /* the floor Mod (#1197) */
        return r;
    }
    default: return a;
    }
}

int64_t exprarith_q48_div0(int64_t a, unsigned want)
{
    int64_t big;

    switch (want) {
    case ET_QUICK: big = 0x7fffffff; break;
    case ET_WORD: big = (int64_t)32767 * 65536; break;
    case ET_BYTE: big = (int64_t)127 * 65536; break;
    default: big = (int64_t)0x7fffffff * 65536; break;
    }
    return a < 0 ? -big : big;
}

int64_t exprarith_q48_down(unsigned op, int64_t a, int64_t b, unsigned *flags)
{
    int64_t v = exprarith_q48(op, a, b, flags);
    int neg = (a < 0) != (b < 0);

    if (op == ETO_MUL && neg && (mul64(mag(a), mag(b)).lo & 0xffff))
        v = (int64_t)((uint64_t)v - 1);         /* the cut bits not 0: one 1/65536 down */
    else if (op == ETO_DIV && neg && b) {
        /* the remainder of (|a| << 16) / |b| not 0 */
        struct u128 n, q, p;

        n.hi = mag(a) >> 48;
        n.lo = mag(a) << 16;
        q = div128(n, mag(b));
        p = mul64(q.lo, mag(b));
        if (p.lo != n.lo || p.hi + q.hi * mag(b) != n.hi)
            v = (int64_t)((uint64_t)v - 1);
    }
    return v;
}

int exprarith_narrow(int64_t v)
{
    return v == (int64_t)(int32_t)(uint32_t)(uint64_t)v;
}

__attribute__((noinline)) int exprarith_mulovf(int64_t a, int64_t b, int64_t *r)
{
    return __builtin_mul_overflow(a, b, r);
}

/* ------------------------------------------------------------- casts */

int64_t exprarith_whole_q48(int32_t v)
{
    return (int64_t)v * 65536;
}

int64_t exprarith_q16_q48(int32_t v)
{
    return v;
}

int32_t exprarith_q48_q16(int64_t v, unsigned *flags)
{
    if (!exprarith_narrow(v))
        *flags |= EXA_OVF;
    return (int32_t)(uint32_t)(uint64_t)v;
}

int32_t exprarith_q48_floor(int64_t v, unsigned t, unsigned *flags)
{
    return keep(floor16(v), t, flags);
}

int32_t exprarith_q48_trunc(int64_t v, unsigned t, unsigned *flags)
{
    return keep(v / 65536, t, flags);
}

int32_t exprarith_q16_floor(int32_t v, unsigned t, unsigned *flags)
{
    return keep(floor16(v), t, flags);
}

int32_t exprarith_whole_q16(int32_t v, unsigned *flags)
{
    if (v < -32768 || v > 32767)
        *flags |= EXA_OVF;
    return (int32_t)((uint32_t)v << 16);
}

/* ------------------------------------------- the conversions (task 4.3) */

int32_t exprarith_q48_quick(int64_t v, unsigned *flags)
{
    if (v > INT32_MAX) {
        *flags |= EXA_OVF;
        return INT32_MAX;
    }
    if (v < INT32_MIN) {
        *flags |= EXA_OVF;
        return INT32_MIN;
    }
    return (int32_t)v;
}

/* an FFP value: its 32-bit mantissa (bits 31-8, the low byte 0), the
   binary exponent e (the value is m / 2^32 * 2^e) and the sign */
static uint64_t ffp_parts(uint32_t f, int *e, int *neg)
{
    *e = (int)(f & 0x7f) - 64;
    *neg = (f & 0x80) != 0;
    return f & 0xffffff00u;
}

int32_t exprarith_ffp_whole(uint32_t f, unsigned t, unsigned *flags)
{
    int e, neg;
    uint64_t m = ffp_parts(f, &e, &neg), w;

    if (e <= 0)
        w = 0;
    else if (e <= 32)
        w = m >> (32 - e);
    else
        w = m << (e - 32);                  /* below 2^63: e - 32 <= 31 */
    return keep(neg ? -(int64_t)w : (int64_t)w, t, flags);
}

int32_t exprarith_ffp_quick(uint32_t f, unsigned *flags)
{
    int e, neg;
    uint64_t m = ffp_parts(f, &e, &neg), q;
    int s = 16 - e;                         /* the value * 65536 is m / 2^s */

    if (!m)
        return 0;
    if (s <= -32)
        q = UINT64_MAX;                     /* at least 2^32: beyond */
    else if (s <= 0)
        q = m << -s;
    else if (s >= 64)
        q = 0;
    else
        q = m >> s;                         /* the magnitude, cut */
    if (neg) {
        if (q > (uint64_t)1 << 31) {
            *flags |= EXA_OVF;
            return INT32_MIN;
        }
        return (int32_t)(uint32_t)((uint64_t)0 - q);
    }
    if (q > INT32_MAX) {
        *flags |= EXA_OVF;
        return INT32_MAX;
    }
    return (int32_t)q;
}

/* ------------------------------------------------- the #1178 routines */

int32_t exprarith_mixed(unsigned op, int32_t a, int aq, int32_t b, int bq, unsigned *flags)
{
    int64_t x = aq ? a : (int64_t)a * 65536, y = bq ? b : (int64_t)b * 65536, r;

    switch (op) {
    case ETO_ADD: r = floor16(x + y); break;
    case ETO_SUB: r = floor16(x - y); break;
    case ETO_MUL: {
        /* floor(x * y / 2^32): the magnitudes' product, the floor of a
           negative one rounded away from zero */
        struct u128 p = mul64(mag(x), mag(y));
        int neg = (x < 0) != (y < 0);
        uint64_t q = shr128(p, 32).lo;

        if (neg && (p.lo & 0xffffffffu))
            q++;
        r = neg ? -(int64_t)q : (int64_t)q;
        break;
    }
    default:                    /* / */
        if (!y) {
            int64_t big = aq && !bq ? 32767 : 0x7fffffff;

            *flags |= EXA_DIV0;
            r = x < 0 ? -big : big;
        } else
            r = x / y;
        break;
    }
    if (r < INT32_MIN || r > INT32_MAX)
        *flags |= EXA_OVF;
    return (int32_t)(uint32_t)(uint64_t)r;
}

/* --------------------------------------- a decimal number to FFP (#1239) */

/* the value m * 2^e (m from 2^63 on, the bits below it cut) as the nearest
   Float: rounded to 24 bits, up from the midpoint (SPFlt's rule); 0 below
   the smallest Float, EXA_OVF and $FFFFFF7F above the largest */
static uint32_t ffpround(uint64_t m, int e, unsigned *flags)
{
    uint32_t mant = (uint32_t)(m >> 40);

    if ((m >> 39) & 1) {
        mant++;
        if (mant >> 24) {
            mant >>= 1;
            e++;
        }
    }
    e += 128;                   /* the value is mant / 2^24 * 2^(e - 64) */
    if (e > 127) {
        *flags |= EXA_OVF;
        return 0xffffff7fu;
    }
    if (e < 0)
        return 0;
    return (mant << 8) | (uint32_t)e;
}

uint32_t exprarith_dec_ffp(uint64_t sig, int dexp, int rest, unsigned *flags)
{
    uint64_t m = sig;
    int e = 0;                  /* the value is m * 2^e * 10^dexp */

    /* rest only says the value is a little above sig * 10^dexp: under
       SPFlt's rule (a value from the midpoint up rounds up) that cannot
       carry it past a midpoint, so it does not change the result */
    (void)rest;
    if (!m)
        return 0;
    while (!(m >> 63)) {        /* normalized: bit 63 set */
        m <<= 1;
        e--;
    }
    for (; dexp > 0; dexp--) {
        /* * 10: the product of up to 68 bits, its top 64 bits kept */
        struct u128 p = mul64(m, 10);
        unsigned k = 0;

        while (p.hi >> k)
            k++;
        m = shr128(p, k).lo;
        e += (int)k;
        if (e > 0)              /* 2^64 and more: above the largest Float */
            break;
    }
    for (; dexp < 0; dexp++) {
        /* / 10: the quotient, the low bits it lacks after the shift that
           normalizes it from the remainder (q >= 2^59: s <= 4) */
        uint64_t q = m / 10, r = m % 10;
        unsigned s = 0;

        while (!((q << s) >> 63))
            s++;
        m = (q << s) | ((r << s) / 10);
        e -= (int)s;
        if (e < -200)           /* far below the smallest Float */
            return 0;
    }
    return ffpround(m, e, flags);
}

uint32_t exprarith_q_ffp(int64_t n, int64_t d, unsigned *flags)
{
    uint64_t a = mag(n), b = mag(d), m, r;
    int e = 0;                  /* the value is m * 2^e, a little more when r is not 0 */
    uint32_t v;

    if (!a || !b)
        return 0;
    m = a / b;
    r = a % b;
    /* the quotient's bits behind its whole part, one by one, until bit 63
       of m is set (r < b <= 2^63: 2r fits 64 bits) */
    while (!(m >> 63)) {
        int carry = (r >> 63) != 0;

        r <<= 1;
        m <<= 1;
        e--;
        if (carry || r >= b) {
            r -= b;
            m |= 1;
        }
    }
    v = ffpround(m, e, flags);
    return (n < 0) != (d < 0) && v ? v | 0x80 : v;
}

uint32_t exprarith_q48_ffp(int64_t v)
{
    uint64_t m = mag(v), n;
    int z = 0;                  /* the shift that normalizes m: bit 63 set */
    uint32_t mant, x;
    int up;

    if (!m)
        return 0;
    while (!((m << z) >> 63))
        z++;
    n = m << z;
    mant = (uint32_t)(n >> 40);
    /* the top bit of m is bit 63 - z, worth 2^(47 - z): the exponent
       (excess 64) of mant / 2^24 * 2^(x - 64) */
    x = (uint32_t)(112 - z);
    /* the rounding bit is bit 39 - z of m; a whole-part bit (16 and up)
       rounds on its own, a fraction bit only with a fraction bit set in
       the mantissa (bits 40 - z to 15 of m) */
    up = (int)((n >> 39) & 1);
    if (up && 39 - z < 16)
        up = ((m & 0xffffu) >> (40 - z)) != 0;
    if (up) {
        mant++;
        if (mant >> 24) {
            mant >>= 1;
            x++;
        }
    }
    return (mant << 8) | (v < 0 ? 0x80u : 0u) | x;
}

int64_t exprarith_dec_q48(uint64_t whole, uint64_t frac, int fracdigits, int rest, unsigned *flags)
{
    uint64_t p = 1, r = frac, q = 0;
    int i;

    if (whole >= (uint64_t)1 << 47) {
        *flags |= EXA_OVF;
        return 0;
    }
    for (i = 0; i < fracdigits; i++)
        p *= 10;                /* at most 10^16 < 2^54 */
    /* the 16 fraction bits by long division: r < p, so 2r < 2^55 */
    for (i = 0; i < 16; i++) {
        r <<= 1;
        q <<= 1;
        if (r >= p) {
            r -= p;
            q |= 1;
        }
    }
    if (r || rest)
        *flags |= EXA_INEXACT;
    return (int64_t)((whole << 16) | q);
}

/* ------------------------------- a literal as its consumer's value (D2) */

int exprarith_lit_conv(const struct exprarith_lit *k, int neg, unsigned want, uint32_t *v)
{
    unsigned fl = 0;
    int64_t x;
    int32_t r;

    if (want < ET_BYTE || want > ET_FLOAT)
        return 0;
    if (!k->point) {
        /* the Long, negated in 32 bits */
        x = (int32_t)(neg ? (uint32_t)0 - k->whole : k->whole);
        switch (want) {
        case ET_QUICK:
            r = exprarith_whole_q16((int32_t)x, &fl);
            break;
        case ET_FLOAT:
            *v = exprarith_dec_ffp((uint64_t)(x < 0 ? -x : x), 0, 0, &fl);
            if (x < 0 && *v)
                *v |= 0x80;
            return 1;
        default:
            r = keep(x, want, &fl);
            break;
        }
    } else if (want == ET_FLOAT) {
        *v = neg && k->ffp ? k->ffp ^ 0x80 : k->ffp;
        return 1;
    } else if (want == ET_QUICK || k->quick) {
        /* the written value: as a Quick, or rounded down */
        if (!k->qset)
            return 0;
        x = neg ? -k->q : k->q;
        if (want == ET_QUICK) {
            if (x < INT32_MIN || x > INT32_MAX)
                return 0;
            r = (int32_t)x;
        } else
            r = keep(floor16(x), want, &fl);
    } else
        r = exprarith_ffp_whole(neg && k->ffp ? k->ffp ^ 0x80 : k->ffp, want, &fl);
    if (fl & EXA_OVF)
        return 0;
    *v = (uint32_t)r;
    return 1;
}
