/* Optional short paths for the size sweep. The shared core handles all
   transitions between available, full and empty. */
#include <stddef.h>
_Static_assert(HEADER == 16 && offsetof(Pool, first) == 4 &&
               offsetof(Pool, meta.used) == 12, "fast path offsets");

#if FAST == 3
/* The NDK exec/ables.i FORBID macro, in the A500 experiment only.
   The matching Permit always goes through Exec. */
static inline __attribute__((always_inline)) void inline_forbid(void)
{
    __asm__ volatile("addq.b #1,%c1(%0)" : : "a"(SysBase),
                     "i"(offsetof(struct ExecBase, TDNestCnt)) : "cc", "memory");
}
#define BENCH_FORBID() inline_forbid()
#endif

#if FAST
static inline __attribute__((always_inline)) Ref fast_take(State *s, unsigned id)
{
    Pool *p = pool(s->available[id]);
#if FAST == 2
    Slot *first;
    Ref next;
    __asm__ volatile(
        "move.l 4(%2),%0\n\t"
        "move.l (%0),%1\n\t"
        "beq.s 1f\n\t"
        "move.l %1,4(%2)\n\t"
        "addq.w #1,12(%2)\n"
        "1:"
        : "=&a"(first), "=&d"(next) : "a"(p) : "cc", "memory");
    if (next) return (Ref)first;
#else
    Ref first = p->first;
    Ref next = slot(first)->next;
    if (next) {
        p->first = next;
        ++p->meta.used;
        return first;
    }
#endif
    return take_slot(s, id, 0);
}

static inline __attribute__((always_inline)) Ref fast_return(State *s, Ref base, Ref obj)
{
    Pool *p = pool(base);
#if FAST == 2
    Ref old;
    __asm__ volatile(
        "moveq #0,%0\n\t"
        "cmpi.w #1,12(%1)\n\t"
        "bls.s 1f\n\t"
        "move.l 4(%1),%0\n\t"
        "beq.s 1f\n\t"
        "move.l %0,(%2)\n\t"
        "move.l %2,4(%1)\n\t"
        "subq.w #1,12(%1)\n"
        "1:"
        : "=&d"(old) : "a"(p), "a"(slot(obj)) : "cc", "memory");
    if (old) return 0;
#else
    if (p->meta.used > 1 && p->first) {
        slot(obj)->next = p->first;
        p->first = obj;
        --p->meta.used;
        return 0;
    }
#endif
    return release_slot(s, base, obj);
}
#endif
