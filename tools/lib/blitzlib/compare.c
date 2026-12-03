/*
 * compare.c - comparing the declaration parts of two builds of a library,
 * see blitzlib.h (blitzlib_compare).
 */
#include <limits.h>
#include <string.h>
#include "blitzlib.h"

/* the region of the end of the table (region) */
#define END_OF_TABLE LONG_MAX

/* a region of the declaration part, [from, to) */
struct region {
    uint32_t from, to;
};

/* region r of lib: -1 the header, k entry k of the token table,
   END_OF_TABLE the end of the table (the $FFFF and !libfin) */
static struct region region(const struct blitzlib *lib, long r)
{
    uint32_t end = lib->libfin ? lib->libfin - 2 : lib->codestart - 6;
    struct region g;

    if (r < 0) {
        g.from = 0;
        g.to = 0x30;
    } else if (r < (long)lib->nentries) {
        g.from = lib->entries[r].offset;
        g.to = r + 1 < (long)lib->nentries ? lib->entries[r + 1].offset : end;
    } else {
        g.from = end;
        g.to = lib->codestart;
    }
    return g;
}

/* "NAME: REGION" of region r of lib */
static void where(const struct blitzlib *lib, long r, const char *name, FILE *out)
{
    fprintf(out, "%s: ", name);
    if (r < 0)
        fputs("header", out);
    else if (r < (long)lib->nentries) {
        const struct blitzlib_entry *e = &lib->entries[r];

        fprintf(out, "entry %ld", r);
        if (lib->libnum & 0x8000)
            fprintf(out, " ($%04X)", (unsigned)(be16(lib->code + 0x0E) + r) & 0xFFFF);
        fprintf(out, " %s", e->name ? e->name : "(nullsub)");
    } else
        fputs("end of the table", out);
}

/* " +$I" of the offset i inside region r (the header two digits) */
static void at(long r, uint32_t i, FILE *out)
{
    fprintf(out, r < 0 ? " +$%02X: " : " +$%X: ", (unsigned)i);
}

/* the kind of the byte at p of lib; only a declaration byte has its value */
static void kind(const struct blitzlib *lib, uint32_t p, FILE *out)
{
    if (lib->mask[p] == BLITZLIB_DECL)
        fprintf(out, "declaration byte $%02X", lib->code[p]);
    else if (lib->mask[p] == BLITZLIB_CODE)
        fputs("code offset", out);
    else
        fputs("run time byte", out);
}

/* bytes of different kinds at offset i of region r */
static void kinds(const struct blitzlib *a, const struct blitzlib *b, long r, uint32_t i,
                  uint32_t pa, uint32_t pb, const char *name, FILE *out)
{
    where(a, r, name, out);
    at(r, i, out);
    kind(a, pa, out);
    fputs(" != ", out);
    kind(b, pb, out);
    fputc('\n', out);
}

/* compares region r of a with region r of b, each from its own offset:
   the first difference inside the shorter one and a difference of their
   lengths, one message each; returns the number of messages */
static int compare_region(const struct blitzlib *a, const struct blitzlib *b, long r,
                          const char *name, FILE *out)
{
    struct region ga = region(a, r), gb = region(b, r);
    uint32_t la = ga.to - ga.from, lb = gb.to - gb.from;
    uint32_t n = la < lb ? la : lb, i;
    int diffs = 0;

    for (i = 0; i < n; i++) {
        uint32_t pa = ga.from + i, pb = gb.from + i, j;
        uint8_t m = a->mask[pa];

        if (m != b->mask[pb]) {
            kinds(a, b, r, i, pa, pb, name, out);
            diffs++;
            break;
        }
        if (m == BLITZLIB_DECL) {
            if (a->code[pa] != b->code[pb]) {
                where(a, r, name, out);
                at(r, i, out);
                fprintf(out, "$%02X != $%02X\n", a->code[pa], b->code[pb]);
                diffs++;
                break;
            }
            continue;
        }
        if (m != BLITZLIB_CODE)
            continue;
        /* a code offset (a long): only set or not */
        for (j = 1; j < 4 && i + j < n && a->mask[pa + j] == b->mask[pb + j]; j++)
            ;
        if (j < 4) {
            if (i + j < n) {
                kinds(a, b, r, i + j, pa + j, pb + j, name, out);
                diffs++;
            }
            /* else the shorter region ends inside the long: the length
               message below */
            break;
        }
        if (!be32(a->code + pa) != !be32(b->code + pb)) {
            where(a, r, name, out);
            at(r, i, out);
            fputs("code offset set in only one of them\n", out);
            diffs++;
            break;
        }
        i += 3;
    }
    if (la != lb) {
        where(a, r, name, out);
        fprintf(out, ": $%X != $%X bytes\n", (unsigned)la, (unsigned)lb);
        diffs++;
    }
    return diffs;
}

static unsigned decl_relocs(const struct hunk *h, uint32_t codestart)
{
    unsigned n = 0;
    uint32_t i;

    for (i = 0; i < h->nrelocs; i++)
        n += h->reloc_offset[i] < codestart;
    return n;
}

int blitzlib_compare(const struct hunk *orig, const struct hunk *new, const char *name, FILE *out)
{
    struct blitzlib a, b;
    char err[200];
    unsigned n;
    long r;
    int diffs = 0;
    unsigned ra, rb;

    if (blitzlib_read(orig, &a, err, sizeof err)) {
        fprintf(out, "%s: original: %s\n", name, err);
        return -1;
    }
    if (blitzlib_read(new, &b, err, sizeof err)) {
        fprintf(out, "%s: %s\n", name, err);
        blitzlib_free(&a);
        return -1;
    }
    /* the header, the entries both have, the end of the table */
    n = a.nentries < b.nentries ? a.nentries : b.nentries;
    for (r = -1; r < (long)n; r++)
        diffs += compare_region(&a, &b, r, name, out);
    diffs += compare_region(&a, &b, END_OF_TABLE, name, out);
    if (a.nentries != b.nentries) {
        diffs++;
        fprintf(out, "%s: %u entries != %u\n", name, a.nentries, b.nentries);
    }
    if (a.codestart != b.codestart) {
        diffs++;
        fprintf(out, "%s: declaration part $%X != $%X bytes\n", name, (unsigned)a.codestart,
                (unsigned)b.codestart);
    }
    ra = decl_relocs(orig, a.codestart);
    rb = decl_relocs(new, b.codestart);
    if (ra != rb) {
        diffs++;
        fprintf(out, "%s: relocations in the declaration part %u != %u\n", name, ra, rb);
    }
    blitzlib_free(&a);
    blitzlib_free(&b);
    return diffs;
}
long blitzlib_intended_list(char *text, const char **lines, size_t max)
{
    size_t n = 0;
    char *p = text, *e;

    while (*p) {
        e = strchr(p, '\n');
        if (e)
            *e = 0;
        if (*p && *p != '#') {
            if (n == max)
                return -1;
            lines[n++] = p;
        }
        if (!e)
            break;
        p = e + 1;
    }
    return (long)n;
}

int blitzlib_intended(const char *msgs, const char *const *intended, size_t n,
                      unsigned char *seen, FILE *out)
{
    const char *p = msgs, *e;
    size_t len, k;
    int other = 0;

    while (*p) {
        e = strchr(p, '\n');
        len = e ? (size_t)(e - p) : strlen(p);
        for (k = 0; k < n; k++)
            if (strlen(intended[k]) == len && !memcmp(intended[k], p, len))
                break;
        if (k < n) {
            seen[k] = 1;
            fprintf(out, "intended: %.*s\n", (int)len, p);
        } else {
            other++;
            fprintf(out, "%.*s\n", (int)len, p);
        }
        if (!e)
            break;
        p = e + 1;
    }
    return other;
}

int blitzlib_intended_stale(const char *const *intended, size_t n, const unsigned char *seen,
                            FILE *out)
{
    size_t k;
    int stale = 0;

    for (k = 0; k < n; k++)
        if (!seen[k]) {
            fprintf(out, "intended difference not found: %s\n", intended[k]);
            stale++;
        }
    return stale;
}
