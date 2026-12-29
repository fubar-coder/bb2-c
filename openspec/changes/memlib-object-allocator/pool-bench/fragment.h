/* Untimed replay of retained strings. No GUI, input buffers or temporaries. */
#include "routing.h"
#include "lengths.h"

enum { RAW, HEADER8, OLD, FIXED, FIXED_PRIVATE };
#if defined(GEOMETRY) && !REFERENCE
enum { FIRST = FIXED };
#else
enum { FIRST = RAW };
#endif
enum { LINE_COUNT = sizeof lines };
_Static_assert(LINE_COUNT == 834 && sizeof cells == 224 * 2, "CD fixtures");

typedef struct {
    unsigned free, largest, chunks, small;
} Snapshot;

static State active;
static struct {
    Ref base;
    unsigned capacity, len;
} objects[LINE_COUNT];
static unsigned method, takes, drops;
static Snapshot before[2];

static void snapshot(const char *phase, int restored)
{
    Snapshot now[2] = {0};
    Disable();
    for (struct Node *node = SysBase->MemList.lh_Head; node->ln_Succ; node = node->ln_Succ) {
        struct MemHeader *h = (struct MemHeader *)node;
        if (!(h->mh_Attributes & MEMF_PUBLIC)) continue;
        Snapshot *s = &now[(h->mh_Attributes & MEMF_CHIP) != 0];
        unsigned total = 0;
        for (struct MemChunk *c = h->mh_First; c; c = c->mc_Next) {
            unsigned n = c->mc_Bytes;
            total += n;
            if (n > s->largest) s->largest = n;
            if (n < 400) s->small += n;
            ++s->chunks;
        }
        if (total != h->mh_Free) ++failed;
        s->free += total;
    }
    Enable();
    text(phase); field(method); field(takes); field(drops);
    for (unsigned i = 0; i < 2; ++i) {
        Snapshot s = now[i];
        if (restored && method == FIRST && !takes) before[i] = s;
        if (restored && (s.free != before[i].free || s.largest != before[i].largest ||
                         s.chunks != before[i].chunks || s.small != before[i].small))
            ++failed;
        field(s.free); field(s.largest); field(s.chunks); field(s.small);
    }
    text("\n");
}

static int pooled(void)
{
    return method == FIXED || method == FIXED_PRIVATE;
}

static void drop(unsigned i)
{
    Ref p = objects[i].base;
    if (!p) return;
    unsigned n = objects[i].capacity + 9;
    if (pooled()) put_object(&active,p,n);
    else FreeMem(address(p), n + (method == RAW ? 0 : 8));
    objects[i].base = 0;
    objects[i].capacity = 0;
    objects[i].len = 0;
    ++drops;
}

static void assign(unsigned i, unsigned len)
{
    int private_empty = method == OLD || method == FIXED_PRIVATE;
    if (len > objects[i].capacity || (private_empty && !objects[i].base)) {
        drop(i);
        unsigned n = len + 9;
        Ref p = pooled() ? get_object(&active,0,n)
              : (Ref)AllocMem(n + (method == RAW ? 0 : 8),MEMF_PUBLIC);
        if (!p || (p & 3)) { ++failed; return; }
        objects[i].base = p;
        objects[i].capacity = len;
        ++takes;
    }
    objects[i].len = len;
}

static void finish(void)
{
    for (unsigned i = LINE_COUNT; i; --i) drop(i-1);
    drain();
    for (unsigned id = 1; id <= 2*CLASS_COUNT; ++id)
        if (active.full[id] || active.available[id]) ++failed;
    if (direct_head || takes != drops) ++failed;
    snapshot("end",1);
    takes = drops = 0;
}

static void scores(void)
{
    for (unsigned i = 0; i < 10; ++i) assign(i,3);
    snapshot("scores",0);
    for (unsigned round = 0; round < 100; ++round) {
        for (unsigned i = 9; i; --i) assign(i,objects[i-1].len);
        assign(0,3);
    }
    snapshot("scores100",0);
    finish();
}

static void sheet(void)
{
    /* The file is column major. An empty source only clears rflags.
       The text storage at the destination survives that operation. */
    uint8_t flags[22 * 16] = {0};
    for (unsigned i = 0; i < 224; ++i) {
        assign(i,cells[i][0]);
        flags[i] = cells[i][1];
    }
    snapshot("sheet",0);
    for (unsigned width = 14; width < 22; ++width) {
        for (unsigned x = width; x; --x) {
            for (unsigned y = 0; y < 16; ++y) {
                unsigned i = x*16+y;
                flags[i] = flags[i-16];
                if (flags[i]) assign(i,objects[i-16].len);
            }
        }
        for (unsigned y = 0; y < 16; ++y) flags[y] = 0;
        if (width == 14) snapshot("insert1",0);
    }
    snapshot("insert8",0);
    finish();

    for (unsigned i = 0; i < 224; ++i) assign(i,cells[i][0]);
    snapshot("reload",0);
    /* User input for a separate experiment. In this sheet the short
       numeric entries are the amounts, all formulas are longer. */
    for (unsigned i = 0; i < 224; ++i)
        if (cells[i][1] == 2 && cells[i][0] <= 5) assign(i,8);
    snapshot("edit",0);
    finish();
}

static void viewer(void)
{
    unsigned indices[672], count = 0;
    for (unsigned i = 0; i < LINE_COUNT; ++i) {
        assign(i,lines[i]);
        if (lines[i]) {
            if (count == 672) { ++failed; return; }
            indices[count++] = i;
        }
    }
    if (count != 672) { ++failed; return; }
    snapshot("text",0);
    /* Synthetic extension. TEXTVIEW keeps the lines until exit. */
    for (unsigned j = 0; j < count/2; ++j) drop(indices[(73*j)%count]);
    snapshot("mixed",0);
    for (unsigned j = 0; j < count/2; ++j) {
        unsigned i = indices[(73*j)%count];
        assign(i,lines[i]);
    }
    snapshot("refill",0);
    finish();
}

#ifdef GEOMETRY
/* Alternate live and dead groups. Small pools can leave Exec holes
   where a bigger pool would keep some slots live. */
static void stripes(unsigned len, unsigned group)
{
    for (unsigned i = 0; i < 192; ++i) assign(i,len);
    snapshot(group == 4 ? "views" : "long",0);
    for (unsigned i = 0; i < 192; ++i)
        if (!(i & group)) drop(i);
    snapshot(group == 4 ? "gaps16" : "gaps96",0);
    for (unsigned i = 0; i < 192; ++i)
        if (!(i & group)) assign(i,len);
    snapshot(group == 4 ? "refill16" : "refill96",0);
    finish();
}
#endif

static void replay(void)
{
    for (method = FIRST; method <= FIXED_PRIVATE; ++method) {
        snapshot("start",1);
        scores();
        sheet();
        viewer();
#ifdef GEOMETRY
        stripes(3,4);
        stripes(72,2);
#endif
    }
}

static void compare(void)
{
    int nesting = SysBase->TDNestCnt;
    Forbid();
    replay();

    /* On these profiles the small free extents precede the largest.
       Fill them with eight-byte allocations, then replay on one extent.
       Check both the starting condition and restoration of the OS layout. */
    Snapshot original[2] = {before[0],before[1]};
    unsigned m = before[0].free ? 0 : 1;
    unsigned gap = before[m].free - before[m].largest;
    Ref *list = 0;
    if (gap > 32768 || (gap & 7)) { ++failed; Permit(); return; }
    for (unsigned i = 0; i < gap; i += 8) {
        Ref *node = AllocMem(8,MEMF_PUBLIC);
        if (!node) { ++failed; break; }
        *node = (Ref)list;
        list = node;
    }
    replay();
    if (before[m].chunks != 1 || before[m].free != original[m].largest) ++failed;
    while (list) {
        Ref *node = list;
        list = (Ref *)*node;
        FreeMem(node,8);
    }
    before[0] = original[0];
    before[1] = original[1];
    snapshot("restored",1);
    Permit();
    if (SysBase->TDNestCnt != nesting) ++failed;
}
