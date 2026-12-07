/*
 * ffpref.c - the mathffp reference data: the generator's text read, the
 * binary file written and read (ffpref.h).
 */
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ffpref.h"

#define MANT 0xffffff00u
#define MAGIC "FFPROM01"
#define HEAD 28
#define UN_SIZE 26
#define BIN_SIZE 24
#define FLT_SIZE 9

static void say(char *err, size_t errlen, const char *fmt, ...)
{
    va_list ap;

    if (!errlen)
        return;
    va_start(ap, fmt);
    vsnprintf(err, errlen, fmt, ap);
    va_end(ap);
}

void ffpref_free(struct ffpref *r)
{
    free(r->un);
    free(r->bin);
    free(r->flt);
    memset(r, 0, sizeof *r);
}

/* ------------------------------------------------------------------ the text */

/* the fields of one line, separated by single spaces */
struct fields {
    const char *f[24];
    size_t len[24];
    size_t n;
};

static int split(const char *l, size_t len, struct fields *fs)
{
    size_t i = 0;

    fs->n = 0;
    while (i < len) {
        size_t k = i;

        while (k < len && l[k] != ' ')
            k++;
        if (k == i || fs->n == 24)
            return -1;  /* an empty field (two spaces, a space at an end) */
        fs->f[fs->n] = l + i;
        fs->len[fs->n++] = k - i;
        i = k + (k < len);
        if (k + 1 == len)
            return -1;  /* a space at the end */
    }
    return 0;
}

static int is(const struct fields *fs, size_t k, const char *s)
{
    return fs->len[k] == strlen(s) && !memcmp(fs->f[k], s, fs->len[k]);
}

/* exactly 8 lower-case hex digits */
static int hex8(const char *s, size_t len, uint32_t *v)
{
    uint32_t x = 0;

    if (len != 8)
        return -1;
    for (size_t i = 0; i < 8; i++) {
        char c = s[i];

        if (c >= '0' && c <= '9')
            x = x << 4 | (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f')
            x = x << 4 | (uint32_t)(c - 'a' + 10);
        else
            return -1;
    }
    *v = x;
    return 0;
}

/* a decimal number in -2^31..2^31-1 (no leading zero, no "-0") */
static int dec(const char *s, size_t len, int32_t *v)
{
    int neg = len && s[0] == '-';
    int64_t x = 0;
    size_t i = neg;

    if (i == len || (s[i] == '0' && len - i > 1) || (neg && s[i] == '0'))
        return -1;
    for (; i < len; i++) {
        if (s[i] < '0' || s[i] > '9')
            return -1;
        x = x * 10 + (s[i] - '0');
        if (x > 2147483648LL)
            return -1;
    }
    if (neg)
        x = -x;
    if (x > 2147483647LL)
        return -1;
    *v = (int32_t)x;
    return 0;
}

/* "VALUE/CC": VALUE hex (8 digits) or decimal, CC one hex digit */
static int result(const struct fields *fs, size_t k, int decimal, uint32_t *v, unsigned *cc)
{
    const char *s = fs->f[k];
    size_t len = fs->len[k];
    char c;

    if (len < 3 || s[len - 2] != '/')
        return -1;
    c = s[len - 1];
    if (c >= '0' && c <= '9')
        *cc = (unsigned)(c - '0');
    else if (c >= 'a' && c <= 'f')
        *cc = (unsigned)(c - 'a' + 10);
    else
        return -1;
    if (decimal) {
        int32_t x;

        if (dec(s, len - 2, &x))
            return -1;
        *v = (uint32_t)x;
        return 0;
    }
    return hex8(s, len - 2, v);
}

/* the pairs of the B lines: an open hash of (a, b) to the index in r->bin */
struct pairs {
    size_t *slot;               /* index + 1, 0 = free */
    size_t size;
};

static size_t pair_hash(uint32_t a, uint32_t b, size_t size)
{
    uint64_t h = ((uint64_t)a << 32 | b) * 0x9e3779b97f4a7c15ull;

    return (size_t)(h >> 20) & (size - 1);
}

int ffpref_parse(const char *text, size_t len, struct ffpref *r, char *err, size_t errlen)
{
    struct fields fs;
    struct pairs ps = { 0 };
    size_t pos = 0, line = 0, cap_un = 0, cap_bin = 0, cap_flt = 0, nu_lines = 0;
    long count = -1;
    int state = 0;              /* 0 ver, 1 count, 2 U, 3 B, 4 F */

    memset(r, 0, sizeof *r);
    while (pos < len) {
        const char *l = text + pos, *nl = memchr(l, '\n', len - pos);
        size_t ll = nl ? (size_t)(nl - l) : len - pos;

        pos += ll + (nl != NULL);
        line++;
        if (!nl) {
            say(err, errlen, "line %zu: the last line has no newline", line);
            goto bad;
        }
        if (split(l, ll, &fs) || !fs.n) {
            say(err, errlen, "line %zu: not fields separated by single spaces", line);
            goto bad;
        }
        if (is(&fs, 0, "ver")) {
            unsigned v, rv;
            char tail;
            char buf[32];

            if (state != 0 || fs.n != 2 || fs.len[1] >= sizeof buf) {
                say(err, errlen, "line %zu: ver only as the first line, with V.R", line);
                goto bad;
            }
            memcpy(buf, fs.f[1], fs.len[1]);
            buf[fs.len[1]] = 0;
            if (sscanf(buf, "%u.%u%c", &v, &rv, &tail) != 2 || v > 65535 || rv > 65535) {
                say(err, errlen, "line %zu: ver only as the first line, with V.R", line);
                goto bad;
            }
            r->version = v;
            r->revision = rv;
            state = 1;
        } else if (is(&fs, 0, "count")) {
            int32_t n;

            if (state != 1 || fs.n != 2 || dec(fs.f[1], fs.len[1], &n) || n < 1) {
                say(err, errlen, "line %zu: count only after ver, with a number", line);
                goto bad;
            }
            count = n;
            state = 2;
        } else if (is(&fs, 0, "U")) {
            static const char *const name[] = { "neg", "abs", "tst", "fix", "floor", "ceil" };
            uint32_t a, v[6];
            unsigned cc[6];
            struct ffpref_un u;
            size_t k;

            if (state != 2 || fs.n != 14 || hex8(fs.f[1], fs.len[1], &a)) {
                say(err, errlen, "line %zu: not a U line (U A neg R/CC abs R/CC tst I/CC fix I/CC "
                    "floor R/CC ceil R/CC) after count", line);
                goto bad;
            }
            for (k = 0; k < 6; k++)
                if (!is(&fs, 2 + 2 * k, name[k]) || result(&fs, 3 + 2 * k, k == 2 || k == 3, &v[k], &cc[k])) {
                    say(err, errlen, "line %zu: not a U line (U A neg R/CC abs R/CC tst I/CC fix I/CC "
                        "floor R/CC ceil R/CC)", line);
                    goto bad;
                }
            if ((int32_t)v[2] < -1 || (int32_t)v[2] > 1) {
                say(err, errlen, "line %zu: tst is not -1, 0 or 1", line);
                goto bad;
            }
            u = (struct ffpref_un){ a, v[0], v[1], v[4], v[5], (int32_t)v[3], (int32_t)v[2],
                                    cc[0], cc[1], cc[2], cc[3], cc[4], cc[5] };
            nu_lines++;
            for (k = 0; k < r->nun && r->un[k].a != a; k++)
                ;
            if (k < r->nun) {
                if (memcmp(&r->un[k], &u, sizeof u)) {
                    say(err, errlen, "line %zu: operand %08x again with other results", line, (unsigned)a);
                    goto bad;
                }
                continue;
            }
            if (r->nun == cap_un) {
                void *p = realloc(r->un, (cap_un = cap_un ? 2 * cap_un : 512) * sizeof *r->un);
                if (!p)
                    goto oom;
                r->un = p;
            }
            r->un[r->nun++] = u;
        } else if (is(&fs, 0, "B")) {
            static const char *const name[] = { "add", "sub", "mul", "div", "cmp" };
            uint32_t a, b, v[5];
            unsigned cc[5];
            struct ffpref_bin x;
            size_t k, h;

            if (state == 2) {
                if ((long)nu_lines != count) {
                    say(err, errlen, "line %zu: %zu U lines, count says %ld", line, nu_lines, count);
                    goto bad;
                }
                state = 3;
                ps.size = 1;
                while (ps.size < 4 * (size_t)count * (size_t)count + 16)
                    ps.size <<= 1;
                if (!(ps.slot = calloc(ps.size, sizeof *ps.slot)))
                    goto oom;
            }
            if (state != 3 || fs.n != 13 || hex8(fs.f[1], fs.len[1], &a) || hex8(fs.f[2], fs.len[2], &b)) {
                say(err, errlen, "line %zu: not a B line (B A B add R/CC sub R/CC mul R/CC div R/CC "
                    "cmp I/CC) after the U lines", line);
                goto bad;
            }
            for (k = 0; k < 5; k++)
                if (!is(&fs, 3 + 2 * k, name[k]) || result(&fs, 4 + 2 * k, k == 4, &v[k], &cc[k])) {
                    say(err, errlen, "line %zu: not a B line (B A B add R/CC sub R/CC mul R/CC div R/CC "
                        "cmp I/CC)", line);
                    goto bad;
                }
            if ((int32_t)v[4] < -1 || (int32_t)v[4] > 1) {
                say(err, errlen, "line %zu: cmp is not -1, 0 or 1", line);
                goto bad;
            }
            memset(&x, 0, sizeof x);
            x.a = a;
            x.b = b;
            x.add = v[0];
            x.sub = v[1];
            x.mul = v[2];
            x.div = v[3];
            x.cmp = (int32_t)v[4];
            x.has_div = (a & MANT) && (b & MANT);
            x.cc_add = cc[0];
            x.cc_sub = cc[1];
            x.cc_mul = cc[2];
            x.cc_div = cc[3];
            x.cc_cmp = cc[4];
            if (!x.has_div && (x.div || x.cc_div)) {
                say(err, errlen, "line %zu: div of an operand 0 must be 00000000/0", line);
                goto bad;
            }
            for (h = pair_hash(a, b, ps.size); ps.slot[h]; h = (h + 1) & (ps.size - 1))
                if (r->bin[ps.slot[h] - 1].a == a && r->bin[ps.slot[h] - 1].b == b)
                    break;
            if (ps.slot[h]) {
                if (memcmp(&r->bin[ps.slot[h] - 1], &x, sizeof x)) {
                    say(err, errlen, "line %zu: pair %08x %08x again with other results", line, (unsigned)a,
                        (unsigned)b);
                    goto bad;
                }
                continue;
            }
            for (k = 0; k < r->nun && r->un[k].a != a; k++)
                ;
            if (k == r->nun) {
                say(err, errlen, "line %zu: %08x is no operand of the U lines", line, (unsigned)a);
                goto bad;
            }
            for (k = 0; k < r->nun && r->un[k].a != b; k++)
                ;
            if (k == r->nun) {
                say(err, errlen, "line %zu: %08x is no operand of the U lines", line, (unsigned)b);
                goto bad;
            }
            if (r->nbin == cap_bin) {
                void *p = realloc(r->bin, (cap_bin = cap_bin ? 2 * cap_bin : 4096) * sizeof *r->bin);
                if (!p)
                    goto oom;
                r->bin = p;
            }
            if (r->nbin + 1 > ps.size / 2) {
                say(err, errlen, "line %zu: more pairs than count^2", line);
                goto bad;
            }
            r->bin[r->nbin++] = x;
            ps.slot[h] = r->nbin;
        } else if (is(&fs, 0, "F")) {
            int32_t i;
            uint32_t v;
            unsigned cc;
            size_t k;

            if (state == 3)
                state = 4;
            if (state != 4 || fs.n != 3 || dec(fs.f[1], fs.len[1], &i) || result(&fs, 2, 0, &v, &cc)) {
                say(err, errlen, "line %zu: not an F line (F I R/CC) after the B lines", line);
                goto bad;
            }
            for (k = 0; k < r->nflt && r->flt[k].i != i; k++)
                ;
            if (k < r->nflt) {
                if (r->flt[k].r != v || r->flt[k].cc != cc) {
                    say(err, errlen, "line %zu: %ld again with another result", line, (long)i);
                    goto bad;
                }
                continue;
            }
            if (r->nflt == cap_flt) {
                void *p = realloc(r->flt, (cap_flt = cap_flt ? 2 * cap_flt : 1024) * sizeof *r->flt);
                if (!p)
                    goto oom;
                r->flt = p;
            }
            r->flt[r->nflt++] = (struct ffpref_flt){ i, v, cc };
        } else {
            say(err, errlen, "line %zu: unknown record \"%.*s\"", line, (int)fs.len[0], fs.f[0]);
            goto bad;
        }
    }
    if (state != 4) {
        say(err, errlen, "line %zu: the text ends before its F lines", line);
        goto bad;
    }
    free(ps.slot);
    return 0;
oom:
    say(err, errlen, "out of memory");
bad:
    free(ps.slot);
    ffpref_free(r);
    return -1;
}

/* ----------------------------------------------------------- the binary file */

static unsigned char *put16(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v >> 8);
    p[1] = (unsigned char)v;
    return p + 2;
}

static unsigned char *put32(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v >> 24);
    p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
    return p + 4;
}

static uint32_t get16(const unsigned char *p)
{
    return (uint32_t)p[0] << 8 | p[1];
}

static uint32_t get32(const unsigned char *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

/* the index of operand a in r->un (it is there: ffpref_parse checks it) */
static size_t op_index(const struct ffpref *r, uint32_t a)
{
    size_t k;

    for (k = 0; k < r->nun && r->un[k].a != a; k++)
        ;
    return k;
}

unsigned char *ffpref_write(const struct ffpref *r, size_t *len)
{
    size_t n = HEAD + r->nun * (4 + UN_SIZE) + r->nbin * BIN_SIZE + r->nflt * FLT_SIZE, *idx;
    unsigned char *buf, *p;

    if (r->nun > 65535 || !(buf = malloc(n)))
        return NULL;
    if (!(idx = malloc((r->nbin ? r->nbin : 1) * 2 * sizeof *idx))) {
        free(buf);
        return NULL;
    }
    for (size_t k = 0; k < r->nbin; k++) {
        idx[2 * k] = op_index(r, r->bin[k].a);
        idx[2 * k + 1] = op_index(r, r->bin[k].b);
        if (idx[2 * k] == r->nun || idx[2 * k + 1] == r->nun) {
            free(idx);
            free(buf);
            return NULL;
        }
    }
    memcpy(buf, MAGIC, 8);
    p = put16(buf + 8, r->version);
    p = put16(p, r->revision);
    p = put32(p, (uint32_t)r->nun);
    p = put32(p, (uint32_t)r->nun);
    p = put32(p, (uint32_t)r->nbin);
    p = put32(p, (uint32_t)r->nflt);
    for (size_t k = 0; k < r->nun; k++)
        p = put32(p, r->un[k].a);
    for (size_t k = 0; k < r->nun; k++) {
        const struct ffpref_un *u = &r->un[k];

        p = put16(p, (uint32_t)k);
        p = put32(p, u->neg);
        p = put32(p, u->abs);
        p = put32(p, u->floor);
        p = put32(p, u->ceil);
        p = put32(p, (uint32_t)u->fix);
        *p++ = (unsigned char)(signed char)u->tst;
        *p++ = (unsigned char)(u->cc_neg << 4 | u->cc_abs);
        *p++ = (unsigned char)(u->cc_tst << 4 | u->cc_fix);
        *p++ = (unsigned char)(u->cc_floor << 4 | u->cc_ceil);
    }
    for (size_t k = 0; k < r->nbin; k++) {
        const struct ffpref_bin *b = &r->bin[k];

        p = put16(p, (uint32_t)idx[2 * k]);
        p = put16(p, (uint32_t)idx[2 * k + 1]);
        p = put32(p, b->add);
        p = put32(p, b->sub);
        p = put32(p, b->mul);
        p = put32(p, b->div);
        *p++ = (unsigned char)(signed char)b->cmp;
        *p++ = (unsigned char)(b->cc_add << 4 | b->cc_sub);
        *p++ = (unsigned char)(b->cc_mul << 4 | b->cc_div);
        *p++ = (unsigned char)(b->cc_cmp << 4 | (b->has_div ? 1 : 0));
    }
    for (size_t k = 0; k < r->nflt; k++) {
        p = put32(p, (uint32_t)r->flt[k].i);
        p = put32(p, r->flt[k].r);
        *p++ = (unsigned char)r->flt[k].cc;
    }
    free(idx);
    *len = n;
    return buf;
}

int ffpref_read(const unsigned char *buf, size_t len, struct ffpref *r, char *err, size_t errlen)
{
    size_t nops, need;
    const unsigned char *p, *ops;

    memset(r, 0, sizeof *r);
    if (len < HEAD || memcmp(buf, MAGIC, 8)) {
        say(err, errlen, "not a reference file (no " MAGIC " header)");
        return -1;
    }
    r->version = get16(buf + 8);
    r->revision = get16(buf + 10);
    nops = get32(buf + 12);
    r->nun = get32(buf + 16);
    r->nbin = get32(buf + 20);
    r->nflt = get32(buf + 24);
    if (nops > 65535 || r->nun > 65535 || r->nbin > 0x1000000 || r->nflt > 0x1000000) {
        say(err, errlen, "implausible counts in the header");
        return -1;
    }
    need = HEAD + nops * 4 + r->nun * UN_SIZE + r->nbin * BIN_SIZE + r->nflt * FLT_SIZE;
    if (len != need) {
        say(err, errlen, "%zu bytes, the header says %zu", len, need);
        memset(r, 0, sizeof *r);
        return -1;
    }
    r->un = calloc(r->nun ? r->nun : 1, sizeof *r->un);
    r->bin = calloc(r->nbin ? r->nbin : 1, sizeof *r->bin);
    r->flt = calloc(r->nflt ? r->nflt : 1, sizeof *r->flt);
    if (!r->un || !r->bin || !r->flt) {
        ffpref_free(r);
        say(err, errlen, "out of memory");
        return -1;
    }
    ops = buf + HEAD;
    p = ops + nops * 4;
    for (size_t k = 0; k < r->nun; k++, p += UN_SIZE) {
        struct ffpref_un *u = &r->un[k];
        uint32_t i = get16(p);

        if (i >= nops)
            goto badop;
        u->a = get32(ops + 4 * i);
        u->neg = get32(p + 2);
        u->abs = get32(p + 6);
        u->floor = get32(p + 10);
        u->ceil = get32(p + 14);
        u->fix = (int32_t)get32(p + 18);
        u->tst = (signed char)p[22];
        u->cc_neg = p[23] >> 4;
        u->cc_abs = p[23] & 15;
        u->cc_tst = p[24] >> 4;
        u->cc_fix = p[24] & 15;
        u->cc_floor = p[25] >> 4;
        u->cc_ceil = p[25] & 15;
    }
    for (size_t k = 0; k < r->nbin; k++, p += BIN_SIZE) {
        struct ffpref_bin *b = &r->bin[k];
        uint32_t ia = get16(p), ib = get16(p + 2);

        if (ia >= nops || ib >= nops)
            goto badop;
        b->a = get32(ops + 4 * ia);
        b->b = get32(ops + 4 * ib);
        b->add = get32(p + 4);
        b->sub = get32(p + 8);
        b->mul = get32(p + 12);
        b->div = get32(p + 16);
        b->cmp = (signed char)p[20];
        b->cc_add = p[21] >> 4;
        b->cc_sub = p[21] & 15;
        b->cc_mul = p[22] >> 4;
        b->cc_div = p[22] & 15;
        b->cc_cmp = p[23] >> 4;
        b->has_div = p[23] & 1;
    }
    for (size_t k = 0; k < r->nflt; k++, p += FLT_SIZE) {
        r->flt[k].i = (int32_t)get32(p);
        r->flt[k].r = get32(p + 4);
        r->flt[k].cc = p[8];
    }
    return 0;
badop:
    ffpref_free(r);
    say(err, errlen, "a record names an operand beyond the table");
    return -1;
}

/* ------------------------------------------------------------------ the comparison */

/* one result of a record: the first difference is reported (and stops the comparison) */
static int differs(char *msg, size_t msglen, const char *rec, const char *what, long got, unsigned gcc, long want,
                   unsigned wcc)
{
    if (got == want && gcc == wcc)
        return 0;
    say(msg, msglen, "%s %s: result %08lx/%x, reference %08lx/%x", rec, what, (unsigned long)got & 0xffffffffu, gcc,
        (unsigned long)want & 0xffffffffu, wcc);
    return 1;
}

int ffpref_diff(const struct ffpref *got, const struct ffpref *want, char *msg, size_t msglen)
{
    char rec[64];

    if (got->version != want->version || got->revision != want->revision) {
        say(msg, msglen, "version %u.%u, reference %u.%u", got->version, got->revision, want->version,
            want->revision);
        return 1;
    }
    if (got->nun != want->nun || got->nbin != want->nbin || got->nflt != want->nflt) {
        say(msg, msglen, "%zu operands, %zu pairs, %zu SPFlt values; reference %zu, %zu, %zu", got->nun, got->nbin,
            got->nflt, want->nun, want->nbin, want->nflt);
        return 1;
    }
#define D(what, g, gc, w, wc)                                                                         \
    do {                                                                                              \
        if (differs(msg, msglen, rec, what, (long)(g), gc, (long)(w), wc))                           \
            return 1;                                                                                 \
    } while (0)
    for (size_t i = 0; i < want->nun; i++) {
        const struct ffpref_un *g = &got->un[i], *w = &want->un[i];

        snprintf(rec, sizeof rec, "U %08x", (unsigned)w->a);
        if (g->a != w->a) {
            say(msg, msglen, "U record %zu: operand %08x, reference %08x", i + 1, (unsigned)g->a, (unsigned)w->a);
            return 1;
        }
        D("neg", g->neg, g->cc_neg, w->neg, w->cc_neg);
        D("abs", g->abs, g->cc_abs, w->abs, w->cc_abs);
        D("tst", g->tst, g->cc_tst, w->tst, w->cc_tst);
        D("fix", g->fix, g->cc_fix, w->fix, w->cc_fix);
        D("floor", g->floor, g->cc_floor, w->floor, w->cc_floor);
        D("ceil", g->ceil, g->cc_ceil, w->ceil, w->cc_ceil);
    }
    for (size_t i = 0; i < want->nbin; i++) {
        const struct ffpref_bin *g = &got->bin[i], *w = &want->bin[i];

        snprintf(rec, sizeof rec, "B %08x %08x", (unsigned)w->a, (unsigned)w->b);
        if (g->a != w->a || g->b != w->b) {
            say(msg, msglen, "B record %zu: pair %08x %08x, reference %08x %08x", i + 1, (unsigned)g->a,
                (unsigned)g->b, (unsigned)w->a, (unsigned)w->b);
            return 1;
        }
        D("add", g->add, g->cc_add, w->add, w->cc_add);
        D("sub", g->sub, g->cc_sub, w->sub, w->cc_sub);
        D("mul", g->mul, g->cc_mul, w->mul, w->cc_mul);
        D("div", g->div, g->cc_div, w->div, w->cc_div);
        D("cmp", g->cmp, g->cc_cmp, w->cmp, w->cc_cmp);
    }
    for (size_t i = 0; i < want->nflt; i++) {
        const struct ffpref_flt *g = &got->flt[i], *w = &want->flt[i];

        snprintf(rec, sizeof rec, "F %d", (int)w->i);
        if (g->i != w->i) {
            say(msg, msglen, "F record %zu: operand %d, reference %d", i + 1, (int)g->i, (int)w->i);
            return 1;
        }
        D("SPFlt", g->r, g->cc, w->r, w->cc);
    }
#undef D
    return 0;
}
