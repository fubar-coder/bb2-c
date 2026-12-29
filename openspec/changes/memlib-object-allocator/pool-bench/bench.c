/* Disposable AmigaOS 1.3 benchmark. Build separately from the pool core. */
#include "pool.h"
#include <proto/dos.h>
#include <proto/exec.h>
#include <exec/memory.h>

struct ExecBase *SysBase;
struct DosLibrary *DOSBase;
_Static_assert(sizeof(struct MemChunk) == 8 && sizeof(struct MemHeader) == 32,
               "classic Exec structures");
enum { N = 64, BYTES = HEADER + AREA };
#ifndef COMPARE
static State states[N];
#ifndef SWEEP
static uint32_t backing[N * 3][BYTES / 4];
#endif
static Ref x[N], y[N], result[N], spare, actual_type;
#endif
static unsigned failed;
static char output[16384];
static unsigned pos;

static void put(char ch)
{
    if (pos < sizeof output) output[pos++] = ch;
    else ++failed;
}

static void text(const char *s)
{
    while (*s) put(*s++);
}

static void number(unsigned v)
{
    if (v >= 10) number(v / 10);
    put('0' + v % 10);
}

static void field(unsigned v)
{
    text(" ");
    number(v);
}

#ifndef FRAGMENT
/* Both CIA-B timers count down. A counts E-clock ticks, B underflows of A. */
#define CIA(n) (*(volatile uint8_t *)(0xbfd000 + (n) * 256))
static __attribute__((noinline)) unsigned ticks(void)
{
    for (;;) {
        unsigned b = CIA(7);
        b = b * 256 + CIA(6);
        unsigned hi = CIA(5), lo = CIA(4), check = CIA(5);
        if (hi != check) continue;
        unsigned a = hi * 256 + lo;
        unsigned end = CIA(7);
        end = end * 256 + CIA(6);
        if (b == end && a >= 8 && a <= 65527)
            return ~((b << 16) | a);
    }
}

#endif

#ifdef FRAGMENT
#include "fragment.h"
#elif defined(MEMLIB_PAIRS)
#include "procedures/pairs.h"
#elif defined(GLOBAL_LINKS)
#include "global/target.h"
#elif defined(COMPARE)
#include "compare.h"
#else
static Ref empty(State *s, Ref a, Ref b)
{
    (void)s;
    (void)b;
    return a;
}

/* Same arguments, call and result store in the control loop. */
static __attribute__((noipa)) unsigned timed(Operation *op, unsigned n, unsigned shared)
{
    Disable();
    unsigned begin = ticks();
    for (unsigned i = 0; i < n; ++i)
        result[i] = op(&states[shared ? 0 : i], x[i], y[i]);
    unsigned elapsed = ticks() - begin;
    Enable();
    return elapsed;
}

static void report(const char *label, unsigned arg, Operation *op, unsigned n, unsigned shared)
{
    unsigned control = timed(empty, n, shared);
    unsigned elapsed = timed(op, n, shared);
    text(label); field(arg); field(n); field(elapsed); field(control); text("\n");
}

static void reset(void)
{
    for (unsigned i = 0; i < N; ++i) {
        State *s = &states[i];
        for (unsigned j = 0; j < 15; ++j)
            s->full[j] = s->available[j] = 0;
        for (unsigned j = 0; j < 8; ++j) s->cache[j] = 0;
    }
}

#ifndef SWEEP
static Ref prepare(State *s, unsigned index, unsigned id, unsigned count)
{
    Ref p = (Ref)backing[index];
    format_pool(s, p, id);
    attach_pool(s, p, 0);
    Ref obj = 0;
    while (count--) obj = take_slot(s, id, 0);
    return obj;
}

static void primitives(void)
{
    const unsigned id = 4; /* 12 slots of 32 bytes */
    reset();
    for (unsigned i = 0; i < N; ++i) x[i] = (Ref)backing[i];
    for (unsigned c = 1; c <= 7; ++c) {
        for (unsigned i = 0; i < N; ++i) y[i] = c;
        report("format", stride[c], format_pool, N, 0);
    }
    for (unsigned i = 0; i < N; ++i) format_pool(&states[i], x[i], id);
    report("attach", 32, attach_pool, N, 0);
    for (unsigned i = 0; i < N; ++i) {
        take_slot(&states[i], id, 0);
        x[i] = id;
    }
    report("take", 32, take_slot, N, 0);
    for (unsigned i = 0; i < N; ++i) {
        x[i] = (Ref)backing[i];
        y[i] = result[i];
    }
    report("return", 32, release_slot, N, 0);

    reset();
    for (unsigned i = 0; i < N; ++i) {
        prepare(&states[i], N + i, id, 12);
        prepare(&states[i], 2 * N + i, id, 1);
        prepare(&states[i], i, id, 11);
        x[i] = id;
    }
    report("last-free-slot", 32, take_slot, N, 0);
    for (unsigned i = 0; i < N; ++i) {
        x[i] = (Ref)backing[i];
        y[i] = result[i];
        if (states[i].full[id] != x[i]) ++failed;
    }
    report("reopen-head", 32, release_slot, N, 0);
    reset();
    for (unsigned i = 0; i < N; ++i) {
        prepare(&states[i], N + i, id, 12);
        x[i] = (Ref)backing[i];
        y[i] = prepare(&states[i], i, id, 12);
        prepare(&states[i], 2 * N + i, id, 12);
    }
    report("reopen-middle", 32, release_slot, N, 0);
    reset();
    for (unsigned i = 0; i < N; ++i) {
        prepare(&states[i], N + i, id, 1);
        x[i] = (Ref)backing[i];
        y[i] = prepare(&states[i], i, id, 1);
        states[i].cache[id] = x[i];
        prepare(&states[i], 2 * N + i, id, 1);
    }
    report("detach-middle", 32, release_slot, N, 0);
    for (unsigned i = 0; i < N; ++i)
        if (result[i] != x[i] || states[i].cache[id]) ++failed;

    for (unsigned full = 0; full <= 1; ++full) {
        for (unsigned count = 1; count <= 64; count *= 8) {
            reset();
            Ref obj = 0;
            for (unsigned i = 0; i < count; ++i) {
                Ref v = prepare(states, i, id, full ? 12 : 1);
                if (!i) obj = v;
            }
            for (unsigned i = 0; i < N; ++i) {
                x[i] = obj;
                y[i] = id;
            }
            states->cache[id] = (Ref)backing[0];
            if (!full && count == 1) report("cache", 1, find_pool, N, 1);
            /* Miss all pools, as on a small direct fallback. */
            for (unsigned i = 0; i < N; ++i) x[i] = (Ref)backing[N] + HEADER;
            report(full ? "miss-full" : "miss-partial", count, find_pool, N, 1);
            for (unsigned i = 0; i < N; ++i) if (result[i]) ++failed;
        }
    }
}
#else
#include "fast.h"
#endif

/* End-to-end paths for one size at a time, MEMF_PUBLIC, no clearing.
   The spare belongs to this workload. Flush before changing class. */
static inline unsigned classify(unsigned bytes)
{
#ifdef PRIME
    /* Each slot size is a multiple of four. Valid inputs here are 1..96. */
    static const uint8_t classes[] = {
        1, 1, 1, 2, 3, 3, 4, 4, 5, 5, 5, 5,
        6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7
#ifdef SWEEP
        , [24 ... 95] = 7  /* alternative last classes, one at a time */
#endif
    };
    return classes[(bytes - 1) >> 2];
#else
    unsigned c = 1;
    while (stride[c] < bytes) ++c;
    return c;
#endif
}

#ifndef BENCH_FORBID
#define BENCH_FORBID() Forbid()
#endif

static Ref new_object(State *s, unsigned bytes)
{
    unsigned c = classify(bytes);
    BENCH_FORBID();
    unsigned id = c;
    if (!s->available[id] && !(spare && actual_type == 0)) {
        id += 7;
        if (!s->available[id] && !spare) {
            Permit();
            Ref p = (Ref)AllocMem(BYTES, MEMF_PUBLIC);
            if (!p) { ++failed; return 0; }
            unsigned type = (TypeOfMem((void *)p) & MEMF_CHIP) ? 7 : 0;
            id = c + type;
            format_pool(s, p, id);
            BENCH_FORBID();
            attach_pool(s, p, 0);
        }
    }
    if (!s->available[id]) {
        attach_pool(s, spare, 0);
        spare = 0;
    }
#ifdef OWNER
    /* As in a legacy block, the second longword records the pool.
       Keep the same slot width and isolate this from the owner list. */
    Ref owner = s->available[id] | 1u;
#elif defined(PRIME)
    s->cache[c] = s->available[id];
#endif
#if defined(SWEEP) && FAST
    Ref answer = fast_take(s, id);
#else
    Ref answer = take_slot(s, id, 0);
#endif
#ifdef OWNER
    *(Ref *)address(answer + 4) = owner;
#endif
    Permit();
    return answer;
}

static void drop_object(State *s, Ref obj, unsigned bytes)
{
#ifdef OWNER
    (void)bytes;
    BENCH_FORBID();
    Ref tag = *(Ref *)address(obj + 4);
    if (!(tag & 1u)) { ++failed; Permit(); return; }
    Ref p = tag & ~1u;
#else
    unsigned c = classify(bytes);
    BENCH_FORBID();
#if defined(SWEEP) && FAST
    Ref p = s->cache[c];
    if (!p || obj - p - HEADER >= AREA)
        p = find_pool(s, obj, c);
#else
    Ref p = find_pool(s, obj, c);
#endif
    if (!p) { ++failed; Permit(); return; }
#endif
#if defined(SWEEP) && FAST
    Ref dead = fast_return(s, p, obj);
#else
    Ref dead = release_slot(s, p, obj);
#endif
    if (dead && !spare) {
        spare = dead;
        actual_type = 0;
        /* Read the type from the newly detached empty pool. */
#if HEADER == 8
        if (slot(pool(p)->first)->meta.id > 7) actual_type = 7;
#else
        if (pool(p)->meta.id > 7) actual_type = 7;
#endif
        dead = 0;
    }
    Permit();
    if (dead) FreeMem((void *)dead, BYTES);
}

static void flush(void)
{
    if (spare) FreeMem((void *)spare, BYTES);
    spare = 0;
}

#ifdef SWEEP
#include "sweep.h"
#else
static Ref exec_batch(State *s, Ref bytes, Ref count)
{
    (void)s;
    void *obj[32];
    for (unsigned i = 0; i < count; ++i) {
        obj[i] = AllocMem(bytes, MEMF_PUBLIC);
        if (!obj[i]) ++failed;
    }
    for (unsigned i = count; i; --i)
        if (obj[i - 1]) FreeMem(obj[i - 1], bytes);
    return count;
}

static Ref pool_batch(State *s, Ref bytes, Ref count)
{
    Ref obj[32];
    for (unsigned i = 0; i < count; ++i) obj[i] = new_object(s, bytes);
    for (unsigned i = count; i; --i)
        if (obj[i - 1]) drop_object(s, obj[i - 1], bytes);
    return count;
}

static Ref cold_batch(State *s, Ref bytes, Ref count)
{
    pool_batch(s, bytes, count);
    flush();
    return count;
}

static Ref protect(State *s, Ref a, Ref b)
{
    (void)s;
    (void)b;
    Forbid();
    Permit();
    return a;
}

static Ref exec_alloc(State *s, Ref bytes, Ref unused)
{
    (void)s;
    (void)unused;
    return (Ref)AllocMem(bytes, MEMF_PUBLIC);
}

static Ref exec_free(State *s, Ref p, Ref bytes)
{
    (void)s;
    FreeMem((void *)p, bytes);
    return p;
}

static Ref exec_type(State *s, Ref p, Ref unused)
{
    (void)s;
    (void)unused;
    return TypeOfMem((void *)p);
}

static void compare(void)
{
    reset();
    report("protect", 0, protect, N, 1);
    for (unsigned i = 0; i < N; ++i) x[i] = 32;
    report("exec-alloc", 32, exec_alloc, N, 1);
    for (unsigned i = 0; i < N; ++i) {
        if (!result[N-i-1]) { ++failed; return; }
        x[i] = result[N-i-1];
        y[i] = 32;
    }
    report("exec-type", 32, exec_type, N, 1);
    report("exec-free", 32, exec_free, N, 1);
    for (unsigned c = 1; c <= 7; c += 3) {
        unsigned bytes = stride[c], cap = 384 / bytes;
        for (unsigned k = 1; k <= cap; ++k) {
            unsigned n = 64 / k;
            if (n < 5) n = 5;
            for (unsigned i = 0; i < n; ++i) {
                x[i] = bytes;
                y[i] = k;
            }
            /* Keep k in the label. Each batch fills at most one pool. */
            text("batch"); field(bytes); field(k); text("\n");
            report("exec", bytes, exec_batch, n, 1);
            report("cold", bytes, cold_batch, n, 1);
            pool_batch(states, bytes, 1);
            report("warm", bytes, pool_batch, n, 1);
            flush();
        }
        Ref live = new_object(states, bytes);
        for (unsigned i = 0; i < N; ++i) { x[i] = bytes; y[i] = 1; }
        report("occupied", bytes, pool_batch, N, 1);
        drop_object(states, live, bytes);
        flush();
    }
}

static void memory(void)
{
    static const unsigned sizes[] = {1, 4, 8, 9, 12, 16, 24, 32, 96, 97, 392, 400};
    void *obj[N];
    text("structs"); field(sizeof(struct MemChunk)); field(sizeof(struct MemHeader)); text("\n");
    Forbid();
    for (unsigned k = 0; k < sizeof sizes / sizeof sizes[0]; ++k) {
        unsigned size = sizes[k], before = AvailMem(MEMF_PUBLIC);
        for (unsigned i = 0; i < N; ++i) {
            obj[i] = AllocMem(size, MEMF_PUBLIC);
            if (!obj[i]) ++failed;
        }
        unsigned used = before - AvailMem(MEMF_PUBLIC);
        for (unsigned i = N; i; --i)
            if (obj[i-1]) FreeMem(obj[i-1], size);
        text("memory"); field(size); field(N); field(used);
        field(before - AvailMem(MEMF_PUBLIC)); text("\n");
    }
    Permit();
}

#endif
#endif /* COMPARE */

int start(void)
{
    SysBase = *(struct ExecBase **)4;
    DOSBase = (struct DosLibrary *)OpenLibrary("dos.library", 0);
    if (!DOSBase) return 20;
    text("header"); field(HEADER); field(AvailMem(MEMF_FAST)); text("\n");
#if !defined(SWEEP) && !defined(COMPARE)
    memory();
#endif
#ifdef FRAGMENT
    compare();
#else
    uint8_t cra = CIA(14), crb = CIA(15);
    CIA(14) = 0; CIA(15) = 0;
    CIA(4) = 255; CIA(5) = 255; CIA(6) = 255; CIA(7) = 255;
    CIA(15) = 0x51; CIA(14) = 0x11;
#if !defined(SWEEP) && !defined(COMPARE)
    primitives();
#endif
    compare();
    CIA(14) = 0; CIA(15) = 0;
    CIA(14) = cra; CIA(15) = crb;
#endif
    text("failed"); field(failed); text("\n");
    Write(Output(), output, pos);
    CloseLibrary((struct Library *)DOSBase);
    return failed ? 10 : 0;
}
