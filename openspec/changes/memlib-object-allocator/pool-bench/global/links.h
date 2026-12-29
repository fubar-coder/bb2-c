/* Legacy global membership experiment only. lock/unlock supplied by the
   target or the deterministic host scheduler. Index from the address
   alone, never from a word preceding an unverified caller pointer. */
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t next, pool_or_size;
} ChainBlock;
#ifndef EMBED_CHAINS
typedef ChainBlock Block;
#endif
_Static_assert(sizeof(ChainBlock) == 8, "existing header");
_Static_assert(HEADS > 0 && (HEADS & (HEADS-1)) == 0, "power of two");

static uint32_t heads[HEADS];
#if STEP
typedef struct Cursor Cursor;
struct Cursor {
    uint32_t *link;
    Cursor *next, **prev;
};
static Cursor *paused;
/* A suspended search always points at a live link. If another task
   removes the link's owner, redirect affected searches to the link
   that now contains its successor. No version rollover or retries. */
#ifdef EMBED_CHAINS
/* Keep registration and removal together in the combined library.
   The cursor remains on the caller's stack until removal completes. */
static __attribute__((noipa)) void pause_at(Cursor *c, uint32_t *link)
#else
static inline void pause_at(Cursor *c, uint32_t *link)
#endif
{
    c->link = link;
    c->prev = &paused;
    c->next = paused;
    if (paused) paused->prev = &c->next;
    paused = c;
#ifdef INTERLEAVE
    wake_worker();
#endif
    unlock();
    lock();
    if (c->next) c->next->prev = c->prev;
    *c->prev = c->next;
}
#endif

static inline unsigned index_of(uint32_t p)
{
    unsigned v = p >> 5;
#ifndef SIMPLE
    v ^= v >> 6;
#endif
    return v & (HEADS - 1);
}

#ifndef EMBED_CHAINS
static __attribute__((noipa)) void insert(uint32_t p)
{
    uint32_t *h = &heads[index_of(p)];
    lock();
    block(p)->next = *h;
    *h = p;
    unlock();
}
#endif

/* Return the validated header to the caller, which now owns it.
   EMBED_CHAINS leaves exclusion held even on a miss. The combined
   allocator can return the slot in the same section as the unlink. */
static __attribute__((noipa)) uint32_t detach(uint32_t payload)
{
    uint32_t wanted = payload - 8;
    uint32_t *link = &heads[index_of(wanted)];
    lock();
#if STEP
    unsigned left = STEP;
#endif
    while (*link && *link != wanted) {
        link = &block(*link)->next;
#if STEP
        if (!--left) {
            Cursor c;
            pause_at(&c,link);
            link = c.link;
            left = STEP;
        }
#endif
    }
    uint32_t hit = *link;
    if (hit) {
        ChainBlock *b = block(hit);
        *link = b->next;
#if STEP
        for (Cursor *c = paused; c; c = c->next)
            if (c->link == &b->next) c->link = link;
#endif
    }
#ifndef EMBED_CHAINS
    unlock();
#endif
    return hit;
}
