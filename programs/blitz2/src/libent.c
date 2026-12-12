/*
 * libent.c - the entry table of a library (libent.h; change
 * acidlibs-on-demand, design D14).
 */
#include "libent.h"
#include "libhdr.h"

#include <stddef.h>

/* big-endian words and longs at even offsets: direct on the 68000, byte
   by byte elsewhere (the host tests) */
#if defined(__m68k__)
#define get16(p) (*(const uint16_t *)(const void *)(p))
#define get32(p) (*(const uint32_t *)(const void *)(p))
#else
static uint16_t get16(const uint8_t *p)
{
    return (uint16_t)(p[0] << 8 | p[1]);
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}
#endif

#define MAXDEPTH 16                     /* prefixes on one way */

struct build {
    const uint8_t *h;
    uint32_t lim, cs;
    uint32_t *work;
    uint32_t n;                         /* offsets at the front of work */
    uint32_t cap;                       /* longs for them */
    int full;
};

static uint32_t sortuniq(uint32_t *a, uint32_t n);

/* an offset into the list at the front of the work area; when it is
   full, each offset kept once */
static void add(struct build *b, uint32_t off)
{
    if (b->n == b->cap) {
        b->n = sortuniq(b->work, b->n);
        if (b->n == b->cap) {
            b->full = 1;
            return;
        }
    }
    b->work[b->n++] = off;
}

/* the routines of a sub record of the walk: before, routine, after */
static void addsub(void *ctx, uint32_t pos)
{
    struct build *b = ctx;
    uint32_t k, v;

    for (k = 0; k < 12; k += 4) {
        v = get32(b->h + pos + k) & ~(uint32_t)1;
        if (v >= b->cs && v < b->lim && b->lim - v >= 2)
            add(b, v);
    }
}

/* sorted, each offset once: the new count */
static uint32_t sortuniq(uint32_t *a, uint32_t n)
{
    uint32_t gap, i, j, v, m;

    for (gap = n / 2; gap; gap = gap == 2 ? 1 : gap * 5 / 11)
        for (i = gap; i < n; i++) {
            v = a[i];
            for (j = i; j >= gap && a[j - gap] > v; j -= gap)
                a[j] = a[j - gap];
            a[j] = v;
        }
    for (i = m = 0; i < n; i++)
        if (!m || a[m - 1] != a[i])
            a[m++] = a[i];
    return m;
}

/* the word at off is read: the offset taken when it lies in the code */
static int word(struct build *b, uint32_t off)
{
    if ((off & 1) || off < b->cs || b->lim < 2 || off > b->lim - 2 || off > 0xfffe)
        return 0;
    add(b, off);
    return 1;
}

/* the words the readers read from the routine at s on every way */
static void explore(struct build *b, uint32_t s)
{
    struct {
        uint32_t off;
        uint16_t len, depth;
    } st[MAXDEPTH + 1];
    unsigned sp = 0;
    uint32_t off, o, end;
    uint16_t w, len, depth;

    st[sp].off = s;
    st[sp].len = 0;
    st[sp++].depth = 0;
    while (sp) {
        sp--;
        off = st[sp].off;
        len = st[sp].len;
        depth = st[sp].depth;
        for (;;) {
            if (!word(b, off))
                break;                  /* outside the code: left out */
            w = get16(b->h + off);
            if ((w >> 8) != 0xa0) {
                if (len) {
                    /* the inline code: at least one word */
                    end = off + (uint32_t)(int32_t)(int16_t)len;
                    for (o = off + 2; (int32_t)o < (int32_t)end; o += 2)
                        if (!word(b, o))
                            break;
                }
                break;
            }
            if (depth++ == MAXDEPTH)
                break;
            if ((w & 0xff) != 1) {
                /* $A000: the length of the inline code */
                if (!word(b, off + 2))
                    break;
                len = get16(b->h + off + 2);
                off += 4;
                continue;
            }
            /* $A001: the Blitz mode variant's offset; the Amiga mode
               goes on behind it */
            if (!word(b, off + 2) || !word(b, off + 4))
                break;
            if (sp < MAXDEPTH) {
                st[sp].off = get32(b->h + off + 2);
                st[sp].len = len;
                st[sp++].depth = depth;
            }
            off += 6;
        }
    }
}

/* the bytes of the item of offset o behind the offset prev */
static uint32_t itemsize(uint32_t prev, uint32_t o)
{
    return o > prev && o - prev <= 2 * 255 ? 3 : 5;
}

uint32_t libent_build(const uint8_t *h, uint32_t lim, uint32_t hdrlen, uint32_t cs, uint32_t *work,
                      uint32_t nwork, uint32_t *size)
{
    struct build b;
    struct libhdr_ent e;
    uint32_t p, i, ns, prev, bytes;
    int rc;

    *size = 0;
    b.h = h;
    b.lim = lim;
    b.cs = cs;
    b.work = work;
    b.n = 0;
    b.cap = nwork;
    b.full = 0;
    if (cs > lim)
        return 0;
    /* the routines of the sub records, each once, moved to the end of
       the work area */
    p = LIBHDR_STRUCT;
    while ((rc = libhdr_next(h, hdrlen, &p, &e, addsub, &b)) > 0)
        ;
    if (rc < 0 || b.full)
        return 0;
    ns = sortuniq(work, b.n);
    for (i = ns; i-- > 0;)
        work[nwork - ns + i] = work[i];
    b.n = 0;
    b.cap = nwork - ns;
    /* the words of each */
    for (i = 0; i < ns; i++)
        explore(&b, work[nwork - ns + i]);
    if (b.full)
        return 0;
    b.n = sortuniq(work, b.n);
    if (!b.n || b.n > 0xffff)
        return 0;
    bytes = 2;
    prev = cs;
    for (i = 0; i < b.n; i++) {
        bytes += itemsize(prev, work[i]);
        prev = work[i];
    }
    *size = (bytes + 1) & ~(uint32_t)1;
    return b.n;
}

void libent_write(const uint8_t *h, uint32_t cs, const uint32_t *work, uint32_t n, uint8_t *out)
{
    uint32_t i, o, prev = cs;
    uint8_t *q = out + 2;

    out[0] = (uint8_t)(n >> 8);
    out[1] = (uint8_t)n;
    for (i = 0; i < n; i++) {
        o = work[i];
        if (itemsize(prev, o) == 3) {
            *q++ = (uint8_t)((o - prev) >> 1);
        } else {
            *q++ = 0;
            *q++ = (uint8_t)(o >> 8);
            *q++ = (uint8_t)o;
        }
        *q++ = h[o];
        *q++ = h[o + 1];
        prev = o;
    }
    if ((q - out) & 1)
        *q = 0;
}

int libent_get(const uint8_t *tab, uint32_t cs, uint32_t off, uint8_t *buf, uint32_t len)
{
    const uint8_t *q = tab + 2;
    uint32_t n = (uint32_t)tab[0] << 8 | tab[1], i, o = cs;

    if ((off & 1) || (len & 1) || !len)
        return 0;
    for (i = 0; i < n; i++, q += 2) {
        if (*q) {
            o += (uint32_t)*q++ << 1;
        } else {
            o = (uint32_t)q[1] << 8 | q[2];
            q += 3;
        }
        if (o < off)
            continue;
        if (o != off)
            return 0;                   /* a word missing */
        *buf++ = q[0];
        *buf++ = q[1];
        off += 2;
        if (!(len -= 2))
            return 1;
    }
    return 0;
}

/* ------------------------------------------------ the tokejsr table */

#define TOKSEEN 64

/* the entry of the relocation at off: the form with the error check flag
   in bit 15 (*form) and the token (*tok); 0: no tokejsr */
static int tokent(const uint8_t *h, uint32_t cs, uint32_t errchk, uint32_t off, uint16_t *form, uint16_t *tok)
{
    uint16_t w;

    if (off < cs)
        return 0;                       /* a compacted header's: not one */
    w = get16(h + off);
    if (!(w & 0x8000))
        return 0;
    w &= 0x7fff;
    if (errchk && off >= errchk)
        w |= 0x8000;
    *form = w;
    *tok = get16(h + off + 2);
    return 1;
}

/* a relocation at off in a header that is not compacted: the compiler
   reads its word from the header in memory (relocw), which is the file's
   or a link fixlibs wrote (an address, below $80000000 as in the
   original, whose header was relocated): 1 when that word is not
   negative, as in the file; 0 for a negative word in the file and for a
   field of the structure or the max-info block that the compiler sets
   (only initsub, finitsub and errchkoff of the structure are taken) */
static int hdrword(const uint8_t *h, uint32_t cs, uint32_t off)
{
    if (get16(h + off) & 0x8000)
        return 0;
    if (off < 48)
        return off == 22 || off == 28 || off == 44;
    return off + 6 < cs;
}

uint32_t libtok_build(const uint8_t *h, uint32_t lim, uint32_t hdrlen, uint32_t cs, const uint8_t *rel,
                      uint32_t nrel, uint8_t *out)
{
    uint32_t errchk = get32(h + 44), i, j, n = 0, off, key;
    uint32_t seen[TOKSEEN];             /* the first entries, for the test of a
                                           double (behind them: the relocations) */
    uint16_t form, tok, f2, t2;

    /* every relocation checked before an entry is written: out has the
       bytes of a call with out NULL */
    if (nrel >= LIBTOK_NONE)
        n = LIBTOK_NONE;
    for (i = 0; i < nrel && n != LIBTOK_NONE; i++) {
        off = get32(rel + 4 * i);
        if (off > lim || lim - off < 4 || (hdrlen == cs && off < cs && !hdrword(h, cs, off))) {
            n = LIBTOK_NONE;            /* not taken from the image */
            break;
        }
    }
    for (i = 0; i < nrel && n != LIBTOK_NONE; i++) {
        off = get32(rel + 4 * i);
        if (!tokent(h, cs, errchk, off, &form, &tok))
            continue;
        key = (uint32_t)form << 16 | tok;
        if (n <= TOKSEEN) {
            for (j = 0; j < n && seen[j] != key; j++)
                ;
            if (j < n)
                continue;               /* the entry is there */
            if (n < TOKSEEN)
                seen[n] = key;
        } else {
            for (j = 0; j < i; j++)
                if (tokent(h, cs, errchk, get32(rel + 4 * j), &f2, &t2) && f2 == form && t2 == tok)
                    break;
            if (j < i)
                continue;
        }
        if (out) {
            uint8_t *q = out + 2 + 4 * n;
            q[0] = (uint8_t)(form >> 8);
            q[1] = (uint8_t)form;
            q[2] = (uint8_t)(tok >> 8);
            q[3] = (uint8_t)tok;
        }
        n++;
    }
    if (out) {
        out[0] = (uint8_t)(n >> 8);
        out[1] = (uint8_t)n;
    }
    return n == LIBTOK_NONE ? 2 : 2 + 4 * n;
}

uint32_t libtok_count(const uint8_t *tab)
{
    return (uint32_t)tab[0] << 8 | tab[1];
}

uint32_t libtok_size(const uint8_t *tab)
{
    uint32_t n = libtok_count(tab);

    return n == LIBTOK_NONE ? 2 : 2 + 4 * n;
}
