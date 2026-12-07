/*
 * ffp.c - Motorola fast floating point as the ROM's mathffp.library 40.1
 * computes it (ffp.h: the rules, read from the reference data).
 */
#include "ffp.h"

#define MANT 0xffffff00u

static uint32_t res(uint32_t r, unsigned v, unsigned *cc)
{
    if (cc)
        *cc = (r & 0x80 ? FFP_N : 0) | (r & MANT ? 0 : FFP_Z) | (v ? FFP_V : 0);
    return r;
}

/* the result of m (bit 31 set, the low byte cleared), e, sign */
static uint32_t fin(uint32_t m, int e, unsigned sign, unsigned *cc)
{
    if (e > 127)
        return res(0xffffff7fu | sign, 1, cc);
    if (e < 0 || (e == 0 && !sign))
        return res(0, 0, cc);
    return res((m & MANT) | sign | (uint32_t)e, 0, cc);
}

/* m (bit 31 set) rounded: +$80 and the low byte cleared */
static uint32_t round_fin(uint32_t m, int e, unsigned sign, unsigned *cc)
{
    uint32_t r = m + 0x80;

    if (r < m) {
        r = 0x80000000u;
        e++;
    }
    return fin(r, e, sign, cc);
}

uint32_t ffp_flt(int32_t v, unsigned *cc)
{
    uint32_t m;
    unsigned sign = 0;
    int e = 64 + 32;

    if (!v)
        return res(0, 0, cc);
    if (v < 0) {
        sign = 0x80;
        m = 0u - (uint32_t)v;
    } else
        m = (uint32_t)v;
    while (!(m & 0x80000000u)) {
        m <<= 1;
        e--;
    }
    return round_fin(m, e, sign, cc);
}

int32_t ffp_fix(uint32_t f, unsigned *cc)
{
    int e = (int)(f & 0x7f) - 64;
    uint32_t m = f & MANT, u;
    unsigned c = 0;

    if (!m || e <= 0) {
        if (cc)
            *cc = FFP_Z;
        return 0;
    }
    if (e > 32 || (e == 32 && !(f & 0x80 && m == 0x80000000u))) {
        if (cc)
            *cc = f & 0x80 ? FFP_Z | FFP_V : FFP_V | FFP_C;
        return f & 0x80 ? INT32_MIN : INT32_MAX;
    }
    if (e == 32) {
        if (cc)
            *cc = FFP_N;
        return INT32_MIN;
    }
    c = (m >> (31 - e)) & 1;
    u = m >> (32 - e);
    if (f & 0x80) {
        if (cc)
            *cc = FFP_N | FFP_C;
        return (int32_t)(0u - u);
    }
    if (cc)
        *cc = c ? FFP_C : 0;
    return (int32_t)u;
}

uint32_t ffp_neg(uint32_t f, unsigned *cc)
{
    return res(f & MANT ? f ^ 0x80 : 0, 0, cc);
}

uint32_t ffp_abs(uint32_t f, unsigned *cc)
{
    return res(f & ~0x80u, 0, cc);
}

uint32_t ffp_add(uint32_t a, uint32_t b, unsigned *cc)
{
    uint32_t ma, mb;
    uint64_t s;
    int e, d;
    unsigned sign;

    if (!(a & MANT))
        return res(b, 0, cc);
    if (!(b & MANT))
        return res(a, 0, cc);
    if ((a & 0x7f) < (b & 0x7f) || ((a & 0x7f) == (b & 0x7f) && (a & MANT) < (b & MANT))) {
        uint32_t t = a;
        a = b;
        b = t;
    }
    e = a & 0x7f;
    d = e - (int)(b & 0x7f);
    if (d >= 24)
        return res(a, 0, cc);
    ma = a & MANT;
    mb = (b & MANT) >> d;
    sign = a & 0x80;
    if ((a ^ b) & 0x80) {
        s = ma - mb;
        if (!s)
            return res(0, 0, cc);
    } else
        s = (uint64_t)ma + mb;
    s = (s + 0x80) & ~(uint64_t)0xff;
    if (s >> 32) {
        s >>= 1;
        e++;
    }
    while (!(s & 0x80000000u)) {
        s <<= 1;
        e--;
    }
    return fin((uint32_t)s, e, sign, cc);
}

uint32_t ffp_sub(uint32_t a, uint32_t b, unsigned *cc)
{
    return ffp_add(a, b & MANT ? b ^ 0x80 : b, cc);
}

uint32_t ffp_mul(uint32_t a, uint32_t b, unsigned *cc)
{
    uint64_t p;
    int e;
    uint32_t m;
    unsigned sign = (a ^ b) & 0x80;

    if (!(a & MANT) || !(b & MANT))
        return res(0, 0, cc);
    p = (uint64_t)(a & MANT) * (b & MANT);
    e = (int)(a & 0x7f) + (int)(b & 0x7f) - 64;
    if (e > 127)
        return res(0xffffff7fu | sign, 1, cc);
    m = (uint32_t)(p >> 32);
    if (!(m & 0x80000000u)) {
        m = (uint32_t)(p >> 31);
        e--;
    }
    return round_fin(m, e, sign, cc);
}

uint32_t ffp_div(uint32_t a, uint32_t b, unsigned *cc)
{
    uint32_t A, B = b & MANT, bh = B >> 16, q1, q2, q, rt;
    int64_t r;
    int e;
    unsigned sign = (a ^ b) & 0x80;

    if (!B)
        return res(0xffffff7fu | sign, 1, cc);
    if (!(a & MANT))
        return res(0, 0, cc);
    e = (int)(a & 0x7f) - (int)(b & 0x7f) + 64;
    A = a & MANT;
    if (A >= B) {
        if (e < 0)
            return res(0, 0, cc);
        A >>= 1;
        e++;
        if (e == 128)
            sign ^= a & 0x80;
    }
    q1 = A / bh;
    if (q1 > 0xffff)
        q1 = 0xffff;
    r = ((int64_t)A << 16) - (int64_t)q1 * B;
    while (r < 0) {
        q1--;
        r += B;
    }
    rt = (uint32_t)(r >> 16);
    q2 = rt >= bh ? 0 : (rt << 16) / bh;  /* divu.w's overflow leaves the low word 0 */
    q = (q1 << 16) + q2;
    while (q && !(q & 0x80000000u)) {
        q <<= 1;
        e--;
    }
    return round_fin(q, e, sign, cc);
}

int ffp_cmp(uint32_t a, uint32_t b, unsigned *cc)
{
    int r;
    uint32_t x = a, y = b;

    if ((a & 0x80) && (b & 0x80)) {
        x = b;
        y = a;
    }
    /* the flags of cmp.b of the exponent bytes, then of cmp.l */
    if ((x & 0xff) != (y & 0xff)) {
        uint8_t d0 = (uint8_t)y, d1 = (uint8_t)x, rr = (uint8_t)(d0 - d1);
        unsigned c = (rr & 0x80 ? FFP_N : 0)
                     | (((d0 ^ d1) & 0x80) && ((rr ^ d0) & 0x80) ? FFP_V : 0) | (d1 > d0 ? FFP_C : 0);
        if (cc)
            *cc = c;
    } else if (cc) {
        uint32_t rr = y - x;
        *cc = (rr & 0x80000000u ? FFP_N : 0) | (rr ? 0 : FFP_Z)
              | (((y ^ x) & 0x80000000u) && ((rr ^ y) & 0x80000000u) ? FFP_V : 0) | (x > y ? FFP_C : 0);
    }
    if (a == b)
        r = 0;
    else {
        int na = (a & 0x80) != 0, nb = (b & 0x80) != 0;
        if (na != nb)
            r = na ? -1 : 1;
        else {
            uint32_t ka = ((a & 0x7f) << 24) | ((a & MANT) >> 8), kb = ((b & 0x7f) << 24) | ((b & MANT) >> 8);
            r = ka > kb ? 1 : -1;
            if (na)
                r = -r;
        }
    }
    return r;
}

int ffp_tst(uint32_t f, unsigned *cc)
{
    int r = !(f & MANT) ? 0 : (f & 0x80) ? -1 : 1;

    if (cc)
        *cc = (r < 0 ? FFP_N : 0) | (r ? 0 : FFP_Z);
    return r;
}

uint32_t ffp_floor(uint32_t f, unsigned *cc)
{
    int e = (int)(f & 0x7f) - 64;
    uint32_t m = f & MANT, frac, t;

    if (!m || e >= 24)
        return res(f, 0, cc);
    if (e <= 0)
        return res(f & 0x80 ? 0x800000c1u : 0, 0, cc);
    frac = m & (0xffffffffu >> e);
    t = m & ~frac;
    if (frac && (f & 0x80)) {
        uint32_t u = t + (0x80000000u >> (e - 1));
        if (u < t)
            return res(0x80000000u | 0x80 | (uint32_t)(e + 65), 0, cc);
        t = u;
    }
    return res(t | (f & 0xff), 0, cc);
}

uint32_t ffp_ceil(uint32_t f, unsigned *cc)
{
    return ffp_neg(ffp_floor(ffp_neg(f, 0), 0), cc);
}
