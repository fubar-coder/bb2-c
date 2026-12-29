/* Successful paths of the revised design. The two families share the
   pool core, spares and offset arithmetic. Only a legacy header contributes
   to n here. The extra direct header never enters the size class.
   The DIRECT builds in direct.md progressively modify this prototype.
   UNTRACKED is diagnostic only. Both controls must free every object. */
#define HEADS 64
#define STEP 32
#define EMBED_CHAINS
#define block(p) ((ChainBlock *)(p))
static inline void lock(void) { Forbid(); }
static inline void unlock(void) { Permit(); }
#include "../global/links.h"
#undef block

/* Timed controls with valid arguments and a live library only. These
   omissions would violate the API in both checked and unchecked code. */
#ifndef SKIP_GUARDS
#define SKIP_GUARDS 0
#endif

typedef struct Direct {
    struct Direct *next;
    ULONG bytes;
    struct Direct *prev;
    ULONG reserved;
} Direct;
static Direct *individuals;
_Static_assert(sizeof(Direct) == 16 && (BYTES-12)/4 == 97, "revised layout");

/* Success leaves the pool protected through publication. A miss returns
   with task exclusion released, including when more() could not allocate. */
static inline __attribute__((always_inline)) void *claim(ULONG n, ULONG flags)
{
    unsigned type = flags & (MEMF_CHIP | MEMF_FAST);
    if ((flags & ~(MEMF_PUBLIC|MEMF_CLEAR|MEMF_CHIP|MEMF_FAST)) ||
        type == (MEMF_CHIP | MEMF_FAST)) return NULL;
    unsigned c = classify(n+1), id = c;
    Forbid();
    if (type == MEMF_CHIP || !active.available[id]) {
        id = more(c,type);
        if (!id) return NULL;
    }
    Ref base = active.available[id];
    Ref a = fast_take(&active,id);
    *(UBYTE *)(a+n) = (a-base)>>2;
    return address(a);
}

HOT_INLINE Ref owner(void *start, ULONG n)
{
    if (n >= 96) return 0;
    unsigned d = ((UBYTE *)start)[n];
    return d ? (Ref)start - 4*d : 0;
}

HOT_INLINE ULONG rounded(ULONG n)
{
#if DIRECT >= 2
    return (n < 96 ? n+8 : n+7) & ~7u;
#else
    return (n + (n < 96) + 7) & ~7u;
#endif
}

static void clear_payload(void *p, ULONG n)
{
    Permit();
    for (ULONG i = 0; i < n; ++i) ((UBYTE *)p)[i] = 0;
    Forbid();
}

#if DIRECT >= 3
#include "shared-take.h"
#else
static ULONG allocate(ULONG n, ULONG flags, int root)
{
    COUNT(1);
#ifdef TRAFFIC
    stats[7] += n;
#endif
    Frame *f = root ? global : top;
    if (!f || n > UINT32_MAX-15) failed();
    ULONG len = n+8;
    Block *b = len < 96 ? claim(len,flags) : NULL;
    if (b) {
        if (flags & MEMF_CLEAR) clear_payload(b+1,n);
    } else {
        b = obtain(rounded(len),flags);
        if (!b) failed();
        if (len < 96) ((UBYTE *)b)[len] = 0;
#if DIRECT
        /* A procedure-private direct block touches no shared state.
           A top-level localloc still uses the shared global table. */
        if (f != global) {
            b->len = len;
            b->next = f->first;
            f->first = b;
            goto ready;
        }
#endif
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
#if DIRECT
ready:
#endif
#ifdef TRAFFIC
    if (n == 521) *(ULONG *)((UBYTE *)(b+1)+12) = (ULONG)stats;
#endif
    return (ULONG)(b+1);
}
static ULONG BLITZ_ROUTINE take_local(ULONG n BL_REG(d0), ULONG flags BL_REG(d1))
{
    return allocate(n,flags,0);
}
static ULONG BLITZ_ROUTINE take_global(ULONG n BL_REG(d0), ULONG flags BL_REG(d1))
{
    return allocate(n,flags,1);
}
#endif
#if DIRECT != 5
BLITZ_THUNK_Z(localloc, take_local, "a0-a1");
BLITZ_THUNK_Z(globalloc, take_global, "a0-a1");
#endif

/* The program task owns the detached list. Only a slot return needs
   protection here. A global detach already holds task exclusion. */
static void release_slot_locked(Ref base, void *b)
{
    recycle(base,b);
}

#if DIRECT >= 4
static inline __attribute__((always_inline)) void release_block(Block *b, int locked)
{
    COUNT(2);
    ULONG len = b->len;
    if (len < 96) {
        unsigned d = ((UBYTE *)b)[len++];
        if (d) {
            if (!locked) Forbid();
            release_slot_locked((Ref)b-4*d,b);
            return;
        }
    }
    if (locked) Permit();
    give(b,(len+7)&~7u);
}
#else
static inline void release_block(Block *b, int locked)
{
    COUNT(2);
    ULONG len = b->len;
    Ref base = owner(b,len);
    if (base) {
        if (!locked) Forbid();
        release_slot_locked(base,b);
    } else {
        if (locked) Permit();
        give(b,rounded(len));
    }
}

#endif
static void release_private(Block *b)
{
    release_block(b,0);
}

#if DIRECT == 5
static void BLITZ_ROUTINE drop(Block *user BL_REG(a1), int root BL_REG(d0))
#else
static void drop(Block *user, int root)
#endif
{
    if (SKIP_GUARDS < 2 && !global) return;
    if (root || top == global) {
        Block *b = (Block *)detach((Ref)user);
        if (!b) { Permit(); failed(); }
        release_block(b,1);
    } else {
        Block **link = &top->first;
        while (*link && (Ref)*link != (Ref)user-8) link = &(*link)->next;
        Block *b = *link;
        if (!b) failed();
        *link = b->next;
        release_private(b);
    }
}

#if DIRECT < 3
static ULONG BLITZ_ROUTINE take_sized(ULONG n BL_REG(d0), ULONG flags BL_REG(d1))
{
    if (!live || !n || n > UINT32_MAX-sizeof(Direct)-7) return 0;
    void *p = n < 96 ? claim(n,flags) : NULL;
    if (p) {
        if (flags & MEMF_CLEAR) clear_payload(p,n);
    } else {
        ULONG bytes = sizeof(Direct) + rounded(n);
        Direct *d = obtain(bytes,flags);
        if (!d) return 0;
        d->bytes = bytes;
        p = d+1;
        if (n < 96) ((UBYTE *)p)[n] = 0;
#if UNTRACKED == 2
        return (ULONG)p;
#else
        Forbid();
#ifndef UNTRACKED
        d->next = individuals;
        d->prev = NULL;
        if (individuals) individuals->prev = d;
        individuals = d;
#endif
#endif
    }
    Permit();
    return (ULONG)p;
}

#endif
static void BLITZ_ROUTINE drop_sized(void *p BL_REG(a1), ULONG n BL_REG(d0))
{
    if (SKIP_GUARDS < 2 && (!live || !p)) return;
#if DIRECT >= 4
    if (n < 96) {
        unsigned d = ((UBYTE *)p)[n];
        if (d) {
            Forbid();
            release_slot_locked((Ref)p-4*d,p);
            return;
        }
    }
    Forbid();
    {
#else
    Ref base = owner(p,n);
#if UNTRACKED != 2
    Forbid();
#endif
    if (base) {
#if UNTRACKED == 2
        Forbid();
#endif
        release_slot_locked(base,p);
    } else {
#endif
        Direct *d = (Direct *)p-1;
#ifndef UNTRACKED
        if (d->prev) d->prev->next = d->next;
        else individuals = d->next;
        if (d->next) d->next->prev = d->prev;
#endif
#if UNTRACKED != 2
        Permit();
#endif
        give(d,d->bytes);
    }
}
#if DIRECT != 5
BLITZ_THUNK_Z(alloc_object, take_sized, "a0-a1");
#endif
BLITZ_THUNK(free_object, drop_sized, "d1/a0");

/* Called with all other clients stopped. The benchmark always releases
   its own sized allocations and checks for survivors at finalization. */
static void drain_global(void)
{
    global = NULL;
    for (unsigned i = 0; i < HEADS; ++i) {
        Block *b = (Block *)heads[i];
        heads[i] = 0;
        while (b) {
            Block *next = b->next;
            release_private(b);
            b = next;
        }
    }
    while (fast_count) give(address(fast_spare[--fast_count]),BYTES);
    if (chip_spare) give(address(chip_spare),BYTES);
    chip_spare = 0;
}
