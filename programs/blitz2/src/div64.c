/*
 * div64.c - the 64-bit division of blitz2 (div64.h): one restoring
 * division, bit by bit, for the four libgcc routines.
 */
#include "div64.h"

#include <stddef.h>

__attribute__((noinline)) uint64_t div64_udivmod(uint64_t n, uint64_t d, uint64_t *rem)
{
    uint64_t q = 0, r = 0;
    int i;

    if (!((n | d) >> 32)) {
        /* the common case: both in 32 bits */
        uint32_t a = (uint32_t)n, b = (uint32_t)d;

        if (rem)
            *rem = a % b;
        return a / b;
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
