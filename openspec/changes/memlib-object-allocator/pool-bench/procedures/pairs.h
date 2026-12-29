/* One driver, both actual memlib hunks and Kickstart Exec. The same
   register setup and vector calls work for all five memlib paths and
   the two Exec vectors. No pool implementation in the timer. */
#include <exec/execbase.h>

typedef struct {
    BPTR seg;
    Ref init, finish, enter, leave;
} LibraryFile;

static LibraryFile current, revised;
static Ref objects[1000];
static unsigned order[1000];

/* memlib has nine dependency-free nullsubs, 20 bytes each. As in
   libs/tests/libtest.c, LoadSeg has relocated their code addresses. */
static int load_library(LibraryFile *lib, const char *path)
{
    lib->seg = LoadSeg((STRPTR)path);
    if (!lib->seg) return 0;
    const uint8_t *base = (const uint8_t *)BADDR(lib->seg)+4;
    const Ref *entry = (const Ref *)(base+0x30+12);
    if (*(const uint16_t *)(base+14) != 0xc000) return 0;
    lib->enter = entry[4*5];
    lib->leave = entry[5*5];
    lib->init = entry[7*5];
    lib->finish = entry[8*5];
    return lib->init && lib->finish && lib->enter && lib->leave;
}

static Ref invoke(Ref code)
{
    register Ref d0 __asm__("d0");
    __asm__ volatile("jsr (%1)" : "=d"(d0) : "a"(code)
                     : "d1","a0","a1","cc","memory");
    return d0;
}

typedef struct {
    Ref base, get, put;
} Calls;

static inline __attribute__((always_inline)) Ref vector(Ref base, Ref code,
                                                      Ref n, Ref p, int real)
{
    register Ref a6 __asm__("a6") = base;
    register Ref a0 __asm__("a0") = code;
    register Ref a1 __asm__("a1") = p;
    register Ref d0 __asm__("d0") = n;
    register Ref d1 __asm__("d1") = MEMF_PUBLIC;
#define OPERANDS : "+d"(d0), "+d"(d1), "+a"(a0), "+a"(a1) : "a"(a6) : "cc","memory"
    if (real) __asm__ volatile("jsr (a0)" OPERANDS);
    else __asm__ volatile("" OPERANDS);
#undef OPERANDS
    return d0;
}

#ifdef DOCUMENTS
#include "requests.h"
#define REQUEST(i) corpus[n+(i)]
#else
#define REQUEST(i) n
#endif

/* Subtract an identical batch with just the two JSR instructions
   suppressed. A control allocation returns n, a nonzero dummy value. */
static inline __attribute__((always_inline)) unsigned loop(const Calls *c, unsigned n,
                                                          unsigned count, unsigned repeat,
                                                          int real)
{
    Disable();
    unsigned begin = ticks();
    for (unsigned r = 0; r < repeat; ++r) {
        for (unsigned i = 0; i < count; ++i) {
            Ref p = vector(c->base,c->get,REQUEST(i),0,real);
            if (!p) ++failed;
            objects[i] = p;
        }
        for (unsigned i = 0; i < count; ++i) {
            unsigned j = order[i];
            Ref p = objects[j];
            if (p) vector(c->base,c->put,REQUEST(j),p,real);
        }
    }
    unsigned elapsed = ticks()-begin;
    Enable();
    return elapsed;
}

static __attribute__((noipa)) unsigned timed(const Calls *c, unsigned n,
                                            unsigned count, unsigned repeat)
{
    return loop(c,n,count,repeat,1);
}

static __attribute__((noipa)) unsigned control(const Calls *c, unsigned n,
                                              unsigned count, unsigned repeat)
{
    return loop(c,n,count,repeat,0);
}

enum { EXEC, OLD_LOCAL, OLD_GLOBAL, NEW_LOCAL, NEW_GLOBAL, SIZED };

#ifndef DOCUMENTS
/* Untimed validation of the payload bounds and the two different
   marker origins. These cases request public memory with room to pool. */
static void check(const Calls *c, unsigned mode, unsigned n, unsigned count)
{
    for (unsigned i = 0; i < count; ++i) {
        Ref p = vector(c->base,c->get,n,0,1);
        if (!p || (p & 3)) { ++failed; return; }
        objects[i] = p;
        for (unsigned j = 0; j < n; ++j) *(uint8_t *)(p+j) = i+j;
    }
    for (unsigned i = 0; i < count; ++i) {
        Ref p = objects[order[i]];
        for (unsigned j = 0; j < n; ++j)
            if (*(uint8_t *)(p+j) != (uint8_t)(order[i]+j)) ++failed;
        if (mode != EXEC && mode != SIZED && *(Ref *)(p-4) != n+8) ++failed;
        Ref h = mode == SIZED ? p : p-8;
        if (mode >= NEW_LOCAL && p+n-h < 96) {
            unsigned d = *(uint8_t *)(p+n);
            if (d < 4 || d > 97) { ++failed; return; }
            Pool *pool_header = pool(h-4*d);
            if (!pool_header->meta.used || !pool_header->meta.id ||
                pool_header->meta.id > 14) ++failed;
        }
        if (mode == SIZED && n >= 96 && *(Ref *)(p-12) != ((n+23)&~7u))
            ++failed;
        vector(c->base,c->put,n,p,1);
    }
}

#else
static unsigned sums[6][2];
#endif

#ifdef DIRECT_TIMES
#include "direct.h"
#else
static void sample(unsigned mode, unsigned n, unsigned count, unsigned repeat)
{
    unsigned before = AvailMem(MEMF_PUBLIC);
    LibraryFile *lib = mode < NEW_LOCAL ? &current : &revised;
    int local = mode == OLD_LOCAL || mode == NEW_LOCAL;
    Calls calls;
    if (mode == EXEC) {
        calls.base = (Ref)SysBase;
        calls.get = calls.base-198;
        calls.put = calls.base-210;
    } else {
        calls.base = invoke(lib->init);
        if (local) invoke(lib->enter);
        calls.get = calls.base + (local ? 0 : mode == SIZED ? 16 : 8);
        calls.put = calls.get + 4;
    }
#ifndef DOCUMENTS
    unsigned ctrl = control(&calls,n,count,1);
    unsigned first = timed(&calls,n,count,1);
    check(&calls,mode,n,count);
#endif
    unsigned empty = control(&calls,n,count,repeat);
    unsigned actual = timed(&calls,n,count,repeat);
    if (mode != EXEC) {
        if (local) invoke(lib->leave);
        invoke(lib->finish);
    }
    if (AvailMem(MEMF_PUBLIC) != before) ++failed;
#ifdef DOCUMENTS
    sums[mode][0] += actual;
    sums[mode][1] += empty;
#else
    text("pair"); field(mode); field(first); field(ctrl);
    field(actual); field(empty); text("\n");
#endif
}

#ifdef DOCUMENTS
/* The same 118 files, sizes and permutations as compare.h. One freshly
   initialized library per file, with teardown outside the timed batch. */
static void replay(unsigned sequence)
{
    for (unsigned m = 0; m <= SIZED; ++m)
        sums[m][0] = sums[m][1] = 0;
    unsigned total = 0, at = 0;
    for (unsigned file = 0; file < 118 && !failed; ++file) {
        unsigned count = corpus[at++], k = 0;
        unsigned step = count % 73 ? 73 : 71;
        if (step % count == 0) step = 1;
        for (unsigned i = 0; i < count; ++i) {
            order[i] = sequence == 0 ? count-1-i : sequence == 1 ? i : k;
            k = (k+step)%count;
        }
        if (k) ++failed;
        sample(EXEC,at,count,1);
        sample(OLD_GLOBAL,at,count,1);
        sample(NEW_GLOBAL,at,count,1);
        sample(SIZED,at,count,1);
        total += count;
        at += count;
    }
    if (total != 16086 || at != sizeof corpus/sizeof corpus[0]) ++failed;
    for (unsigned m = 0; m <= SIZED; ++m) {
        if (!sums[m][0]) continue;
        text("doc"); field(sequence); field(m); field(total);
        field(sums[m][0]); field(sums[m][1]); text("\n");
    }
}
#else
static void batch(unsigned n, unsigned count, unsigned sequence)
{
    unsigned repeat = count < 64 ? 64/count : 1;
    for (unsigned i = 0; i < count; ++i)
        order[i] = sequence == 0 ? count-1-i :
                   sequence == 1 ? i : (i*73)%count;
    text("batch"); field(n); field(count); field(sequence); field(repeat); text("\n");
    for (unsigned m = EXEC; m <= SIZED && !failed; ++m)
        sample(m,n,count,repeat);
}

#endif

static void compare(void)
{
    if (!load_library(&current,"BIN:current") || !load_library(&revised,"BIN:revised"))
        ++failed;
    int nesting = SysBase->TDNestCnt;
#ifdef DOCUMENTS
    for (unsigned i = 0; i < 3 && !failed; ++i) replay(i);
#else
    static const unsigned sizes[] = {3,4,8,9,11,12,15,16,22,23,24,29,30,31,32,
                                     40,55,56,64,87,88,89,95,96,97,128};
    for (unsigned i = 0; i < sizeof sizes/sizeof sizes[0] && !failed; ++i)
        batch(sizes[i],1,0);
    batch(16,4,0);
    batch(22,12,0);
    batch(29,8,0);
    batch(95,4,0);
    for (unsigned i = 0; i < 3 && !failed; ++i) {
        batch(22,192,i);
        batch(96,192,i);
    }
    batch(22,1000,1);
#endif
    if (SysBase->TDNestCnt != nesting) ++failed;
    if (current.seg) UnLoadSeg(current.seg);
    if (revised.seg) UnLoadSeg(revised.seg);
}
#endif
