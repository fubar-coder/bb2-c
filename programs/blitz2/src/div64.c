/*
 * div64.c - the 64-bit division of blitz2 (div64.h): one restoring
 * division, bit by bit, for the four libgcc routines.
 */
#include "div64.h"

#include <stddef.h>

/* x / d with a quotient below 65536: the remainder in the high word, the
   quotient in the low word (the 68000's divu.w) */
static inline uint32_t divu16(uint32_t x, uint16_t d)
{
#ifdef __m68k__
    __asm__("divu.w %1,%0" : "+d"(x) : "d"(d) : "cc");
    return x;
#else
    return (x % d) << 16 | x / d;
#endif
}

__attribute__((noinline)) uint64_t div64_udivmod(uint64_t n, uint64_t d, uint64_t *rem)
{
    uint64_t q = 0, r = 0;
    int i;

    if (!((n | d) >> 32) && d) {
        /* the common case: both in 32 bits (a divisor 0 is left to the
           loop below, which gives all ones and the remainder n, as beyond
           32 bits; libgcc's 32-bit division trapped) */
        uint32_t a = (uint32_t)n, b = (uint32_t)d;

        if (b - 1 < 0xffff) {
            /* a divisor of 16 bits (1 to 65535): two divu.w, the high
               word, then the remainder with the low word */
            uint32_t hi = divu16(a >> 16, (uint16_t)b);
            uint32_t lo = divu16((hi & 0xffff0000) | (a & 0xffff), (uint16_t)b);

            if (rem)
                *rem = lo >> 16;
            return (hi << 16) | (lo & 0xffff);
        }
        /* a divisor beyond 16 bits: one division, the quotient below
           65536, so the remainder with two 16-bit multiplications */
        uint32_t qq = a / b;

        if (rem)
            *rem = a - ((uint32_t)(uint16_t)qq * (uint16_t)b
                        + ((uint32_t)(uint16_t)qq * (uint16_t)(b >> 16) << 16));
        return qq;
    }
    for (i = 0; i < 64; i++) {
        r = (r << 1) | (n >> 63);
        n <<= 1;
        q <<= 1;
        if (r >= d) {
            r -= d;
            q |= 1;
        }
    }
    if (rem)
        *rem = r;
    return q;
}

/* the signed routines: the magnitudes divided, the signs applied */
static __attribute__((noinline)) int64_t sdivmod(int64_t a, int64_t b, int wantrem)
{
    uint64_t r, q = div64_udivmod(a < 0 ? -(uint64_t)a : (uint64_t)a, b < 0 ? -(uint64_t)b : (uint64_t)b, &r);

    if (wantrem)
        return (int64_t)(a < 0 ? -r : r);
    return (int64_t)((a < 0) != (b < 0) ? -q : q);
}

int64_t __divdi3(int64_t a, int64_t b)
{
    return sdivmod(a, b, 0);
}

int64_t __moddi3(int64_t a, int64_t b)
{
    return sdivmod(a, b, 1);
}

uint64_t __udivdi3(uint64_t a, uint64_t b)
{
    return div64_udivmod(a, b, NULL);
}

uint64_t __umoddi3(uint64_t a, uint64_t b)
{
    uint64_t r;

    div64_udivmod(a, b, &r);
    return r;
}
