/*
 * libunits.c - the unit table of a Blitz library: reading, matching,
 * finding a unit and placing a unit with its closure (libunits.h; change
 * compilerlib-routine-linking, design D3 and D5).  C99, no libc; the
 * table is read where it lies, its big-endian fields byte by byte, so
 * that the same code serves the 68000 and the host.
 */
#include "libunits.h"

static uint32_t rd32(const unsigned char *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static const unsigned char *unitp(const struct libunits *t, uint32_t u)
{
    return t->data + LIBUNITS_HEADSIZE + u * (uint32_t)LIBUNITS_UNITSIZE;
}

static const unsigned char *relocp(const struct libunits *t, uint32_t r)
{
    return t->data + LIBUNITS_HEADSIZE + t->nunits * (uint32_t)LIBUNITS_UNITSIZE
           + r * (uint32_t)LIBUNITS_RELOCSIZE;
}

uint32_t libunits_start(const struct libunits *t, uint32_t u)
{
    return rd32(unitp(t, u));
}

uint32_t libunits_end(const struct libunits *t, uint32_t u)
{
    return rd32(unitp(t, u) + 4);
}

uint32_t libunits_relfirst(const struct libunits *t, uint32_t u)
{
    return rd32(unitp(t, u) + 8);
}

uint32_t libunits_flags(const struct libunits *t, uint32_t u)
{
    return rd32(unitp(t, u) + 12);
}

uint32_t libunits_relend(const struct libunits *t, uint32_t u)
{
    return u + 1 < t->nunits ? libunits_relfirst(t, u + 1) : t->nrelocs;
}

uint32_t libunits_relsite(const struct libunits *t, uint32_t r)
{
    return rd32(relocp(t, r));
}

uint32_t libunits_reltarget(const struct libunits *t, uint32_t r)
{
    return rd32(relocp(t, r) + 4);
}

int libunits_read(struct libunits *t, const void *data, uint32_t size)
{
    const unsigned char *p = data;
    uint32_t u, r, prevend = 0, prevrel = 0;

    t->data = p;
    t->size = size;
    if (size < LIBUNITS_HEADSIZE || rd32(p) != LIBUNITS_MAGIC
        || (p[4] << 8 | p[5]) != LIBUNITS_VERSION)
        return -1;
    t->libnum = (uint16_t)(p[6] << 8 | p[7]);
    t->codelen = rd32(p + 8);
    t->crc = rd32(p + 12);
    t->nunits = rd32(p + 16);
    t->nrelocs = rd32(p + 20);
    /* the counts within the size, without an overflow */
    if (t->nunits > (size - LIBUNITS_HEADSIZE) / LIBUNITS_UNITSIZE)
        return -1;
    if (t->nrelocs > (size - LIBUNITS_HEADSIZE - t->nunits * (uint32_t)LIBUNITS_UNITSIZE)
                     / LIBUNITS_RELOCSIZE)
        return -1;
    for (u = 0; u < t->nunits; u++) {
        uint32_t start = libunits_start(t, u), end = libunits_end(t, u);
        uint32_t first = libunits_relfirst(t, u), last;

        if (start >= end || start < prevend || first != prevrel)
            return -1;
        last = libunits_relend(t, u);
        if (last < first || last > t->nrelocs)
            return -1;
        for (r = first; r < last; r++) {
            uint32_t site = libunits_relsite(t, r);

            if (site < start || end - start < 4 || site > end - 4
                || libunits_reltarget(t, r) >= t->nunits)
                return -1;
        }
        prevend = end;
        prevrel = last;
    }
    return prevrel == t->nrelocs ? 0 : -1;
}

int libunits_match(const struct libunits *t, uint16_t libnum, uint32_t codelen,
                   const uint32_t *crc)
{
    return t->libnum == libnum && t->codelen == codelen && (!crc || t->crc == *crc);
}

uint32_t libunits_find(const struct libunits *t, uint32_t off)
{
    uint32_t lo = 0, hi = t->nunits;

    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;

        if (off < libunits_start(t, mid))
            hi = mid;
        else if (off >= libunits_end(t, mid))
            lo = mid + 1;
        else
            return mid;
    }
    return LIBUNITS_NONE;
}

/* unit u given the next address of the library area and copied; marked
   as not done (bit 0) */
static uint32_t assign(const struct libunits *t, uint32_t *addr, uint32_t u, uint32_t *lib,
                       const struct libunits_ops *ops)
{
    uint32_t start = libunits_start(t, u), len = libunits_end(t, u) - start;
    uint32_t a = (*lib + 1) & ~1UL;

    *lib = a + ((len + 1) & ~1UL);
    addr[u] = a | 1;
    ops->copy(ops->ctx, start, len, a);
    return a;
}

uint32_t libunits_place(const struct libunits *t, uint32_t *addr, uint32_t u, uint32_t *lib,
                        const struct libunits_ops *ops)
{
    uint32_t result;

    if (addr[u])
        return addr[u] & ~1UL;
    result = assign(t, addr, u, lib, ops);
    for (;;) {
        /* the work list: the placed unit not done with the lowest
           address, so in the order of placement */
        uint32_t v, w = LIBUNITS_NONE, r, last, base, start;

        for (v = 0; v < t->nunits; v++)
            if ((addr[v] & 1) && (w == LIBUNITS_NONE || addr[v] < addr[w]))
                w = v;
        if (w == LIBUNITS_NONE)
            break;
        addr[w] &= ~1UL;
        base = addr[w];
        start = libunits_start(t, w);
        last = libunits_relend(t, w);
        for (r = libunits_relfirst(t, w); r < last; r++) {
            uint32_t site = libunits_relsite(t, r), target = libunits_reltarget(t, r);
            uint32_t at = addr[target] ? addr[target] & ~1UL : assign(t, addr, target, lib, ops);
            uint32_t dest = base + (site - start);

            ops->writel(ops->ctx, dest,
                        at + (ops->readl(ops->ctx, site) - libunits_start(t, target)));
            ops->reloc(ops->ctx, dest);
        }
    }
    return result;
}
