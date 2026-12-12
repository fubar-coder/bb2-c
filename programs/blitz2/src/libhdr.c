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

/* the max-info block behind the end word at p: a long, if not 0 the
   !libfin block behind it; the end word, !libfin and the code start into
   *info */
static int maxinfo(const uint8_t *h, uint32_t lim, uint32_t p, struct libhdr_info *info)
{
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
    struct libhdr_ent e;
    uint32_t p = LIBHDR_STRUCT, s;
    int r;

    info->entries = 0;
    info->tokens = 0;
    info->helptext = 0;
    while ((r = libhdr_next(h, lim, &p, &e, NULL, NULL)) > 0) {
        info->entries++;
        if (e.node) {
            info->tokens++;
            for (s = e.help; h[s]; s++)
                info->helptext++;
        }
    }
    if (r < 0)
        return -1;
    return maxinfo(h, lim, p, info);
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

/* The compaction (design D5, D13): each help text becomes one NUL and the
   pad to even; an entry with a token node loses removed = end - align(help
   + 1) bytes at help + 1.  A header offset x (not in a removed range)
   moves by the bytes removed in the entries that end at or below it.

   One walk of the header fills the work area: from its start three longs
   per entry with a token node (help, end, the bytes removed in front of
   it), from its end downwards the offsets of the sub records, both in the
   order of the header; between them a bitmap of the header relocations
   (bit r: a relocation at the even offset r, bit r + 1: one whose long is
   mapped).  One pass over the relocations makes every check, with binary
   searches in the tables; a second pass (apply only) maps the values;
   then the entries are moved forward.  The mapped longs lie where the
   walk does not read (struct blitzlib, a sub record, the max-info block;
   checked) and overlap no other relocation (checked), so each is mapped
   once from the value in the file. */

struct compact {
    uint32_t *ent;                      /* help, end, removed in front */
    uint32_t n;                         /* entries with a token node */
    uint32_t *sub;                      /* the i-th sub record at sub[-1 - i] */
    uint32_t nsub;
    uint32_t room;                      /* free longs between the two */
};

#define ENT_HELP(c, k) ((c)->ent[3 * (k)])
#define ENT_END(c, k) ((c)->ent[3 * (k) + 1])
#define ENT_FRONT(c, k) ((c)->ent[3 * (k) + 2])

/* the walk's sub records; room 0: the work area is full */
static void addsub(void *ctx, uint32_t pos)
{
    struct compact *c = ctx;

    if (!c->room)
        return;
    c->room--;
    c->sub[-1 - (int32_t)c->nsub++] = pos;
}

/* the first entry with a token node that ends above x (c->n: none) */
static uint32_t findent(const struct compact *c, uint32_t x)
{
    uint32_t lo = 0, hi = c->n, m;

    while (lo < hi) {
        m = (lo + hi) >> 1;
        if (ENT_END(c, m) > x)
            hi = m;
        else
            lo = m + 1;
    }
    return lo;
}

/* entry k loses bytes */
static int loses(const struct compact *c, uint32_t k)
{
    return ENT_END(c, k) > ((ENT_HELP(c, k) + 2) & ~(uint32_t)1);
}

/* x lies in the help text [help, end) of an entry that loses bytes */
static int inremoved(const struct compact *c, uint32_t x)
{
    uint32_t k = findent(c, x);

    return k < c->n && x >= ENT_HELP(c, k) && loses(c, k);
}

/* the long at r overlaps the help text of an entry that loses bytes */
static int overlaps(const struct compact *c, uint32_t r)
{
    uint32_t k;

    for (k = findent(c, r); k < c->n && ENT_HELP(c, k) < r + 4; k++)
        if (loses(c, k))
            return 1;
    return 0;
}

/* the long at r lies in a sub record (from its start to its last long) */
static int insub(const struct compact *c, uint32_t r)
{
    uint32_t lo = 0, hi = c->nsub, m;

    while (lo < hi) {                   /* behind the last one at or below r */
        m = (lo + hi) >> 1;
        if (c->sub[-1 - (int32_t)m] <= r)
            lo = m + 1;
        else
            hi = m;
    }
    return lo && r <= c->sub[-1 - (int32_t)(lo - 1)] + 8;
}

#define BIT(b, i) ((b)[(i) >> 5] >> ((i) & 31) & 1)
#define SETBIT(b, i) ((b)[(i) >> 5] |= (uint32_t)1 << ((i) & 31))

uint32_t libhdr_compact(uint8_t *h, uint32_t lim, const uint8_t *rel, uint32_t nrel, int apply,
                        uint32_t *work, uint32_t nwork)
{
    struct compact c;
    struct libhdr_info info;
    struct libhdr_ent e;
    uint32_t *bits, nbits, i, k, r, v, p, cs, d, cur, w, need, have, nf, fpos[7];
    int rc;

    /* the walk: the tables */
    c.ent = work;
    c.n = 0;
    c.sub = work + nwork;
    c.nsub = 0;
    c.room = nwork;
    p = LIBHDR_STRUCT;
    d = 0;
    while ((rc = libhdr_next(h, lim, &p, &e, addsub, &c)) > 0) {
        if (!e.node)
            continue;
        if (c.room < 3)
            return 0;                   /* the work area is too small */
        c.room -= 3;
        ENT_HELP(&c, c.n) = e.help;
        ENT_END(&c, c.n) = e.end;
        ENT_FRONT(&c, c.n) = d;
        c.n++;
        d += e.end - ((e.help + 2) & ~(uint32_t)1);
    }
    if (rc < 0 || maxinfo(h, lim, p, &info))
        return 0;
    cs = info.codestart;
    nbits = cs / 32 + 2;
    if (c.room < nbits)
        return 0;                       /* too small (a sub record lost) */
    bits = work + 3 * c.n;
    for (i = 0; i < nbits; i++)
        bits[i] = 0;

    /* the fields that need a relocation when they point into the header */
    nf = 0;
    fpos[nf++] = LIBHDR_INITSUB;
    fpos[nf++] = LIBHDR_FINITSUB;
    if (info.libfin)
        for (k = 0; k < 5; k++)
            fpos[nf++] = info.libfin + 4 * k;
    need = have = 0;
    for (k = 0; k < nf; k++) {
        v = get32(h + fpos[k]);
        if (v && v < cs)
            need |= (uint32_t)1 << k;
    }

    /* the checks, one pass over the relocations */
    for (i = 0; i < nrel; i++) {
        r = get32(rel + 4 * i);
        if (lim < 4 || r > lim - 4)
            return 0;
        if (r >= cs)
            continue;
        if (r & 1)
            return 0;
        v = get32(h + r);
        if (v & 0x80000000u)
            return 0;                   /* uselib3a would test its high word
                                           at the file's position (relocw) */
        for (k = 0; k < nf; k++)
            if (fpos[k] == r)
                have |= (uint32_t)1 << k;
        if (overlaps(&c, r))
            return 0;                   /* in a help text that loses bytes */
        if (r >= 2 && BIT(bits, r - 1))
            return 0;                   /* overlaps a mapped long at r - 2 */
        if (BIT(bits, r + 3))
            return 0;                   /* ... at r + 2 */
        SETBIT(bits, r);
        if (v >= cs)
            continue;
        /* a mapped long */
        if (inremoved(&c, v))
            return 0;                   /* its value in a removed help text */
        if (BIT(bits, r + 1))
            return 0;                   /* twice: would be mapped twice */
        if ((r >= 2 && BIT(bits, r - 2)) || BIT(bits, r + 2))
            return 0;                   /* overlaps another relocation */
        SETBIT(bits, r + 1);
        if (!(r + 4 <= LIBHDR_STRUCT || (r >= info.endword + 2 && r + 4 <= cs) || insub(&c, r)))
            return 0;                   /* where the walk reads */
    }
    if (need & ~have)
        return 0;                       /* into the header without a relocation */
    if (!apply)
        return cs - d;

    /* the values */
    for (i = 0; i < nrel; i++) {
        r = get32(rel + 4 * i);
        if (r >= cs)
            continue;
        v = get32(h + r);
        if (v >= cs)
            continue;
        k = findent(&c, v);             /* the entries in front of it end at
                                           or below v */
        v -= k < c.n ? ENT_FRONT(&c, k) : d;
        put32(h + r, v);
    }

    /* the entries moved forward (the writes stay behind the reads) */
    cur = w = 0;
    for (k = 0; k < c.n; k++) {
        while (cur < ENT_HELP(&c, k))
            h[w++] = h[cur++];          /* up to the NUL of the name */
        h[w++] = 0;                     /* the empty help text */
        if (w & 1)
            h[w++] = 0;
        cur = ENT_END(&c, k);
    }
    while (cur < cs)
        h[w++] = h[cur++];
    return w;
}
