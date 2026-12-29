/* Host-only shadow model. No Amiga headers or emulated OS calls. */
#include "pool.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(NDEBUG) || UINTPTR_MAX <= UINT32_MAX
#error The test uses assertions and the 64-bit host arena adapter.
#endif

enum { BLOCKS = 112, GAP = HEADER + AREA + 12, SLOTS = AREA / 12, LIMIT = BLOCKS * SLOTS };
unsigned char *arena;
static State state;
static struct Record {
    unsigned id, count;
    unsigned char live[SLOTS];
    Ref stamp[SLOTS];
} rec[BLOCKS];
static struct Object {
    Ref base, addr;
} active[LIMIT];

static unsigned nlive, high, seed = 0x14591460, calls, checks, full, detached;
static unsigned random_u32(void)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static Ref base_of(unsigned n) { return 8 + n * GAP; }

static struct Record *record(Ref p)
{
    unsigned n = (p - 8) / GAP;
    assert(n < BLOCKS && base_of(n) == p);
    return &rec[n];
}

static void check_slot(Ref a, unsigned bytes, Ref stamp)
{
    for (unsigned j = 0; j < bytes; j += 4)
        assert(*(Ref *)address(a+j) == (stamp ^ j));
}

static unsigned slot_number(Ref base, Ref addr, unsigned step)
{
    unsigned off = addr - base - HEADER;
    assert(off < AREA && off % step == 0);
    return off / step;
}

static void verify(void)
{
    unsigned char seen[BLOCKS] = {0};
    unsigned total = 0;
    for (unsigned id = 1; id <= 14; ++id) {
        unsigned c = size_class(id), step = stride[c], cap = AREA / step;
        for (unsigned isfull = 0; isfull < 2; ++isfull) {
            Ref prev = 0;
            for (Ref p = isfull ? state.full[id] : state.available[id]; p; p = next_pool(p)) {
                struct Record *r = record(p);
                assert(!seen[r-rec]++ && r->id == id);
                assert(r->count && r->count <= cap && (r->count == cap) == isfull);
                Pool *h = pool(p);
#if HEADER == 8
                unsigned tag = (h->next & 3) | ((h->first & 3) << 2);
                assert(tag == (isfull ? id : 0));
                if (isfull) {
                    assert((h->first & ~3u) == prev);
                } else {
                    slot_number(p, h->first, step);
                    Meta *m = &slot(h->first)->meta;
                    assert(m->used == r->count && m->id == id && m->prev == prev);
                }
#else
                assert(h->meta.used == r->count && h->meta.id == id && h->meta.prev == prev);
                assert((h->first == 0) == isfull);
#endif
                unsigned count = 0;
                unsigned char occupied[SLOTS];
                memcpy(occupied, r->live, cap);
                for (Ref a = isfull ? 0 : h->first; a; a = slot(a)->next) {
                    unsigned j = slot_number(p, a, step);
                    assert(!occupied[j]);
                    occupied[j] = 1;
                    ++count;
                }
                assert(count + r->count == cap);
                for (unsigned j = 0; j < cap; ++j) {
                    assert(occupied[j]);
                    if (r->live[j])
                        check_slot(p + HEADER + step*j, step, r->stamp[j]);
                }
                total += r->count;
                prev = p;
            }
        }
        if (state.cache[c]) {
            struct Record *r = record(state.cache[c]);
            assert(r->count && size_class(r->id) == c);
        }
    }
    for (unsigned i = 0; i < BLOCKS; ++i) {
        assert(seen[i] == (rec[i].count != 0));
        for (unsigned j = HEADER + AREA; j < GAP; ++j)
            assert(arena[base_of(i)+j] == 0xa5);
    }
    assert(total == nlive);
    ++checks;
}

static int take(unsigned id)
{
    Ref p = state.available[id];
    if (!p) {
        unsigned i = 0;
        while (i < BLOCKS && rec[i].count) ++i;
        if (i == BLOCKS) return 0;
        p = base_of(i);
        if (rec[i].id != id)
            format_pool(&state, p, id);
        attach_pool(&state, p, 0);
        rec[i].id = id;
    }
    struct Record *r = record(p);
    unsigned step = stride[size_class(id)];
    Ref a = take_slot(&state, id, 0);
    unsigned j = slot_number(p, a, step);
    assert(r->id == id && !r->live[j]);
    assert(!(a & 3) && ((p | step) & 7 || !(a & 7)));
    r->live[j] = 1;
    if (++r->count == AREA/step) ++full;
    r->stamp[j] = random_u32();
    for (unsigned k = 0; k < step; k += 4)
        *(Ref *)address(a+k) = r->stamp[j] ^ k;
    assert(nlive < LIMIT);
    active[nlive++] = (struct Object){p, a};
    if (nlive > high) high = nlive;
    ++calls;
    return 1;
}

static void drop(unsigned i)
{
    struct Object obj = active[i];
    active[i] = active[--nlive];
    struct Record *r = record(obj.base);
    unsigned c = size_class(r->id), step = stride[c];
    unsigned j = slot_number(obj.base, obj.addr, step);
    assert(r->live[j]);
    check_slot(obj.addr, step, r->stamp[j]);
    if (random_u32() & 1)
        assert(find_pool(&state, obj.addr, c) == obj.base);
    Ref empty = release_slot(&state, obj.base, obj.addr);
    r->live[j] = 0;
    --r->count;
    assert(empty == (r->count ? 0 : obj.base));
    if (empty) {
        assert(state.cache[c] != empty);
        ++detached;
    }
    ++calls;
}

int main(void)
{
    arena = malloc(8 + BLOCKS * GAP);
    assert(arena);
    memset(arena, 0xa5, 8 + BLOCKS * GAP);
    for (unsigned id = 1; id <= 14; ++id) {
        unsigned n = AREA / stride[size_class(id)];
        for (unsigned i = 0; i < 4*n; ++i) {
            int ok = take(id);
            assert(ok);
            verify();
        }
        while (nlive) {
            drop(random_u32() % nlive);
            verify();
        }
    }
    for (unsigned round = 0; round < 100; ++round) {
        for (unsigned i = 0; i < 10000; ++i) {
            if ((nlive && random_u32() % 100 < (i < 5000 ? 32u : 56u)) ||
                !take(1 + random_u32() % 14))
                drop(random_u32() % nlive);
            if (!(i % 101)) {
                verify();
                assert(!find_pool(&state, 4, 1 + random_u32() % 7));
            }
        }
        while (nlive) drop(nlive-1);
        verify();
    }
    free(arena);
    printf("header %u, area %u, %u calls, %u checks, %u full, %u detached, peak %u\n",
           HEADER, AREA, calls, checks, full, detached, high);
}
