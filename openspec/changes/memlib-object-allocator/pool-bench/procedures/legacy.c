/* Experimental legacy entry points for the procedure benchmark only.
   The compiler and all client libraries are unchanged. Link this instead
   of memlib.c in a private copy of acidlibs. REVISED also supplies
   the sized entries for the standalone comparison. No debugging,
   error recovery or calls from other tasks in these tests. */
#include "declarations.h"
#include "pool.h"
#include "fast.h"
#include <stddef.h>

enum { K = 8, BYTES = HEADER + AREA };
typedef struct memblock Block;
typedef struct memlist Frame;
typedef struct Bucket {
    struct Bucket *up;
    Frame list[K];
} Bucket;
_Static_assert(sizeof(Bucket) == 68 && sizeof(Block) == 8 && BYTES == 400,
               "memlib experiment layout");
static Frame *top, *last, *global;
static State active;
static Ref fast_spare[2], chip_spare;
static unsigned fast_count;
#ifdef REVISED
static unsigned live;
#endif

#ifdef TRAFFIC
/* Same order as the instrumented current memlib in the build script. */
static ULONG stats[8];
#define COUNT(i) (++stats[i])
#else
#define COUNT(i) ((void)0)
#endif

static __attribute__((noreturn,used)) void failed(void)
{
    BLITZ_RUNERR("memlib benchmark failed");
    __builtin_unreachable();
}

#if DIRECT >= 2
#define HOT_INLINE static inline __attribute__((always_inline))
#else
#define HOT_INLINE static inline
#endif

HOT_INLINE void *obtain(ULONG bytes, ULONG flags)
{
    COUNT(4);
    return AllocMem(bytes,flags);
}

HOT_INLINE void give(void *p, ULONG bytes)
{
    COUNT(6);
    FreeMem(p,bytes);
}

/* Retain the current eight-entry buckets and one spare bucket.
   Only the program enters and leaves procedures. */
static inline Bucket *full_bucket(Frame *end)
{
    return (Bucket *)((UBYTE *)end - offsetof(Bucket,list[K-1]));
}

static void BLITZ_ROUTINE enter(void)
{
    COUNT(0);
#ifndef PRIVATE_FRAMES
    Forbid();
#endif
    Frame *f;
    if (top == last) {
#ifdef REVISED
        if (!live) failed();
#endif
        Bucket *b = top ? full_bucket(top)->up : NULL;
        if (!b) {
#ifndef PRIVATE_FRAMES
            Permit();
#endif
            b = obtain(sizeof *b,MEMF_PUBLIC);
            if (!b) failed();
            b->up = NULL;
#ifndef PRIVATE_FRAMES
            Forbid();
#endif
            if (top) full_bucket(top)->up = b;
        }
        f = b->list;
        last = f+K-1;
#ifdef REVISED
        if (!top) global = f;
#endif
    } else {
        f = top+1;
    }
    f->next = top;
    f->first = NULL;
    top = f;
#ifndef PRIVATE_FRAMES
    Permit();
#endif
}
BLITZ_THUNK(newmem, enter, "d0-d1");

static inline unsigned classify(unsigned bytes)
{
    static const UBYTE widths[24] = {
        1,1,1,2, 3,3,4,4, 5,5,5,5, 6,6,6,6, 7,7,7,7,7,7,7,7
    };
    return widths[(bytes-1)>>2];
}

/* Entry with task exclusion held, no matching non-Chip slot.
   On failure the caller falls through to a direct allocation. */
#ifdef REVISED
static unsigned fresh_pool(unsigned c, unsigned type)
#else
static inline __attribute__((always_inline)) unsigned fresh_pool(unsigned c, unsigned type)
#endif
{
    Permit();
    Ref p = (Ref)obtain(BYTES,MEMF_PUBLIC | type);
    if (!p) return 0;
    COUNT(5);
    /* Preserve the measured 68000 instruction sequence in each build. */
#ifdef REVISED
    unsigned id = c + ((TypeOfMem(address(p)) & MEMF_CHIP) ? 7 : 0);
#else
    unsigned id = c;
    if (TypeOfMem(address(p)) & MEMF_CHIP) id += 7;
#endif
    format_pool(&active,p,id);
    Forbid();
    attach_pool(&active,p,0);
    return id;
}

#ifdef FAST_SCOPE
static inline __attribute__((always_inline)) unsigned more(unsigned c, unsigned type)
#else
static unsigned more(unsigned c, unsigned type)
#endif
{
    Ref p;
    unsigned id = c;
    if (type != MEMF_CHIP && fast_count) {
        p = fast_spare[--fast_count];
    } else if (type != MEMF_FAST && active.available[c+7]) {
        return c+7;
    } else if (type != MEMF_FAST && chip_spare) {
        id += 7;
        p = chip_spare;
        chip_spare = 0;
    } else {
        return fresh_pool(c,type);
    }
    if (pool(p)->meta.id != id) format_pool(&active,p,id);
#ifdef FAST_SCOPE
    /* No available pool of this class and type. Both links are clear
       on entry to the reserve, so only the class head needs updating. */
    active.available[id] = p;
#else
    attach_pool(&active,p,0);
#endif
    return id;
}

/* Return a slot with task exclusion held. Leave with it released. */
static inline __attribute__((always_inline)) void recycle(Ref dead, void *b)
{
#ifdef FAST_SCOPE
    Pool *p = pool(dead);
    if (p->meta.used == 1 && !p->meta.prev && !p->next) {
        /* Last live object in the only available pool of this class.
           All classes hold at least four objects, so it cannot be full. */
        active.available[p->meta.id] = 0;
        slot((Ref)b)->next = p->first;
        p->first = (Ref)b;
        p->meta.used = 0;
    } else {
        dead = fast_return(&active,dead,(Ref)b);
        /* General removal may leave old links in a detached pool. */
        if (dead) {
            p->meta.prev = 0;
            p->next = 0;
        }
    }
#else
    dead = fast_return(&active,dead,(Ref)b);
#endif
    if (dead) {
        if (pool(dead)->meta.id > 7) {
            if (!chip_spare) {
                chip_spare = dead;
                dead = 0;
            }
        } else if (fast_count < 2) {
            fast_spare[fast_count++] = dead;
            dead = 0;
        }
    }
    Permit();
    if (dead) give(address(dead),BYTES);
}

#ifdef REVISED
#include "revised.h"
#else
static ULONG allocate(ULONG n, ULONG flags, int root)
{
    COUNT(1);
#ifdef TRAFFIC
    stats[7] += n;
#endif
    if (!n || n > 0xfffffff0UL) failed();
    unsigned bytes = n+8;
    Block *b;
    unsigned type = flags & (MEMF_CHIP | MEMF_FAST);
    if (bytes <= 96 && !(flags & ~(MEMF_PUBLIC|MEMF_CLEAR|MEMF_CHIP|MEMF_FAST)) &&
        type != (MEMF_CHIP | MEMF_FAST)) {
        unsigned c = classify(bytes);
        unsigned id = c;
        Forbid();
        if (type == MEMF_CHIP || !active.available[id]) {
            id = more(c,type);
            if (!id) goto direct;
        }
        Ref p = active.available[id];
        b = address(fast_take(&active,id));
        b->len = p | 1;
        if (flags & MEMF_CLEAR) {
            Permit();
            for (ULONG i = 0; i < n; ++i) ((UBYTE *)(b+1))[i] = 0;
            Forbid();
        }
    } else {
direct:
        bytes = (bytes+7) & ~7u;
        b = obtain(bytes,flags);
        if (!b) failed();
        b->len = bytes;
        Forbid();
    }
    Frame *f = root ? global : top;
    b->next = f->first;
    f->first = b;
    Permit();
#ifdef TRAFFIC
    /* MaxLen meter$=512 leaves bytes 12..15 of this payload untouched. */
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
BLITZ_THUNK_Z(localloc, take_local, "a0-a1");
BLITZ_THUNK_Z(globalloc, take_global, "a0-a1");

/* The list no longer owns b. Enter with Forbid held and leave with it
   released. The next pointer is overwritten when the slot is returned. */
#ifdef FAST_SCOPE
static inline __attribute__((always_inline)) void release(Block *b)
#else
static void release(Block *b)
#endif
{
    COUNT(2);
    ULONG tag = b->len;
    if (!(tag & 1)) {
        Permit();
        give(b,tag);
        return;
    }
    recycle(tag & ~1u,b);
}

static void drop(Block *user, int root)
{
    Forbid();
    Block **link = &(root ? global : top)->first;
    while (*link && *link != user-1) link = &(*link)->next;
    Block *b = *link;
    if (!b) { Permit(); failed(); }
    *link = b->next;
    release(b);
}
#endif
#if DIRECT == 5
BLITZ_THUNK_PRE(locfree, drop, "d1/a0", "moveq #0,d0");
BLITZ_THUNK_PRE(globfree, drop, "d1/a0", "moveq #1,d0");
#else
static void BLITZ_ROUTINE drop_local(Block *user BL_REG(a1)) { drop(user,0); }
static void BLITZ_ROUTINE drop_global(Block *user BL_REG(a1)) { drop(user,1); }
BLITZ_THUNK(locfree, drop_local, "d1/a0");
BLITZ_THUNK(globfree, drop_global, "d1/a0");
#endif

static LONG BLITZ_ROUTINE leave(void)
{
#ifdef PRIVATE_FRAMES
    /* Only the owner may pop a frame or unwind the local stack.
       Final cleanup takes place after all other users have stopped. */
    Frame *f = top;
    if (!f) return 0;
#else
    Forbid();
    Frame *f = top;
    if (!f) { Permit(); return 0; }
#endif
    COUNT(3);
    top = f->next;
    Block *b = f->first;
    Bucket *empty = NULL, *spare = NULL;
    if (f == last-(K-1)) {
        Bucket *bucket = (Bucket *)((UBYTE *)f - offsetof(Bucket,list));
        last = top;
        spare = bucket->up;
        bucket->up = NULL;
        if (!top) empty = bucket;
    }
#ifdef PRIVATE_FRAMES
    if (spare) give(spare,sizeof *spare);
    if (empty) give(empty,sizeof *empty);
#endif
#ifdef REVISED
    if (empty) drain_global();
    while (b) {
        Block *next = b->next;
#if DIRECT == 6
        /* Inline the length check but share slot return with explicit frees. */
        release_block(b,0);
#else
        COUNT(2);
        Ref base = owner(b,b->len);
        if (base) {
            Forbid();
            recycle(base,b);
        } else {
            give(b,rounded(b->len));
        }
#endif
        b = next;
    }
    return -1;
#elif defined(FAST_SCOPE)
#ifdef PRIVATE_FRAMES
    if (!b) return -1;
    Forbid();
#else
    /* With no bucket to return, detach the frame and release its first
       block under one lock. Always drop protection between blocks. */
    if (spare || empty) {
        Permit();
        if (spare) give(spare,sizeof *spare);
        if (empty) give(empty,sizeof *empty);
        if (!b) return -1;
        Forbid();
    }
    if (!b) { Permit(); return -1; }
#endif
    for (;;) {
        Block *next = b->next;
        release(b);
        if (!next) return -1;
        b = next;
        Forbid();
    }
#else
    Permit();
    if (spare) give(spare,sizeof *spare);
    if (empty) give(empty,sizeof *empty);
    while (b) {
        Block *next = b->next;
        Forbid();
        release(b);
        b = next;
    }
    return -1;
#endif
}
BLITZ_THUNK_Z(freelast, leave, "d0");

static void BLITZ_ROUTINE finish(void)
{
    while (top) leave();
#ifdef REVISED
    if (individuals || paused) failed();
    live = 0;
#else
    while (fast_count) give(address(fast_spare[--fast_count]),BYTES);
    if (chip_spare) give(address(chip_spare),BYTES);
    chip_spare = 0;
    global = NULL;
#endif
    for (unsigned id = 1; id <= 14; ++id)
        if (active.full[id] || active.available[id]) failed();
}
BLITZ_THUNK(memlib_codefinit, finish, "d0-d1/a0-a1");

static ULONG BLITZ_ROUTINE start(void)
{
#ifdef REVISED
    live = 1;
#endif
    enter();
    global = top;
    return (ULONG)membase;
}
BLITZ_THUNK(memlib_codeinit, start, "d1/a0-a1");
BLITZ_ASM_BLOCK(membase,
"   .globl  _membase\n"
"_membase:\n"
"   bra.w   _localloc\n"
"   bra.w   _locfree\n"
"   bra.w   _globalloc\n"
"   bra.w   _globfree\n"
#ifdef REVISED
"   bra.w   _alloc_object\n"
"   bra.w   _free_object\n"
#endif
);
