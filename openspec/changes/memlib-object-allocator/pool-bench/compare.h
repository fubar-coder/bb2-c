/* Match the earlier string-release samples, adding cold starts, exact
   boundaries and memory snapshots outside the measured loops. */
#include "routing.h"
#include "requests.h"

static State active;
static Ref objects[672];
static unsigned lengths[672], order[672];
static volatile unsigned with_exec = REFERENCE;
#ifdef CORPUS
static unsigned all_a, all_f, all_ca, all_cf, all_live, all_half;
#endif

static Ref raw_take(State *s, Ref ptr, Ref n)
{
    (void)s;
    (void)ptr;
    return (Ref)AllocMem(n,MEMF_PUBLIC);
}

static Ref raw_release(State *s, Ref ptr, Ref n)
{
    (void)s;
    FreeMem(address(ptr),n);
    return 0;
}

static Ref empty(State *s, Ref ptr, Ref n)
{
    (void)s;
    (void)n;
    return ptr;
}

static __attribute__((noipa)) unsigned timed(Operation *op, unsigned first,
                                              unsigned end, int releasing, int flush)
{
    Disable();
    unsigned begin = ticks();
    for (unsigned i = first; i < end; ++i) {
        unsigned j = releasing ? order[i] : i;
        objects[j] = op(&active,objects[j],lengths[j]);
    }
    if (flush) drain();
    unsigned elapsed = ticks() - begin;
    Enable();
    return elapsed;
}

/* Return bytes obtained from Exec, including unused slots and reserves. */
static unsigned used(unsigned initial)
{
    return initial - AvailMem(MEMF_PUBLIC);
}

static void batch(unsigned raw, unsigned width, unsigned count, unsigned mode, unsigned warm)
{
    unsigned k = 0;
    for (unsigned i = 0; i < count; ++i) {
#ifdef CORPUS
        /* width is the start index in the concatenated lengths. */
        lengths[i] = corpus[width+i];
        unsigned step = count % 73 ? 73 : 71;
        if (step % count == 0) step = 1;
        order[i] = mode == 0 ? count-1-i : mode == 1 ? i : k;
        k = (k + step) % count;
#else
        lengths[i] = width ? width : (count == 672 ? file672[i] : file670[i]);
        order[i] = mode == 0 ? count-1-i : mode == 1 ? i : k;
        k += 73;
        if (k >= count) k -= count;
#endif
    }
    unsigned initial = AvailMem(MEMF_PUBLIC);
    if (warm && !raw) {
        Ref temp = get_object(&active,0,width);
        if (!temp) { ++failed; return; }
        put_object(&active,temp,width);
    }
    unsigned a = 0, f = 0, ca = 0, cf = 0, live = 0, halfway = 0, retained = 0;
#ifdef CORPUS
    unsigned reps = 1, mid = count/2;
#else
    unsigned reps = count < 32 ? 48/count : 1;
    unsigned mid = count >= 192 ? count/2 : 0;
#endif
    Operation *release = raw ? raw_release : put_object;
    for (unsigned rep = 0; rep < reps; ++rep) {
        ca += timed(empty,0,count,0,0);
        a += timed(raw ? raw_take : get_object,0,count,0,0);
        if (!rep) live = used(initial);
        for (unsigned i = 0; i < count; ++i) {
            Ref p = objects[i], n = lengths[i];
            if (!p || (p & 3)) { ++failed; return; }
            uint8_t *b = address(p);
            b[0] = i;
            b[n-1] = ~i;
        }
        if (mid) cf += timed(empty,0,mid,1,0);
        cf += timed(empty,mid,count,1,0);
        for (unsigned i = 0; i < count; ++i) {
            Ref p = objects[i], n = lengths[i];
            uint8_t *b = address(p);
            if (b[0] != (uint8_t)i || b[n-1] != (uint8_t)~i) {
                ++failed;
                return;
            }
        }
        if (mid) {
            f += timed(release,0,mid,1,0);
            halfway = used(initial);
        }
        f += timed(release,mid,count,1,!raw && !warm);
        for (unsigned id = 1; id <= 2*CLASS_COUNT; ++id) {
            if (active.full[id] || active.available[id]) ++failed;
#ifndef FIXED_TAIL
            if (active.cache[size_class(id)]) ++failed;
#endif
        }
#ifdef PAGE_INDEX
        for (unsigned i = 0; i < 128; ++i) if (owners[i]) ++failed;
#endif
        if (direct_head) ++failed;
    }
    retained = used(initial);
    drain();
    if (used(initial)) ++failed;
#ifdef CORPUS
    if (retained) ++failed;
    all_a += a; all_ca += ca; all_f += f; all_cf += cf;
    all_live += live; all_half += halfway;
#else
    text(raw ? "exec" : "pool"); field(width); field(count); field(mode);
    field(warm); field(reps); field(a); field(ca); field(f); field(cf);
    field(live); field(halfway); field(retained); text("\n");
#endif
}

#if defined(GEOMETRY) && !defined(CORPUS)
/* Each object is the only one alive. Alternate between four classes
   to expose the cost of incompatible spares. Use the same timed loop
   and controls as the other samples, now for one call at a time. */
static void alternating(unsigned raw)
{
#ifdef CLASS_TEST
    static const unsigned requests[] = {63,79,81,95};
#else
    static const unsigned requests[] = {12,20,40,81};
#endif
    Operation *take = raw ? raw_take : get_object;
    Operation *release = raw ? raw_release : put_object;
    unsigned initial = AvailMem(MEMF_PUBLIC);
    unsigned a = 0, ca = 0, f = 0, cf = 0, peak = 0;
    order[0] = 0;
    for (unsigned rep = 0; rep < 26; ++rep) {
        for (unsigned i = 0; i < 4; ++i) {
            lengths[0] = requests[i];
            ca += timed(empty,0,1,0,0);
            a += timed(take,0,1,0,0);
            if (!objects[0] || (objects[0] & 3)) { ++failed; return; }
            unsigned bytes = used(initial);
            if (peak < bytes) peak = bytes;
            cf += timed(empty,0,1,1,0);
            f += timed(release,0,1,1,0);
        }
        if (rep == 1) a = f = ca = cf = peak = 0;
    }
    text(raw ? "exec" : "pool"); field(0); field(4); field(3); field(1);
    field(24); field(a); field(ca); field(f); field(cf);
    field(peak); field(0); field(used(initial)); text("\n");
    drain();
    if (used(initial)) ++failed;
    for (unsigned id = 1; id <= 2*CLASS_COUNT; ++id)
        if (active.full[id] || active.available[id]) ++failed;
}
#endif

static void compare(void)
{
#ifndef CORPUS
#ifdef CLASS_TEST
    static const unsigned requests[] = {63,64,75,76,79,80,81,83,84,87,88,95,96};
#else
    static const unsigned samples[][2] = {
        {11,32}, {12,24}, {27,12}, {31,12}, {32,8},
        {81,4}, {95,4}, {96,4}, {97,4}
    };
#endif
#endif
    unsigned fixed = sizeof active + sizeof direct_head + sizeof fast_spare
                   + sizeof chip_spare + sizeof fast_count;
#ifdef PAGE_INDEX
    fixed += sizeof owners;
#endif
    text("state"); field(fixed); field(sizeof(Direct)); field(EXTRA); text("\n");
    int nesting = SysBase->TDNestCnt;
    for (unsigned raw = 0; raw <= with_exec; ++raw) {
#ifdef CORPUS
        for (unsigned mode = 0; mode < 3; ++mode) {
            unsigned cursor = 0;
            all_a = all_f = all_ca = all_cf = all_live = all_half = 0;
            for (unsigned i = 0; i < 118; ++i) {
                unsigned count = corpus[cursor++];
                batch(raw,cursor,count,mode,0);
                cursor += count;
                if (failed) return;
            }
            if (cursor != 16086+118) ++failed;
            text(raw ? "exec" : "pool"); field(0); field(16086); field(mode);
            field(0); field(1); field(all_a); field(all_ca); field(all_f); field(all_cf);
            field(all_live); field(all_half); field(0); text("\n");
        }
#elif defined(CLASS_TEST)
        for (unsigned z = 0; z < sizeof requests / sizeof requests[0]; ++z) {
            unsigned width = requests[z];
            batch(raw,width,1,0,0);
            batch(raw,width,1,0,1);
            batch(raw,width,192,2,0);
            if (failed) return;
        }
        alternating(raw);
#else
        for (unsigned z = 0; z < sizeof samples / sizeof samples[0]; ++z) {
            unsigned width = samples[z][0];
            batch(raw,width,1,0,0);
            batch(raw,width,1,0,1);
            batch(raw,width,samples[z][1],0,1);
            for (unsigned mode = 0; mode < 3; ++mode)
                batch(raw,width,192,mode,0);
            if (failed) return;
        }
        batch(raw,12,32,0,0);
        batch(raw,32,12,0,0);
        for (unsigned mode = 0; mode < 3; ++mode) {
            batch(raw,0,672,mode,0);
            batch(raw,0,670,mode,0);
        }
        batch(raw,81,672,2,0);
        batch(raw,12,672,2,0);
#ifdef GEOMETRY
        batch(raw,12,4,0,0);
        batch(raw,12,4,0,1);
        batch(raw,12,8,0,0);
        batch(raw,12,8,0,1);
        batch(raw,12,16,0,0);
        batch(raw,12,16,0,1);
        alternating(raw);
#endif
#endif
    }
    if (SysBase->TDNestCnt != nesting) ++failed;
}
