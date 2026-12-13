/*
 * rpcheck.c - the check that -mregparm changes no function that assembler
 * calls (rpcheck.h).
 */
#include "rpcheck.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* a function the sources define: the name after the registers (`f` of
   `_d0a0@f`, `@f` or `_f`) and its label without quotes */
struct fn {
    char *base;
    char *label;
};

struct fns {
    struct fn *v;
    size_t n;
};

static void free_fns(struct fns *f)
{
    size_t i;

    for (i = 0; i < f->n; i++) {
        free(f->v[i].base);
        free(f->v[i].label);
    }
    free(f->v);
    f->v = NULL;
    f->n = 0;
}

static char *dupn(const char *s, size_t n)
{
    char *p = malloc(n + 1);

    if (p) {
        memcpy(p, s, n);
        p[n] = 0;
    }
    return p;
}

static struct fn *find(const struct fns *f, const char *base, size_t n)
{
    size_t i;

    for (i = 0; i < f->n; i++)
        if (strlen(f->v[i].base) == n && !memcmp(f->v[i].base, base, n))
            return &f->v[i];
    return NULL;
}

/* a label: `_f` (plain) or `_REGS@f`/`@f` (mangled).  A function without
   arguments has both a plain and a mangled label; the plain one counts. */
static int add_label(struct fns *f, const char *l, size_t n)
{
    const char *at = NULL, *base;
    size_t i, bn;
    struct fn *e;
    char *lab;

    for (i = 0; i < n; i++)
        if (l[i] == '@')
            at = l + i;
    if (at)
        base = at + 1;
    else if (n > 1 && l[0] == '_')
        base = l + 1;
    else
        return 0;                       /* a local label, no C name */
    bn = (size_t)(l + n - base);
    if (!bn)
        return 0;
    e = find(f, base, bn);
    if (e) {
        if (!at && strchr(e->label, '@')) {
            if (!(lab = dupn(l, n)))
                return -1;
            free(e->label);
            e->label = lab;
        }
        return 0;
    }
    e = realloc(f->v, (f->n + 1) * sizeof *e);
    if (!e)
        return -1;
    f->v = e;
    e = &f->v[f->n];
    e->base = dupn(base, bn);
    e->label = dupn(l, n);
    if (!e->base || !e->label) {
        free(e->base);
        free(e->label);
        return -1;
    }
    f->n++;
    return 0;
}

static int is_ident(int c, int first)
{
    return isalpha(c) || c == '_' || c == '.' || c == '$' || (!first && isdigit(c));
}

/* the labels at the start of the lines of an assembler text */
static int read_labels(struct fns *f, const char *t)
{
    while (*t) {
        const char *e = strchr(t, '\n');
        const char *end = e ? e : t + strlen(t), *p = t;

        for (;;) {
            const char *name, *q;
            size_t len;

            while (p < end && (*p == ' ' || *p == '\t'))
                p++;
            if (p < end && *p == '"') {
                name = p + 1;
                q = memchr(name, '"', (size_t)(end - name));
                if (!q || q + 1 >= end || q[1] != ':')
                    break;
                len = (size_t)(q - name);
                q += 2;
            } else if (p < end && is_ident((unsigned char)*p, 1)) {
                name = p;
                q = p + 1;
                while (q < end && is_ident((unsigned char)*q, 0))
                    q++;
                if (q >= end || *q != ':')
                    break;
                len = (size_t)(q - name);
                q++;
            } else
                break;
            if (add_label(f, name, len))
                return -1;
            p = q;
        }
        t = e ? e + 1 : end;
    }
    return 0;
}

/* a reported function of a unit (each once) */
struct seen {
    char **v;
    size_t n;
};

static int seen_add(struct seen *s, const char *base)
{
    size_t i;
    char **v;

    for (i = 0; i < s->n; i++)
        if (!strcmp(s->v[i], base))
            return 1;
    v = realloc(s->v, (s->n + 1) * sizeof *v);
    if (!v)
        return -1;
    s->v = v;
    if (!(v[s->n] = dupn(base, strlen(base))))
        return -1;
    s->n++;
    return 0;
}

static void seen_free(struct seen *s)
{
    while (s->n)
        free(s->v[--s->n]);
    free(s->v);
    s->v = NULL;
}

/* a name in the assembler text: is it a function whose interface
   -mregparm changes?  Reported once per unit. */
static long reference(const struct fns *with, const struct fns *without, struct seen *seen,
                      const char *unit, long line, const char *l, size_t ln,
                      const char *base, size_t bn, FILE *report)
{
    const struct fn *a = find(with, base, bn), *b;
    const char *blabel;
    int r;

    if (!a)
        return 0;                       /* not defined in the library's sources */
    b = find(without, base, bn);
    blabel = b ? b->label : "?";
    if (b && !strcmp(a->label, b->label))
        return 0;
    r = seen_add(seen, a->base);
    if (r)
        return r < 0 ? -1 : 0;
    while (ln && isspace((unsigned char)*l)) {
        l++;
        ln--;
    }
    while (ln && isspace((unsigned char)l[ln - 1]))
        ln--;
    fprintf(report, "%s: %ld: %.*s: the function %s is called from assembler, but -mregparm "
            "changes where it takes its arguments (its name with -mmangle-regparm: %s, "
            "without -mregparm: %s): BL_REG on every parameter\n",
            unit, line, (int)ln, l, a->base, a->label, blabel);
    return 1;
}

/* the references in the assembler text (#APP ... #NO_APP) of one unit */
static long check_unit(const struct rpcheck_unit *u, const struct fns *with,
                       const struct fns *without, FILE *report)
{
    const char *t = u->with;
    struct seen seen = { NULL, 0 };
    long line = 0, found = 0, r;
    int app = 0;

    while (*t) {
        const char *e = strchr(t, '\n');
        const char *end = e ? e : t + strlen(t), *p = t;
        size_t n = (size_t)(end - t);

        line++;
        if (n >= 4 && !memcmp(t, "#APP", 4) && (n == 4 || isspace((unsigned char)t[4])))
            app = 1;
        else if (n >= 7 && !memcmp(t, "#NO_APP", 7))
            app = 0;
        else if (app)
            while (p < end && *p != '|') {
                if (*p == '"') {        /* a string, or an "i" operand's mangled name */
                    const char *q = memchr(p + 1, '"', (size_t)(end - p - 1)), *at = NULL, *s;

                    if (!q)
                        break;
                    for (s = p + 1; s < q && !isspace((unsigned char)*s); s++)
                        if (*s == '@')
                            at = s;
                    if (at && s == q &&
                        (r = reference(with, without, &seen, u->name, line, t, n, at + 1,
                                       (size_t)(q - at - 1), report))) {
                        if (r < 0)
                            goto oom;
                        found += r;
                    }
                    p = q + 1;
                } else if (is_ident((unsigned char)*p, 1) &&
                           (p == t || !is_ident((unsigned char)p[-1], 0))) {
                    const char *q = p + 1;

                    while (q < end && is_ident((unsigned char)*q, 0))
                        q++;
                    if (*p == '_' && q - p > 1 &&
                        (r = reference(with, without, &seen, u->name, line, t, n, p + 1,
                                       (size_t)(q - p - 1), report))) {
                        if (r < 0)
                            goto oom;
                        found += r;
                    }
                    p = q;
                } else
                    p++;
            }
        t = e ? e + 1 : end;
    }
    seen_free(&seen);
    return found;
oom:
    seen_free(&seen);
    return -1;
}

long rpcheck_text(const struct rpcheck_unit *units, size_t n, FILE *report)
{
    struct fns with = { NULL, 0 }, without = { NULL, 0 };
    long found = 0, r;
    size_t i;

    for (i = 0; i < n; i++)
        if (read_labels(&with, units[i].with) || read_labels(&without, units[i].without))
            goto oom;
    for (i = 0; i < n; i++) {
        r = check_unit(&units[i], &with, &without, report);
        if (r < 0)
            goto oom;
        found += r;
    }
    free_fns(&with);
    free_fns(&without);
    return found;
oom:
    free_fns(&with);
    free_fns(&without);
    return -1;
}
