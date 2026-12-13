/* cdcmp.c - see cdcmp.h */
#include "cdcmp.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NFIELDS 8
#define F_PATH 0
#define F_RESULT 1
#define F_LINE 2
#define F_MESSAGE 3
#define F_SIZE 4
#define F_SHA 5

struct row {
    char *f[NFIELDS];
};

struct table {
    char *text;
    struct row *rows;
    size_t n;
};

struct text {
    char *p;
    size_t n, cap;
};

static void text_add(struct text *t, const char *fmt, ...)
{
    va_list ap;
    int k;

    /* measured first: a line of any length (the list of the differences
       of a whole CD runs past any fixed buffer) */
    va_start(ap, fmt);
    k = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (k < 0)
        abort();
    if (t->n + (size_t)k + 1 > t->cap) {
        t->cap = (t->n + (size_t)k + 1) * 2;
        t->p = realloc(t->p, t->cap);
        if (!t->p)
            abort();
    }
    va_start(ap, fmt);
    vsnprintf(t->p + t->n, (size_t)k + 1, fmt, ap);
    va_end(ap);
    t->n += (size_t)k;
}

/* rows of the table text (the header is skipped); 0 = ok, else the line
   number (1 based) that has fewer than NFIELDS fields */
static size_t parse(const char *src, struct table *t)
{
    char *l, *next;
    size_t cap = 0, line = 0;

    memset(t, 0, sizeof *t);
    t->text = strdup(src);
    if (!t->text)
        abort();
    for (l = t->text; *l; l = next) {
        char *e = strchr(l, '\n'), *p = l;
        struct row *r;
        size_t k;

        line++;
        if (e) {
            *e = 0;
            next = e + 1;
        } else {
            next = l + strlen(l);
        }
        if (line == 1)
            continue;
        if (t->n == cap) {
            cap = cap ? 2 * cap : 64;
            t->rows = realloc(t->rows, cap * sizeof *t->rows);
            if (!t->rows)
                abort();
        }
        r = &t->rows[t->n];
        for (k = 0; k < NFIELDS; k++) {
            r->f[k] = p;
            if (k < NFIELDS - 1) {
                if (!(p = strchr(p, '\t')))
                    return line;
                *p++ = 0;
            }
        }
        t->n++;
    }
    return 0;
}

static void free_table(struct table *t)
{
    free(t->rows);
    free(t->text);
}

static const struct row *find(const struct table *t, const char *path)
{
    size_t i;

    for (i = 0; i < t->n; i++)
        if (!strcmp(t->rows[i].f[F_PATH], path))
            return &t->rows[i];
    return NULL;
}

int cdcmp_compare(const char *refname, const char *outname, const char *ref, const char *out,
                  char **report, struct cdcmp_stats *st)
{
    struct table a, b;
    struct text rep = { 0 };
    size_t i, bad;
    int rc;

    memset(st, 0, sizeof *st);
    if ((bad = parse(ref, &a)) != 0) {
        text_add(&rep, "%s: line %zu: not %d tab separated fields\n", refname, bad, NFIELDS);
        free_table(&a);
        *report = rep.p;
        return 2;
    }
    if ((bad = parse(out, &b)) != 0) {
        text_add(&rep, "%s: line %zu: not %d tab separated fields\n", outname, bad, NFIELDS);
        free_table(&a);
        free_table(&b);
        *report = rep.p;
        return 2;
    }
    text_add(&rep, "== %s against %s\n", outname, refname);
    st->sources = a.n;
    for (i = 0; i < a.n; i++) {
        const struct row *x = &a.rows[i], *y = find(&b, x->f[F_PATH]);

        if (!y) {
            st->missing++;
            text_add(&rep, "   %s: not in %s\n", x->f[F_PATH], outname);
        } else if (strcmp(x->f[F_RESULT], y->f[F_RESULT]) || strcmp(x->f[F_LINE], y->f[F_LINE])
                   || strcmp(x->f[F_MESSAGE], y->f[F_MESSAGE])) {
            /* the compile result: reference -> now */
            static const char *const fields[] = { "result", "line", "message" };
            int f;

            st->different++;
            text_add(&rep, "   %s:", x->f[F_PATH]);
            for (f = F_RESULT; f <= F_MESSAGE; f++)
                if (strcmp(x->f[f], y->f[f]))
                    text_add(&rep, " %s %s -> %s", fields[f - F_RESULT], x->f[f], y->f[f]);
            text_add(&rep, "\n");
        } else {
            st->equal++;
            if (strcmp(x->f[F_SIZE], y->f[F_SIZE]) || strcmp(x->f[F_SHA], y->f[F_SHA])) {
                st->exe_differ++;
                text_add(&rep, "   %s: executable differs (informational): size %s -> %s, "
                         "sha256_masked %.12s -> %.12s\n", x->f[F_PATH], x->f[F_SIZE],
                         y->f[F_SIZE], x->f[F_SHA], y->f[F_SHA]);
            }
        }
    }
    for (i = 0; i < b.n; i++)
        if (!find(&a, b.rows[i].f[F_PATH])) {
            st->missing++;
            text_add(&rep, "   %s: not in the reference\n", b.rows[i].f[F_PATH]);
        }
    text_add(&rep, "%zu sources, %zu equal, %zu different, %zu missing", st->sources, st->equal,
             st->different, st->missing);
    if (st->exe_differ)
        text_add(&rep, " (%zu of the equal with another executable: information)", st->exe_differ);
    text_add(&rep, "\n");
    rc = st->different || st->missing ? 1 : 0;
    free_table(&a);
    free_table(&b);
    *report = rep.p;
    return rc;
}

/* the size of an executable (the field of an ok row), -1 if the row has none */
static long long exe_size(const struct row *r)
{
    char *e;
    long long n;

    if (strcmp(r->f[F_RESULT], "ok") || !*r->f[F_SIZE])
        return -1;
    n = strtoll(r->f[F_SIZE], &e, 10);
    return *e || n < 0 ? -1 : n;
}

int cdcmp_prev(const char *testname, const char *curname, const char *prevname, const char *cur,
               const char *prev, struct prevint *intended, int partial, const struct cdcmp_size *size,
               char **report, struct cdcmp_stats *st)
{
    static const char *const fields[] = { "result", "line", "message", "size", "sha256_masked" };
    struct table a, b;
    struct text rep = { 0 }, list = { 0 }, grown = { 0 };
    size_t i, bad, cursor = 0, errors = 0, intended_n = 0;
    const char *stale;

    memset(st, 0, sizeof *st);
    if ((bad = parse(cur, &a)) != 0) {
        text_add(&rep, "%s: line %zu: not %d tab separated fields\n", curname, bad, NFIELDS);
        free_table(&a);
        *report = rep.p;
        return 2;
    }
    if ((bad = parse(prev, &b)) != 0) {
        text_add(&rep, "%s: line %zu: not %d tab separated fields\n", prevname, bad, NFIELDS);
        free_table(&a);
        free_table(&b);
        *report = rep.p;
        return 2;
    }
    text_add(&rep, "== %s (prev build) against %s\n", prevname, curname);
    st->sources = a.n;
    for (i = 0; i < a.n + b.n; i++) {
        const struct row *x = i < a.n ? &a.rows[i] : &b.rows[i - a.n];
        const struct row *y = i < a.n ? find(&b, x->f[F_PATH]) : find(&a, x->f[F_PATH]);
        int differs = 0, v, f;
        struct text what = { 0 };
        int gate = PREVINT_SAME;        /* the size gate's verdict on the row */
        long long growth = 0;

        if (i >= a.n && y)
            continue;               /* a row of prev that cur has: judged above */
        if (!y) {
            st->missing++;
            differs = 1;
            text_add(&what, " %s", i < a.n ? "not in the prev table" : "only in the prev table");
        } else {
            /* the size of a differing executable is given, the same or not */
            int exe_differs = strcmp(x->f[F_SIZE], y->f[F_SIZE]) || strcmp(x->f[F_SHA], y->f[F_SHA]);

            for (f = F_RESULT; f <= F_SHA; f++)
                if (strcmp(x->f[f], y->f[f]) || (f == F_SIZE && exe_differs && *x->f[f])) {
                    differs = 1;
                    text_add(&what, " %s %.40s -> %.40s;", fields[f - F_RESULT], y->f[f],
                             x->f[f]);
                }
            /* the size gate: the executable of this build larger than prev's */
            if (size && size->notlarger) {
                long long nnow = exe_size(x), nprev = exe_size(y);

                growth = nnow >= 0 && nprev >= 0 ? nnow - nprev : 0;
                v = prevint_judge(size->grow, testname, x->f[F_PATH], NULL, growth > 0);
                gate = v;
                if (v != PREVINT_SAME)
                    text_add(&grown, "%s%s:%s", grown.n ? ";" : "", testname, x->f[F_PATH]);
                if (v == PREVINT_DIFFERS)
                    errors++;
            }
        }
        v = prevint_judge(intended, testname, x->f[F_PATH], NULL, differs);
        if (v == PREVINT_SAME) {
            st->equal++;
        } else {
            st->different++;
            text_add(&rep, "   %s: DIFFERS (prev -> now):%s%s", x->f[F_PATH], what.p ? what.p : "",
                     v == PREVINT_INTENDED ? " (intended)" : "");
            if (gate != PREVINT_SAME)
                text_add(&rep, gate == PREVINT_INTENDED ? ", grown by %lld bytes (intended: PREV_GROW)"
                                                        : ", GROWN by %lld bytes (not in PREV_GROW)",
                         growth);
            text_add(&rep, "\n");
            text_add(&list, "%s%s:%s", list.n ? ";" : "", testname, x->f[F_PATH]);
            if (v == PREVINT_INTENDED)
                intended_n++;
            else
                errors++;
        }
        free(what.p);
    }
    while ((stale = prevint_stale(intended, testname, partial, &cursor)) != NULL) {
        text_add(&rep, "STALE %s: intended, but prev does not differ in it (or the source is not "
                       "in this table)\n", stale);
        errors++;
    }
    cursor = 0;
    while (size && size->notlarger
           && (stale = prevint_stale(size->grow, testname, partial, &cursor)) != NULL) {
        text_add(&rep, "STALE grow=%s: in PREV_GROW, but the executable is not larger than prev's (or "
                       "the source is not in this table)\n", stale);
        errors++;
    }
    if (list.n)
        text_add(&rep, "prev differs in: PREV_INTENDED=\"%s\"\n", list.p);
    if (grown.n)
        text_add(&rep, "larger than prev: PREV_GROW=\"%s\"\n", grown.p);
    text_add(&rep, "%zu sources, %zu the same as prev, %zu different (%zu intended), %zu not in "
                   "both tables\n", st->sources, st->equal, st->different, intended_n,
             st->missing);
    free(list.p);
    free(grown.p);
    free_table(&a);
    free_table(&b);
    *report = rep.p;
    return errors ? 1 : 0;
}

char *cdcmp_restrict(const char *table, const char *const *paths, size_t n)
{
    struct text out = { 0 };
    const char *line = table;
    int header = 1;

    while (*line) {
        const char *eol = strchr(line, '\n'), *sep;
        size_t len, k, plen;
        int keep = header;

        if (!eol)
            eol = line + strlen(line);
        len = (size_t)(eol - line);
        sep = memchr(line, '\t', len);
        plen = sep ? (size_t)(sep - line) : len;
        for (k = 0; !keep && k < n; k++)
            keep = strlen(paths[k]) == plen && !memcmp(paths[k], line, plen);
        if (keep)
            text_add(&out, "%.*s\n", (int)len, line);
        header = 0;
        line = *eol ? eol + 1 : eol;
    }
    return out.p ? out.p : calloc(1, 1);
}
