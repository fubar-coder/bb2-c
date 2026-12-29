#include "pool.h"

#ifndef SWEEP
const
#endif
uint16_t stride[CLASS_COUNT+1] = {0, 12, 16, 24, 32, 48, 64,
#ifdef MID_WIDTH
    MID_WIDTH,
#endif
#if CUTOFF == 96
    96,
#endif
};
#if HEADER == 8
static const uint16_t capacity[8] = {0, 32, 24, 16, 12, 8, 6, 4};

/* An available pool keeps its second link and counters in the last
   slot it will allocate. A full pool encodes its id in two links. */
static inline Meta *meta(Pool *p) { return &slot(p->first)->meta; }
static inline unsigned full_id(Pool *p) {
    return (p->next & 3) | ((p->first & 3) << 2);
}
static inline void full_prev(Pool *p, Ref prev, unsigned id) {
    p->first = prev | (id >> 2);
}
static inline void full_next(Pool *p, Ref next, unsigned id) {
    p->next = next | (id & 3);
}
#else
static inline Meta *meta(Pool *p) { return &p->meta; }
static inline unsigned full_id(Pool *p) { return p->first ? 0 : p->meta.id; }
static inline void full_prev(Pool *p, Ref prev, unsigned id) {
    (void)id;
    p->meta.prev = prev;
}
static inline void full_next(Pool *p, Ref next, unsigned id) {
    (void)id;
    p->next = next;
}
#endif

/* Caller owns the backing memory. No allocation, clearing or Exec here. */
#ifdef POLICY
Ref format_pool(Ref base, unsigned id, unsigned area)
{
#else
Ref format_pool(State *state, Ref base, Ref id)
{
    (void)state;
#if defined(MID_WIDTH)
    /* A uniform backing size can leave a tail shorter than one slot. */
    const unsigned area = size_class(id) == 7 ? AREA / MID_WIDTH * MID_WIDTH : AREA;
#else
    const unsigned area = AREA;
#endif
#endif
    Pool *p = pool(base);
    unsigned step = stride[size_class(id)];
    Ref first = base + HEADER, next = 0;
    for (Ref s = first + area; s != first; ) {
        s -= step;
        slot(s)->next = next;
        next = s;
    }
    p->next = 0;
    p->first = first;
#ifdef POLICY
    *meta(p) = (Meta){0, 0, id, area >> 3};
#else
    *meta(p) = (Meta){0, 0, id};
#endif
    return base;
}

static inline void push_available(State *state, Ref base, Pool *p, Meta *m)
{
    Ref head = state->available[m->id];
    p->next = head;
    m->prev = 0;
    if (head)
        meta(pool(head))->prev = base;
    state->available[m->id] = base;
}

Ref attach_pool(State *state, Ref base, Ref unused)
{
    (void)unused;
    Pool *p = pool(base);
    push_available(state, base, p, meta(p));
    return base;
}

/* The caller has selected a nonempty available list. */
Ref take_slot(State *state, Ref id, Ref unused)
{
    (void)unused;
    Ref base = state->available[id];
    Pool *p = pool(base);
    Ref first = p->first;
    Ref next = slot(first)->next;
    if (next) {
        ++meta(p)->used;
#if HEADER == 8
        slot(first)->next = slot(next)->next;
        return next;
#else
        p->first = next;
        return first;
#endif
    }

    state->available[id] = p->next;
    if (p->next)
        meta(pool(p->next))->prev = 0;
    Ref head = state->full[id];
#if HEADER == 16
    p->first = 0;
    ++p->meta.used;
#endif
    full_next(p, head, id);
    full_prev(p, 0, id);
    if (head)
        full_prev(pool(head), base, id);
    state->full[id] = base;
    return first;
}

/* Return the detached pool to the caller if the final object was released.
   The caller decides whether to reserve it or give it back to Exec. */
Ref release_slot(State *state, Ref base, Ref obj)
{
    Pool *p = pool(base);
    unsigned id = full_id(p);
    if (id) {
#if HEADER == 8
        Ref prev = p->first & ~3u, next = p->next & ~3u;
#else
        Ref prev = p->meta.prev, next = p->next;
#endif
        if (prev)
            full_next(pool(prev), next, id);
        else
            state->full[id] = next;
        if (next)
            full_prev(pool(next), prev, id);
        slot(obj)->next = 0;
        p->first = obj;
        Meta *m = meta(p);
#if HEADER == 8
        m->id = id;
        m->used = capacity[size_class(id)] - 1;
#else
        --m->used;
#endif
        push_available(state, base, p, m);
        return 0;
    }

    Meta *m = meta(p);
#if HEADER == 8
    Slot *anchor = slot(p->first);
    slot(obj)->next = anchor->next;
    anchor->next = obj;
#else
    slot(obj)->next = p->first;
    p->first = obj;
#endif
    if (--m->used)
        return 0;

    Ref prev = m->prev, next = p->next;
    if (prev)
        pool(prev)->next = next;
    else
        state->available[m->id] = next;
    if (next)
        meta(pool(next))->prev = prev;
#ifndef FIXED_TAIL
    unsigned c = size_class(m->id);
    if (state->cache[c] == base)
        state->cache[c] = 0;
#endif
    return base;
}

#ifndef FIXED_TAIL
static inline int contains(Ref base, Ref obj)
{
    return obj - base - HEADER < AREA;
}

/* Valid sized releases only. Zero means the caller must check direct blocks. */
Ref find_pool(State *state, Ref obj, Ref c)
{
    Ref last = state->cache[c];
    if (last && contains(last, obj))
        return last;
    for (unsigned id = c; id <= 14; id += 7) {
        for (Ref p = state->available[id]; p; p = pool(p)->next)
            if (contains(p, obj))
                return state->cache[c] = p;
        for (Ref p = state->full[id]; p; p = next_pool(p))
            if (contains(p, obj))
                return state->cache[c] = p;
    }
    return 0;
}
#endif
