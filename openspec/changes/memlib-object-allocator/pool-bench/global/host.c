/* Deterministically switch at Permit, including while a predecessor is
   about to be retired. Ref values are byte offsets on the host. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static int held;
static void switch_task(void);
static inline void lock(void) { assert(!held); held = 1; }
static inline void unlock(void) { assert(held); held = 0; switch_task(); }
static _Alignas(8) unsigned char store[8*65536];
static unsigned accesses;
#define block(p) ((Block *)checked(p))
static void *checked(uint32_t p)
{
    assert(held && p && p < sizeof store && !(p & 7));
    ++accesses;
    return store + p;
}
#include "links.h"

enum { LIMIT = 5000 };
static uint32_t ids[LIMIT];
static unsigned char live[LIMIT], seen[LIMIT];
static unsigned count;
static unsigned seed = 391;
static unsigned draw(void)
{
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}
static void add(unsigned i)
{
    assert(!live[i]);
    Block *b = (Block *)(store+ids[i]);
    b->pool_or_size = (i&1) ? 0x12340001u : 104;
    insert(ids[i]);
    live[i] = 1;
    ++count;
}
static void remove_id(unsigned i)
{
    assert(live[i]);
    unsigned p = ids[i];
    assert(detach(p+8) == p);
    Block *b = (Block *)(store+p);
    assert(b->pool_or_size == ((i&1) ? 0x12340001u : 104));
    memset(b,0xff,sizeof *b);
    live[i] = 0;
    --count;
}
static void verify(void)
{
    assert(!held);
    unsigned found = 0;
    memset(seen,0,sizeof seen);
    for (unsigned h = 0; h < HEADS; ++h) {
        for (unsigned p = heads[h]; p; p = ((Block *)(store+p))->next) {
            unsigned i = (p-8)/8;
            assert(i < LIMIT && live[i] && !seen[i] && index_of(p) == h);
            seen[i] = 1;
            ++found;
        }
    }
    assert(count == found && !memcmp(seen,live,sizeof live));
#if STEP
    assert(!paused);
#endif
}
#if STEP
static unsigned stage, victim, nested, switches;
#endif
static void switch_task(void)
{
#if STEP
    if (!paused || !stage) return;
    ++switches;
    if (stage == 1) {
        stage = 2;
        /* Start another long scan and let it pause on the same link. */
        assert(detach(0x70000000u+8) == 0);
        stage = 0;
    } else if (stage == 2) {
        stage = 0;
        assert(paused->next);
        assert(paused->link == paused->next->link);
        assert(paused->link == (uint32_t *)(store+ids[victim]));
        remove_id(victim);
        if (nested) {
            /* Reuse a removed link and prepend while both lookups wait. */
            add(victim);
        }
    }
#endif
}

int main(void)
{
    for (unsigned i = 0; i < LIMIT; ++i) ids[i] = 8*i+8;
    for (unsigned i = 0; i < LIMIT; ++i) add(i);
    verify();
    /* Never dereference a foreign address. */
    assert(!detach(1) && !detach(8) && !detach(0xf0000080u));
    for (unsigned i = 0; i < LIMIT; ++i) remove_id(i);
#if STEP
    assert(index_of(0x70000000u) == 0);
    for (nested=0; nested<2; ++nested) {
        unsigned n=0;
        for (unsigned i=0; i<LIMIT; ++i) {
            if (index_of(ids[i]) == 0) { add(i); ++n; }
        }
        assert(n > STEP);
        unsigned p = heads[0];
        for (unsigned j = 1; j < STEP; ++j) p = ((Block *)(store+p))->next;
        victim = (p-8)/8;
        stage = 1;
        unsigned last = 0;
        while (!live[last]) ++last;
        remove_id(last);
        assert(!stage && !paused);
        verify();
        for (unsigned j=0; j<LIMIT; ++j) if (live[j]) remove_id(j);
    }
    assert(switches == 4);
#endif
    for (unsigned k = 0; k < 50000; ++k) {
        unsigned i = draw()%LIMIT;
        if (live[i]) {
            remove_id(i);
            assert(!detach(ids[i]+8));
        } else add(i);
        if (k%499==0) verify();
    }
    for (unsigned i=0; i<LIMIT; ++i) if (live[i]) remove_id(i);
    verify();
#if HEADS == 64
    /* A direct legacy payload of 2072 takes 2080 bytes. The two
       groups of six bits used by the hash cancel at this stride. */
    for (unsigned i = 0; i < 64; ++i) {
        unsigned p = 0x20000 + i * 2080;
        assert(!index_of(p));
        ((Block *)(store+p))->pool_or_size = 2080;
        insert(p);
    }
    for (unsigned i = 0; i < 64; ++i) {
        unsigned p = 0x20000 + i * 2080;
        assert(detach(p+8) == p);
    }
    verify();
#endif
    printf("heads %d step %d accesses %u ok\n",HEADS,STEP,accesses);
}
