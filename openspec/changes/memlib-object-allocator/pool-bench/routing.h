/* Comparison of sized MEMF_PUBLIC allocations. The caller supplies
   valid, positive sizes and releases them with the same byte count.
   The file batches allocate everything before freeing anything. The
   fragmentation and alternating-class cases interleave calls. */
#if HEADER == 16
#include "fast.h"
#else
#define fast_take(s, id) take_slot(s, id, 0)
#define fast_return release_slot
#endif

typedef struct {
    Ref next, bytes;
#ifdef DOUBLY
    Ref prev, reserved;
#endif
} Direct;

static Ref direct_head, fast_spare[2], chip_spare;
static unsigned fast_count;
#ifdef PAGE_INDEX
static Ref owners[128];
#endif
#ifdef FIXED_TAIL
enum { EXTRA = 1 };
_Static_assert(sizeof(State) == 8*(2*CLASS_COUNT+1) && HEADER == 16 &&
               (AREA == 384 || AREA == 192),
               "variant A without pool cache");
#else
enum { EXTRA = 0 };
#endif
_Static_assert(sizeof(Direct) % 8 == 0, "direct alignment");

static inline unsigned class_for(unsigned n)
{
    static const uint8_t classes[24] = {
        1, 1, 1, 2, 3, 3, 4, 4, 5, 5, 5, 5,
        6, 6, 6, 6,
#ifdef MID_WIDTH
        7, MID_WIDTH >= 72 ? 7 : 8, MID_WIDTH >= 76 ? 7 : 8,
        MID_WIDTH >= 80 ? 7 : 8, MID_WIDTH >= 84 ? 7 : 8,
        MID_WIDTH >= 88 ? 7 : 8, MID_WIDTH >= 92 ? 7 : 8, 8
#else
        7, 7, 7, 7, 7, 7, 7, 7
#endif
    };
    return classes[(n - 1) >> 2];
}

static inline int has_byte(unsigned n)
{
#ifdef PADDING_TAIL
    return n <= 96 && (n & 7) && n != 12;
#else
    (void)n;
    return EXTRA;
#endif
}

static Ref individual(unsigned n)
{
    unsigned total = (n + EXTRA + sizeof(Direct) + 7) & ~7u;
    Direct *d = AllocMem(total, MEMF_PUBLIC);
    if (!d) return 0;
    Ref addr = (Ref)(d + 1);
    d->bytes = total;
    if (has_byte(n)) *(uint8_t *)address(addr+n) = 0;
    Forbid();
    d->next = direct_head;
#ifdef DOUBLY
    d->prev = 0;
    if (direct_head) ((Direct *)address(direct_head))->prev = (Ref)d;
#endif
    direct_head = (Ref)d;
    Permit();
    return addr;
}

/* Called with task exclusion held. */
static void free_individual(Ref addr)
{
    Direct *d = (Direct *)address(addr) - 1;
#ifdef DOUBLY
    if (d->prev) ((Direct *)address(d->prev))->next = d->next;
    else direct_head = d->next;
    if (d->next) ((Direct *)address(d->next))->prev = d->prev;
#else
    Ref *link = &direct_head;
    while (*link && *link != (Ref)d)
        link = &((Direct *)address(*link))->next;
    if (!*link) { ++failed; Permit(); return; }
    *link = d->next;
#endif
    Permit();
    FreeMem(d, d->bytes);
}

static inline void join(State *s, Ref base)
{
    attach_pool(s,base,0);
#ifdef PAGE_INDEX
    owners[(base >> 8) & 127] = base;
#endif
}

#ifdef POLICY
#include "geometry.h"
#else
static inline void reuse(State *s, Ref base, unsigned id)
{
#if defined(FRAGMENT) || (defined(GEOMETRY) && !defined(CORPUS))
    if (pool(base)->meta.id != id) format_pool(s,base,id);
#else
    (void)id;
#endif
    join(s,base);
}
#endif

#ifdef GEOMETRY
static inline void return_storage(Ref base)
{
#ifdef POLICY
    FreeMem(address(base),HEADER + slot_area(base));
#else
    FreeMem(address(base),BYTES);
#endif
}
#else
/* Keep the original timing harness's Exec calls at their call sites. */
#define return_storage(base) FreeMem(address(base),BYTES)
#endif

static Ref get_object(State *s, Ref unused, Ref n)
{
    (void)unused;
    if (!n || n > UINT32_MAX - EXTRA - sizeof(Direct) - 7) return 0;
    if (n > CUTOFF - EXTRA) return individual(n);
    unsigned c = class_for(n+EXTRA);
    unsigned id = c;
    Forbid();
    if (!s->available[id]) {
#ifdef POLICY
        /* On Chip-only machines an existing slot needs no size decision.
           A Fast spare must still get first refusal when one exists. */
        if (!fast_count && s->available[c+CLASS_COUNT]) {
            id = c+CLASS_COUNT;
        } else {
            id = obtain_pool(s,c);
            if (!id) return individual(n);
        }
#else
        if (fast_count) {
            reuse(s,fast_spare[--fast_count],id);
        } else {
            id += CLASS_COUNT;
            if (!s->available[id]) {
                if (chip_spare) {
                    reuse(s,chip_spare,id);
                    chip_spare = 0;
                } else {
                    Permit();
                    Ref base = (Ref)AllocMem(BYTES,MEMF_PUBLIC);
                    if (!base) return individual(n);
                    id = c + ((TypeOfMem(address(base)) & MEMF_CHIP) ? CLASS_COUNT : 0);
                    format_pool(s,base,id);
                    Forbid();
                    join(s,base);
                }
            }
        }
#endif
    }
    Ref base = s->available[id];
    Ref a = fast_take(s,id);
    if (has_byte(n)) *(uint8_t *)address(a+n) = (a-base) >> 2;
#ifndef FIXED_TAIL
    else s->cache[c] = base;
#endif
    Permit();
    return a;
}

#ifndef FIXED_TAIL
static inline Ref lookup(State *s, Ref a, unsigned n)
{
    if (n > 96) return 0;
    unsigned c = class_for(n);
    Ref p = s->cache[c];
    if (p && a-p-HEADER < AREA) return p;
#ifdef PAGE_INDEX
    unsigned i = (a-HEADER) >> 8;
    for (unsigned j = 0; j < 3; ++j) {
        p = owners[(i-j) & 127];
        if (p && a-p-HEADER < AREA) return s->cache[c] = p;
    }
#endif
    return find_pool(s,a,c);
}
#endif

static Ref put_object(State *s, Ref a, Ref n)
{
    Forbid();
    Ref base;
#ifndef FIXED_TAIL
    if (!has_byte(n)) {
        base = lookup(s,a,n);
    } else
#endif
    {
        unsigned d = *(const uint8_t *)address(a+n);
        base = d ? a - (d << 2) : 0;
    }
    if (!base) {
        free_individual(a);
        return 0;
    }
    Ref dead = fast_return(s,base,a);
    if (dead) {
#ifdef PAGE_INDEX
        unsigned page = (dead >> 8) & 127;
        if (owners[page] == dead) owners[page] = 0;
#endif
#if HEADER == 8
        unsigned id = slot(pool(dead)->first)->meta.id;
#else
        unsigned id = pool(dead)->meta.id;
#endif
        if (id > CLASS_COUNT && !chip_spare) {
            chip_spare = dead;
            dead = 0;
        } else if (id <= CLASS_COUNT && fast_count < 2) {
            fast_spare[fast_count++] = dead;
            dead = 0;
        }
    }
    Permit();
    if (dead) return_storage(dead);
    return 0;
}

static void drain(void)
{
    while (fast_count) return_storage(fast_spare[--fast_count]);
    if (chip_spare) return_storage(chip_spare);
    chip_spare = 0;
}
