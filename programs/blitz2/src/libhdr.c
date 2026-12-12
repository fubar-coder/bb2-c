/*
 * libhdr.c - the header of a Blitz library (libhdr.h): the walk of
 * fixlibs (asmlibs.c, blitz2.s:6525) with bounds checks, the compaction
 * without help texts, the help text of an entry.
 */
#include "libhdr.h"

#include <stddef.h>

/* big-endian words and longs at even offsets: direct on the 68000, byte
   by byte elsewhere (the host tests) */
#if defined(__m68k__)
#define get16(p) (*(const uint16_t *)(const void *)(p))
#define get32(p) (*(const uint32_t *)(const void *)(p))
#define put32(p, v) (*(uint32_t *)(void *)(p) = (v))
#else
static uint16_t get16(const uint8_t *p)
{
    return (uint16_t)(p[0] << 8 | p[1]);
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}
#endif

int libhdr_split(const uint8_t *img, uint32_t len, struct libhdr_file *f)
{
    const uint8_t *rb;
    uint32_t n, rest, i, r;

    if (len < 32)
        return -1;
    n = get32(img + 28);                /* the hunk's long words */
    if (n > (len - 32) / 4)
        return -1;
    f->hunk = 32;
    f->hunklen = n * 4;
    f->relocs = 0;
    f->nrelocs = 0;
    rest = len - 32 - f->hunklen;
    if (rest <= 12)
        return 0;                       /* no relocations (linklibgroup) */
    rb = img + 32 + f->hunklen;
    if (get32(rb) != LIBHDR_RELOC32)
        return -1;
    n = get32(rb + 4);
    if (n > (rest - 12) / 4)
        return -1;                      /* the block is cut */
    for (i = 0; i < n; i++) {
        r = get32(rb + 12 + 4 * i);
        if (f->hunklen < 4 || r > f->hunklen - 4)
            return -1;                  /* not a long in the hunk */
    }
    f->relocs = 32 + f->hunklen + 12;
    f->nrelocs = n;
    return 0;
}

/* skiplibreg with bounds: the register list at p (pairs of words up to a
   0 word); the offset behind it, 0 when it runs past lim */
static uint32_t libreg(const uint8_t *h, uint32_t lim, uint32_t p)
{
    for (;;) {
        if (lim - p < 2)
            return 0;
        if (!get16(h + p))
            return p + 2;
        if (lim - p < 4)
            return 0;
        p += 4;
    }
}

/* the sub record at p (12 bytes): the offset behind it, 0 past lim */
static uint32_t subrec(uint32_t lim, uint32_t p, libhdr_subfn sub, void *ctx)
{
    if (!p || lim - p < 12)
        return 0;
    if (sub)
        sub(ctx, p);
    return p + 12;
}

/* a string at p: the offset behind its NUL, 0 when it runs past lim */
static uint32_t skipstr(const uint8_t *h, uint32_t lim, uint32_t p)
{
    while (p < lim)
        if (!h[p++])
            return p;
    return 0;
}

int libhdr_next(const uint8_t *h, uint32_t lim, uint32_t *pos, struct libhdr_ent *e,
                libhdr_subfn sub, void *ctx)
{
    uint32_t p = *pos;
    uint16_t kind, f;

    if (p > lim || lim - p < 2)
        return -1;
    kind = get16(h + p);
    e->start = p;
    e->kind = kind;
    e->node = 0;
    e->help = 0;
    if (kind & 0x8000)
        return 0;                       /* the end of the token table */
    if (lim - p < 6)
        return -1;
    p += 6;
    if (kind == 8) {
        /* the token node follows */
    } else if (!(kind & 15)) {
        /* a sub without a token node */
        p = subrec(lim, libreg(h, lim, p), sub, ctx);
        if (!p)
            return -1;
        e->end = *pos = p;
        return 1;
    } else if (kind & 4) {
        /* an Amiga library call: 4 bytes, a string ending at a byte with
           bit 7 set */
        if (lim - p < 4)
            return -1;
        p += 4;
        do {
            if (p >= lim)
                return -1;
        } while (!(h[p++] & 0x80));
        p = (p + 1) & ~(uint32_t)1;
    } else {
        /* a command or function: its forms */
        for (;;) {
            if (lim - p < 2)
                return -1;
            f = get16(h + p);
            p += 2;
            if (f & 0x8000)
                break;
            if (lim - p < (uint32_t)(f & 255) + 1)
                return -1;
            p = (p + (f & 255) + 1) & ~(uint32_t)1;
            p = subrec(lim, libreg(h, lim, p), sub, ctx);
            if (!p)
                return -1;
        }
    }
    /* the token node: next, number, name, help text, even */
    if (p > lim || lim - p < 6)
        return -1;
    e->node = p;
    p = skipstr(h, lim, p + 6);
    if (!p)
        return -1;
    e->help = p;
    p = skipstr(h, lim, p);
    if (!p)
        return -1;
    p = (p + 1) & ~(uint32_t)1;
    if (p > lim)
        return -1;
    e->end = *pos = p;
    return 1;
}

/* the walk to the end of the token table, the entry count into *info */
static int walk(const uint8_t *h, uint32_t lim, struct libhdr_info *info,
                libhdr_subfn sub, void *ctx)
{
    struct libhdr_ent e;
    uint32_t p = LIBHDR_STRUCT, s;
    int r;

    info->entries = 0;
    info->tokens = 0;
    info->helptext = 0;
    while ((r = libhdr_next(h, lim, &p, &e, sub, ctx)) > 0) {
        info->entries++;
        if (e.node) {
            info->tokens++;
            for (s = e.help; h[s]; s++)
                info->helptext++;
        }
    }
    if (r < 0)
        return -1;
    /* the max-info block: a long, if not 0 the !libfin block behind it */
    info->endword = p;
    p += 2;
    if (lim - p < 4)
        return -1;
    info->libfin = 0;
    if (get32(h + p)) {
        info->libfin = p;
        if (lim - p < LIBHDR_LIBFIN)
            return -1;
        p += LIBHDR_LIBFIN;
    } else {
        p += 4;
    }
    info->codestart = p;
    return 0;
}

int libhdr_walk(const uint8_t *h, uint32_t lim, struct libhdr_info *info)
{
    return walk(h, lim, info, NULL, NULL);
}

uint32_t libhdr_help(const uint8_t *h, uint32_t lim, uint16_t n, uint32_t *len)
{
    struct libhdr_ent e;
    uint32_t p = LIBHDR_STRUCT, s;

    for (;;) {
        if (libhdr_next(h, lim, &p, &e, NULL, NULL) <= 0)
            return 0;
        if (!n--)
            break;
    }
    if (!e.node)
        return 0;
    for (s = e.help; h[s]; s++)
        ;
    *len = s - e.help;
    return e.help;
}

/* ------------------------------------------------------------ compaction */

/* The compaction (design D5): each help text becomes one NUL and the pad
   to even; an entry with a token node loses removed = end - align(help +
   1) bytes at help + 1.  A header offset x (not in a removed range) moves
   by the bytes removed in front of it.  Phase A checks everything without
   writing; phase B maps the values of the relocated header longs that
   point into the header, in h, range by range (each value is mapped once:
   the mapped value lies below the ranges that follow); phase C moves
   the entries forward.  The relocated longs that are mapped lie where the
   walk does not read (struct blitzlib, a sub record, the max-info block;
   checked in phase A), so phases B and C walk the same table; the one
   long the walk reads, the first of !libfin, stays not 0. */

struct compact {
    const uint8_t *h;
    const uint8_t *rel;
    uint32_t nrel;
    uint32_t cs;                        /* the code start */
    uint32_t inplace;                   /* mapped relocations where the walk
                                           does not read */
};

/* the offset of relocation i */
#define RELOC(c, i) get32((c)->rel + 4 * (i))

/* relocation r marks a header long that is mapped: its value lies below
   the code start */
static int mapped(const struct compact *c, uint32_t r)
{
    return r < c->cs && get32(c->h + r) < c->cs;
}

/* phase A, for each sub record: the mapped relocations in it */
static void subcount(void *ctx, uint32_t pos)
{
    struct compact *c = ctx;
    uint32_t i, r;

    for (i = 0; i < c->nrel; i++) {
        r = RELOC(c, i);
        if (r >= pos && r <= pos + 8 && mapped(c, r))
            c->inplace++;
    }
}

/* phase A for the help text of an entry that loses bytes, [lo, hi): no
   header relocation in it, no mapped value pointing into it */
static int keepsout(const struct compact *c, uint32_t lo, uint32_t hi)
{
    uint32_t i, r, v;

    for (i = 0; i < c->nrel; i++) {
        r = RELOC(c, i);
        if (r >= c->cs)
            continue;
        if (r < hi && r + 4 > lo)
            return 0;
        v = get32(c->h + r);
        if (v < c->cs && v >= lo && v < hi)
            return 0;
    }
    return 1;
}

/* phase A: an offset field at pos that points into the header has a
   relocation */
static int fieldok(const struct compact *c, uint32_t pos)
{
    uint32_t v = get32(c->h + pos), i;

    if (!v || v >= c->cs)
        return 1;
    for (i = 0; i < c->nrel; i++)
        if (RELOC(c, i) == pos)
            return 1;
    return 0;
}

/* phase B: the mapped values in [lo, hi) moved down by d */
static void mapvals(uint8_t *h, const struct compact *c, uint32_t lo, uint32_t hi, uint32_t d)
{
    uint32_t i, r, v;

    if (!d)
        return;
    for (i = 0; i < c->nrel; i++) {
        r = RELOC(c, i);
        if (r >= c->cs)
            continue;
        v = get32(h + r);
        if (v >= lo && v < hi && v < c->cs)
            put32(h + r, v - d);
    }
}

uint32_t libhdr_compact(uint8_t *h, uint32_t lim, const uint8_t *rel, uint32_t nrel, int apply)
{
    struct compact c;
    struct libhdr_info info;
    struct libhdr_ent e;
    uint32_t i, j, r, p, lo, d, cur, w, nm, k;

    c.h = h;
    c.rel = rel;
    c.nrel = nrel;
    c.inplace = 0;
    /* phase A: the walk, the relocations, the fields */
    if (walk(h, lim, &info, NULL, NULL))
        return 0;
    c.cs = info.codestart;
    nm = 0;
    for (i = 0; i < nrel; i++) {
        r = RELOC(&c, i);
        if (lim < 4 || r > lim - 4)
            return 0;
        if (r >= c.cs)
            continue;
        if (r & 1)
            return 0;
        if (get32(h + r) & 0x80000000u)
            return 0;                   /* uselib3a would test its high word
                                           at the file's position (relocw) */
        if (!mapped(&c, r))
            continue;
        nm++;
        for (j = 0; j < i; j++)
            if (RELOC(&c, j) == r)
                return 0;               /* twice: would be mapped twice */
        if (r + 4 <= LIBHDR_STRUCT || (r >= info.endword + 2 && r + 4 <= c.cs))
            c.inplace++;
    }
    if (nm && walk(h, lim, &info, subcount, &c))
        return 0;
    if (c.inplace != nm)
        return 0;                       /* a mapped long where the walk reads */
    if (!fieldok(&c, LIBHDR_INITSUB) || !fieldok(&c, LIBHDR_FINITSUB))
        return 0;
    if (info.libfin)
        for (k = 0; k < 5; k++)
            if (!fieldok(&c, info.libfin + 4 * k))
                return 0;
    p = LIBHDR_STRUCT;
    d = 0;
    while (libhdr_next(h, lim, &p, &e, NULL, NULL) > 0) {
        if (!e.node)
            continue;
        lo = (e.help + 2) & ~(uint32_t)1;
        if (e.end > lo && !keepsout(&c, e.help, e.end))
            return 0;
        d += e.end - lo;
    }
    if (!apply)
        return c.cs - d;

    /* phase B: the values */
    p = LIBHDR_STRUCT;
    lo = 0;
    d = 0;
    while (libhdr_next(h, lim, &p, &e, NULL, NULL) > 0) {
        if (!e.node)
            continue;
        mapvals(h, &c, lo, e.end, d);
        lo = e.end;
        d += e.end - ((e.help + 2) & ~(uint32_t)1);
    }
    mapvals(h, &c, lo, c.cs, d);

    /* phase C: the entries moved forward (each entry is read before it is
       written over; the writes stay behind the reads) */
    p = LIBHDR_STRUCT;
    cur = w = 0;
    while (libhdr_next(h, lim, &p, &e, NULL, NULL) > 0) {
        if (!e.node)
            continue;
        while (cur < e.help)
            h[w++] = h[cur++];          /* up to the NUL of the name */
        h[w++] = 0;                     /* the empty help text */
        if (w & 1)
            h[w++] = 0;
        cur = e.end;
    }
    while (cur < c.cs)
        h[w++] = h[cur++];
    return w;
}
