/* Only the sized family has a direct list. Keep this entry small enough
   that a large object does not need the pool selection registers. */
#if DIRECT == 5
static ULONG BLITZ_ROUTINE individual(ULONG n BL_REG(d0), ULONG flags BL_REG(d1))
#else
static ULONG individual(ULONG n, ULONG flags)
#endif
{
    ULONG bytes = sizeof(Direct) + rounded(n);
    Direct *d = obtain(bytes,flags);
    if (!d) return 0;
    d->bytes = bytes;
    void *p = d+1;
    if (n < 96) ((UBYTE *)p)[n] = 0;
    Forbid();
    d->next = individuals;
    d->prev = NULL;
    if (individuals) individuals->prev = d;
    individuals = d;
    Permit();
    return (ULONG)p;
}

/* len includes the legacy header when present. A NULL frame denotes
   a sized allocation. Only the sized wrapper may pass NULL. */
#if DIRECT == 5
static ULONG BLITZ_ROUTINE allocate(ULONG len BL_REG(d0), ULONG flags BL_REG(d1), Frame *f BL_REG(a0))
#else
static ULONG allocate(ULONG len, ULONG flags, Frame *f)
#endif
{
    Block *b = len < 96 ? claim(len,flags) : NULL;
    if (b) {
        if (!f) {
            if (flags & MEMF_CLEAR) clear_payload(b,len);
            Permit();
            return (ULONG)b;
        }
        if (flags & MEMF_CLEAR) clear_payload(b+1,len-8);
    } else {
        if (!f) return individual(len,flags);
        b = obtain(rounded(len),flags);
        if (!b) failed();
        if (len < 96) ((UBYTE *)b)[len] = 0;
        if (f != global) {
            b->len = len;
            b->next = f->first;
            f->first = b;
            return (ULONG)(b+1);
        }
        Forbid();
    }
    b->len = len;
    if (f == global) {
        Ref *head = &heads[index_of((Ref)b)];
        b->next = (Block *)*head;
        *head = (Ref)b;
    } else {
        b->next = f->first;
        f->first = b;
    }
    Permit();
    return (ULONG)(b+1);
}

#if DIRECT == 5
#include "dispatch.h"
#else
static inline __attribute__((always_inline)) ULONG legacy(ULONG n, ULONG flags, Frame *f)
{
    if ((SKIP_GUARDS < 2 && !f) || (!SKIP_GUARDS && n > UINT32_MAX-15)) failed();
    COUNT(1);
    ULONG p = allocate(n+8,flags,f);
#ifdef TRAFFIC
    stats[7] += n;
    if (n == 521) *(ULONG *)(p+12) = (ULONG)stats;
#endif
    return p;
}

static ULONG BLITZ_ROUTINE take_local(ULONG n BL_REG(d0), ULONG flags BL_REG(d1))
{
    return legacy(n,flags,top);
}
static ULONG BLITZ_ROUTINE take_global(ULONG n BL_REG(d0), ULONG flags BL_REG(d1))
{
    return legacy(n,flags,global);
}
static ULONG BLITZ_ROUTINE take_sized(ULONG n BL_REG(d0), ULONG flags BL_REG(d1))
{
    if ((SKIP_GUARDS < 2 && !live) ||
        (!SKIP_GUARDS && (!n || n > UINT32_MAX-sizeof(Direct)-7))) return 0;
    if (n >= 96) return individual(n,flags);
    return allocate(n,flags,NULL);
}
#endif
