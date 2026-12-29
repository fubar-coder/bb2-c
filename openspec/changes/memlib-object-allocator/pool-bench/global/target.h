/* Run through ../bench.c so timer and DOS setup match the other studies. */
#include <exec/execbase.h>
#include <exec/semaphores.h>

#ifdef INTERLEAVE
static void wake_worker(void);
#endif

#ifdef SEMAPHORE
static struct SignalSemaphore gate;
#endif
#ifdef TRACE
static unsigned start_tick, peak, sections;
#endif
static inline void lock(void)
{
#ifdef SEMAPHORE
    ObtainSemaphore(&gate);
#else
    Forbid();
#endif
#ifdef TRACE
    start_tick = ticks();
#endif
}
static inline void unlock(void)
{
#ifdef TRACE
    unsigned dt = ticks() - start_tick;
    if (dt > peak) peak = dt;
    ++sections;
#endif
#ifdef SEMAPHORE
    ReleaseSemaphore(&gate);
#else
    Permit();
#endif
}

#define block(p) ((Block *)(uintptr_t)(p))
#include "links.h"

enum { MAX_EVENTS = 5000, PER_POOL = 12, POOLS = (MAX_EVENTS + PER_POOL - 1) / PER_POOL };
static uint32_t backing_area[POOLS * 100 + 2], refs[MAX_EVENTS], order[MAX_EVENTS];
static unsigned base;
static unsigned nth(unsigned i)
{
    return base + (i / 12) * 400 + 16 + (i % 12) * 32;
}

static void setup(unsigned n, unsigned mode)
{
    unsigned seed = 127;
    for (unsigned i = 0; i < n; ++i) {
        unsigned p = nth(i);
        refs[i] = p;
        block(p)->pool_or_size = (base + (i / 12)*400) | 1;
        * (unsigned *)(p+8) = i;
        order[i] = p;
    }
    if (mode == 1) {
        for (unsigned i = 0; i < n; ++i) order[i] = refs[n-i-1];
    } else if (mode == 2) {
        for (unsigned i = n; i > 1; --i) {
            seed = 1664525u * seed + 1013904223u;
            unsigned j = (seed >> 8) % i, saved = order[i-1];
            order[i-1] = order[j];
            order[j] = saved;
        }
    }
}

#ifdef INTERLEAVE
#include "worker.h"
#else
static void one(unsigned n, unsigned mode)
{
    setup(n,mode);
    Disable();
    unsigned begin = ticks();
    for (unsigned i = 0; i < n; ++i) insert(refs[i]);
    unsigned added = ticks()-begin;
    Enable();
    unsigned longest = 0, total = 0;
    for (unsigned i = 0; i < HEADS; ++i) {
        unsigned cnt = 0;
        for (unsigned p = heads[i]; p; p = block(p)->next) {
            if (++cnt > n) { ++failed; return; }
        }
        total += cnt;
        if (cnt > longest) longest = cnt;
    }
    if (total != n) ++failed;
    Disable();
#ifdef TRACE
    sections = peak = 0;
#endif
    begin = ticks();
#ifdef FIRST_ONLY
    if (detach(order[0]+8) != order[0]) ++failed;
#else
    for (unsigned i = 0; i < n; ++i)
        if (detach(order[i]+8) != order[i]) ++failed;
#endif
    unsigned removed = ticks()-begin;
    Enable();
    text("case"); field(n); field(mode); field(longest);
#ifdef TRACE
    (void)added; (void)removed;
    field(sections); field(peak);
#else
    field(added); field(removed);
#endif
    text("\n");
#ifdef FIRST_ONLY
    /* Drop all remaining links before repopulating the same fixture. */
    for (unsigned i = 0; i < HEADS; ++i) heads[i] = 0;
#endif
    for (unsigned i = 0; i < HEADS; ++i) if (heads[i]) ++failed;
    for (unsigned i = 0; i < n; ++i) {
        if (*(unsigned *)(refs[i]+8) != i ||
            block(refs[i])->pool_or_size != ((base+(i/12)*400)|1)) ++failed;
    }
}

static void compare(void)
{
    base = ((unsigned)backing_area + 7) & ~7u;
    int nest = SysBase->ThisTask->tc_TDNestCnt;
#ifdef SEMAPHORE
    InitSemaphore(&gate);
#endif
#ifdef FIRST_ONLY
    text("first");
#else
    text("layout");
#endif
    field(HEADS); field(STEP); field(sizeof(heads));
#ifdef SEMAPHORE
    field(sizeof(gate));
#elif STEP
    field(sizeof(paused));
#else
    field(0);
#endif
    field(base); text("\n");
#ifdef TRACE
    Disable();
    peak = 0;
    for (unsigned i = 0; i < 32; ++i) { lock(); unlock(); }
    Enable();
    text("empty"); field(peak); text("\n");
#endif
    for (unsigned i = 0; i < 3; ++i) {
        one(16,i);
        one(192,i);
        one(1000,i);
        one(5000,i);
    }
    if (nest != SysBase->ThisTask->tc_TDNestCnt) ++failed;
}
#endif
