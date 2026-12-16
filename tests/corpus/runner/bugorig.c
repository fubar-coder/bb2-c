/*
 * bugorig.c - the verdict of a bug-orig test, see bugorig.h.
 */
#define _XOPEN_SOURCE 700       /* strdup, strndup */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bugorig.h"
#include "bugorigcmp.h"

static const char *const names[] = { "session", "compile", "run", "blitz2", "log" };
#define NNAMES (sizeof names / sizeof names[0])

void bugorig_free(struct bugorig_obs *o)
{
    size_t i;

    for (i = 0; i < o->n; i++) {
        free(o->sec[i].name);
        free(o->sec[i].text);
    }
    free(o->sec);
    o->sec = NULL;
    o->n = 0;
}

const char *bugorig_get(const struct bugorig_obs *o, const char *name)
{
    size_t i;

    for (i = 0; i < o->n; i++)
        if (!strcmp(o->sec[i].name, name))
            return o->sec[i].text;
    return NULL;
}

static int add(struct bugorig_obs *o, const char *name, size_t nlen, const char *text, size_t tlen)
{
    struct bugorig_section *s = realloc(o->sec, (o->n + 1) * sizeof *s);

    if (!s)
        return -1;
    o->sec = s;
    s += o->n;
    s->name = strndup(name, nlen);
    s->text = strndup(text, tlen);
    if (!s->name || !s->text) {
        free(s->name);
        free(s->text);
        return -1;
    }
    o->n++;
    return 0;
}

static int fail(struct bugorig_obs *o, char *err, size_t errlen, unsigned line, const char *msg)
{
    snprintf(err, errlen, "line %u: %s", line, msg);
    bugorig_free(o);
    return -1;
}

/* [name], name of a-z and 0-9: a section header (known or not) */
static int header(const char *p, size_t n)
{
    size_t i;

    if (n < 3 || p[0] != '[' || p[n - 1] != ']')
        return 0;
    for (i = 1; i + 1 < n; i++)
        if ((p[i] < 'a' || p[i] > 'z') && (p[i] < '0' || p[i] > '9'))
            return 0;
    return 1;
}

int bugorig_parse(const char *text, struct bugorig_obs *o, char *err, size_t errlen)
{
    struct text cur = { 0 };
    const char *p = text, *name = NULL;
    size_t nlen = 0, k;
    unsigned no = 0;

    memset(o, 0, sizeof *o);
    for (;;) {
        const char *eol = strchr(p, '\n');
        size_t n = eol ? (size_t)(eol - p) : strlen(p);

        if (!*p || header(p, n)) {
            if (name) {
                if (add(o, name, nlen, cur.p ? cur.p : "", cur.n)) {
                    free(cur.p);
                    return fail(o, err, errlen, no, "out of memory");
                }
                free(cur.p);
                memset(&cur, 0, sizeof cur);
            }
            if (!*p)
                break;
            name = p + 1;
            nlen = n - 2;
            no++;
            for (k = 0; k < NNAMES; k++)
                if (strlen(names[k]) == nlen && !strncmp(names[k], name, nlen))
                    break;
            if (k == NNAMES) {
                free(cur.p);
                return fail(o, err, errlen, no, "unknown section (session, compile, run, blitz2, log)");
            }
            for (k = 0; k < o->n; k++)
                if (strlen(o->sec[k].name) == nlen && !strncmp(o->sec[k].name, name, nlen)) {
                    free(cur.p);
                    return fail(o, err, errlen, no, "section twice");
                }
        } else {
            no++;
            if (!name) {
                if (n && *p == '#') {
                    /* a comment before the first section (the note of a recording) */
                } else if (n) {
                    free(cur.p);
                    return fail(o, err, errlen, no, "text before the first [section]");
                }
            } else
                text_add(&cur, "%.*s\n", (int)n, p);
        }
        p = eol ? eol + 1 : p + n;
    }
    free(cur.p);
    if (cur.bad)
        return fail(o, err, errlen, no, "out of memory");
    if (!o->n)
        return fail(o, err, errlen, no, "no section");
    return 0;
}

/* ---------------------------------------------------------- observing */

/* does line (n chars) occur as a whole line of text */
static int has_line(const char *text, const char *line, size_t n)
{
    const char *p = text;

    while (p && *p) {
        const char *eol = strchr(p, '\n');
        size_t m = eol ? (size_t)(eol - p) : strlen(p);

        if (m && p[m - 1] == '\r')
            m--;
        if (m == n && !memcmp(p, line, n))
            return 1;
        p = eol ? eol + 1 : NULL;
    }
    return 0;
}

/* the fields of a RESULT line behind the id (tab separated) */
static void compile_of(const char *log, const char *job, struct text *t)
{
    char key[40];
    const char *s, *e, *f[4] = { "" };
    size_t len[4] = { 0 }, n = 0;

    snprintf(key, sizeof key, "RESULT\t%s\t", job);
    for (s = log; s && (s = strstr(s, key)); s++)
        if (s == log || s[-1] == '\n')
            break;
    if (!s) {
        text_add(t, "none\n");
        return;
    }
    s += strlen(key);
    e = s + strcspn(s, "\r\n");
    while (n < 4 && s <= e) {
        const char *tab = memchr(s, '\t', (size_t)(e - s));

        f[n] = s;
        len[n] = tab ? (size_t)(tab - s) : (size_t)(e - s);
        n++;
        if (!tab)
            break;
        s = tab + 1;
    }
    if (len[0] == 2 && !memcmp(f[0], "ok", 2))
        text_add(t, "ok\n");                    /* the size depends on the libraries */
    else if (len[0] == 5 && !memcmp(f[0], "error", 5) && n >= 3)
        text_add(t, "error %.*s %.*s\n", (int)len[1], f[1], (int)len[2], f[2]);
    else
        text_add(t, "%.*s%s%.*s\n", (int)len[0], f[0], n > 1 ? " " : "",
                 n > 1 ? (int)len[1] : 0, n > 1 ? f[1] : "");
}

char *bugorig_compile(const char *log, const char *job)
{
    struct text t = { 0 };

    if (!log)
        return strdup("none");
    compile_of(log, job, &t);
    if (t.bad) {
        free(t.p);
        return NULL;
    }
    if (t.n && t.p[t.n - 1] == '\n')
        t.p[--t.n] = 0;
    return t.p;
}

/* text as lines: \r removed, a last line without \n completed; lines
   that occur in except (may be NULL) left out */
static void lines_of(const char *text, struct text *t, const char *except)
{
    const char *p = text;

    while (p && *p) {
        const char *eol = strchr(p, '\n');
        size_t m = eol ? (size_t)(eol - p) : strlen(p);

        if (m && p[m - 1] == '\r')
            m--;
        if (!except || !has_line(except, p, m))
            text_add(t, "%.*s\n", (int)m, p);
        p = eol ? eol + 1 : NULL;
    }
}

/* the log with the size of a successful RESULT removed */
/* a line of the version requester ("Blitz Basic 2 Version 1.95"): added
   with the version number as N.NN, so that the reference (1.95) and the
   port (2.10) show the same line; 0 = not such a line */
static int version_line(struct text *t, const char *p, size_t m)
{
    static const char tag[] = "\"Blitz Basic 2 Version ";
    const char *v = NULL, *q, *end = p + m;

    for (q = p; (size_t)(end - q) >= sizeof tag - 1; q++)
        if (!memcmp(q, tag, sizeof tag - 1)) {
            v = q + sizeof tag - 1;
            break;
        }
    if (!v)
        return 0;
    for (q = v; q < end && *q != '"'; q++)
        ;
    if (q == end)
        return 0;
    text_add(t, "%.*sN.NN%.*s\n", (int)(v - p), p, (int)(end - q), q);
    return 1;
}

/* a line of the log (m characters, without \r\n) as the observation shows
   it: the size of RESULT ID ok SIZE removed, the version as N.NN */
static void log_line(struct text *t, const char *p, size_t m)
{
    const char *ok;

    if (m > 7 && !memcmp(p, "RESULT\t", 7) && (ok = memchr(p + 7, '\t', m - 7))
        && (size_t)(p + m - ok) > 3 && !memcmp(ok, "\tok\t", 4))
        m = (size_t)(ok + 3 - p);
    if (!version_line(t, p, m))
        text_add(t, "%.*s\n", (int)m, p);
}

static void log_of(const char *log, struct text *t)
{
    const char *p = log;

    while (p && *p) {
        const char *eol = strchr(p, '\n');
        size_t m = eol ? (size_t)(eol - p) : strlen(p);

        if (m && p[m - 1] == '\r')
            m--;
        log_line(t, p, m);
        p = eol ? eol + 1 : NULL;
    }
}

/* ------------------------------------------------- the block of a step */

/* the ID of a line KEYWORD<TAB>ID... of tedstub's log (*id, *idlen),
   0: a line without an ID (a requester line of the frame) */
static int step_id(const char *p, size_t m, const char **id, size_t *idlen)
{
    static const char *const keys[] = { "JOB", "XTRA", "XTRAERR", "WARNING", "RESULT", "MENU", "POINTER", "OPENIO", "PANIC",
                                         "CLOSEIO", "CONSOLE", "OUTPUT", "REQUESTERS", "PROGRESS", "STRIPE",
                                         "GUARD", "CLI", "HELP", "API" };

    for (size_t k = 0; k < sizeof keys / sizeof keys[0]; k++) {
        size_t n = strlen(keys[k]);
        const char *tab;

        if (m > n + 1 && !memcmp(p, keys[k], n) && p[n] == '\t') {
            *id = p + n + 1;
            tab = memchr(*id, '\t', m - n - 1);
            *idlen = tab ? (size_t)(tab - *id) : m - n - 1;
            return *idlen > 0;
        }
    }
    return 0;
}

/* a line of the step's block: the ID field written as name, the staged
   path as ph, then as log_line */
static void block_line(struct text *t, const char *p, size_t m, const struct bugorig_step *s)
{
    struct text l = { 0 };
    const char *id, *q;
    size_t idlen;

    if (s->name && step_id(p, m, &id, &idlen)) {
        text_add(&l, "%.*s%s", (int)(id - p), p, s->name);
        q = id + idlen;
    } else
        q = p;
    if (s->path && *s->path && s->ph) {
        size_t pl = strlen(s->path);

        while (q < p + m) {
            const char *f = NULL;

            for (const char *r = q; (size_t)(p + m - r) >= pl; r++)
                if (!memcmp(r, s->path, pl)) {
                    f = r;
                    break;
                }
            if (!f)
                break;
            text_add(&l, "%.*s%s", (int)(f - q), q, s->ph);
            q = f + pl;
        }
    }
    text_add(&l, "%.*s", (int)(p + m - q), q);
    if (l.bad)
        t->bad = 1;
    else
        log_line(t, l.p ? l.p : "", l.n);
    free(l.p);
}

char *bugorig_block(const char *log, const struct bugorig_step *s)
{
    struct text t = { 0 };
    const char *p = log, *pend = NULL;
    /* the step of the last ID line of the session: it is the job's (1) or
       another's (0), -1: none yet (outside a session or before its first) */
    int prev = -1, session = 0;
    size_t jl = strlen(s->job), keep = 0;

    while (p && *p) {
        const char *eol = strchr(p, '\n');
        size_t m = eol ? (size_t)(eol - p) : strlen(p);
        const char *id;
        size_t idlen;
        int mine;

        if (m && p[m - 1] == '\r')
            m--;
        if (m >= 6 && !memcmp(p, "BATCH\t", 6)) {
            /* the lines without an ID behind the session's last ID line:
               its step's; BATCH lines and the lines before BATCH start
               belong to no step */
            for (const char *x = pend; x && prev == 1 && x < p;) {
                const char *e = strchr(x, '\n');
                size_t n = e ? (size_t)(e - x) : strlen(x);

                block_line(&t, x, n && x[n - 1] == '\r' ? n - 1 : n, s);
                x = e ? e + 1 : p;
            }
            pend = NULL;
            prev = -1;
            session = m == 11 && !memcmp(p + 6, "start", 5);
        } else if (session && step_id(p, m, &id, &idlen)) {
            mine = idlen == jl && !memcmp(id, s->job, jl);
            /* the lines without an ID before it: its step's, but before a
               JOB line (a job begins with it) the previous step's */
            if (pend) {
                int to = m > 4 && !memcmp(p, "JOB\t", 4) && prev >= 0 ? prev : mine;

                for (const char *x = pend; to == 1 && x < p;) {
                    const char *e = strchr(x, '\n');
                    size_t n = e ? (size_t)(e - x) : strlen(x);

                    block_line(&t, x, n && x[n - 1] == '\r' ? n - 1 : n, s);
                    x = e ? e + 1 : p;
                }
                pend = NULL;
            }
            if (mine) {
                block_line(&t, p, m, s);
                keep = t.n;
            }
            prev = mine;
        } else if (session && !pend)
            pend = p;
        p = eol ? eol + 1 : NULL;
    }
    /* a log that ends inside a session (a crash): the lines behind the last
       ID line are its step's (and cut below, as those behind the last ID
       line of a session, unless the ID comes again in a later session) */
    for (const char *x = pend; x && prev == 1 && *x;) {
        const char *e = strchr(x, '\n');
        size_t n = e ? (size_t)(e - x) : strlen(x);

        block_line(&t, x, n && x[n - 1] == '\r' ? n - 1 : n, s);
        x = e ? e + 1 : x + n;
    }
    if (t.bad) {
        free(t.p);
        return NULL;
    }
    /* the block ends with the last line that carries the ID */
    if (t.p)
        t.p[t.n = keep] = 0;
    return t.p ? t.p : strdup("");
}

int bugorig_observe(const struct bugorig_outputs *out, struct bugorig_obs *o)
{
    struct text t[NNAMES];
    size_t k;
    int r = 0;

    memset(o, 0, sizeof *o);
    memset(t, 0, sizeof t);
    text_add(&t[0], "%s\n", out->session ? out->session : "failed");
    compile_of(out->log, out->job ? out->job : "j000", &t[1]);
    lines_of(out->run, &t[2], NULL);
    lines_of(out->blitz2, &t[3], out->log);
    log_of(out->log, &t[4]);
    for (k = 0; k < NNAMES; k++) {
        if (t[k].bad || add(o, names[k], strlen(names[k]), t[k].p ? t[k].p : "", t[k].n))
            r = -1;
        free(t[k].p);
    }
    if (r)
        bugorig_free(o);
    return r;
}

/* ------------------------------------------------------------- judging */

/* expected lines against observed lines: a line ending in '*' matches
   every line that begins with the text before it, a line "..." any
   number of lines (also none) - the matcher of tools/lib/bugorigcmp */
#define text_matches bugorigcmp_matches

static const char *expected(const struct bugorig_obs *e, const char *name)
{
    const char *s = bugorig_get(e, name);

    return s ? s : !strcmp(name, "session") ? "done\n" : NULL;
}

int bugorig_matches(const struct bugorig_obs *e, const struct bugorig_obs *o)
{
    size_t k;

    for (k = 0; k < NNAMES; k++) {
        const char *w = expected(e, names[k]), *g = bugorig_get(o, names[k]);

        if (w && !text_matches(w, g ? g : ""))
            return 0;
    }
    return 1;
}

/* o and ref the same in the sections of the expectation; ref is the
   recorded original: a line of it that was edited to a wildcard (`*` at the
   end, `...`) matches as in an expectation, the others must be equal */
static int same_as(const struct bugorig_obs *e, const struct bugorig_obs *ref,
                   const struct bugorig_obs *o)
{
    size_t k;

    for (k = 0; k < NNAMES; k++) {
        const char *a = bugorig_get(ref, names[k]), *b = bugorig_get(o, names[k]);

        if (expected(e, names[k]) && !text_matches(a ? a : "", b ? b : ""))
            return 0;
    }
    return 1;
}

static void indent(struct text *why, const char *label, const char *s)
{
    const char *p = s && *s ? s : "(empty)\n";

    text_add(why, "    %s:\n", label);
    while (*p) {
        size_t m = strcspn(p, "\n");

        text_add(why, "      %.*s\n", (int)m, p);
        p += m + (p[m] == '\n');
    }
}

/* the sections of e in which o does not match, indented */
static void explain(const struct bugorig_obs *e, const struct bugorig_obs *o, const char *tag,
                    struct text *why)
{
    size_t k;

    for (k = 0; k < NNAMES; k++) {
        const char *w = expected(e, names[k]), *g = bugorig_get(o, names[k]);

        if (!w || text_matches(w, g ? g : ""))
            continue;
        text_add(why, "  [%s]\n", names[k]);
        indent(why, "expected (correct)", w);
        indent(why, tag, g);
    }
}

enum bugorig_verdict bugorig_judge(const struct bugorig_obs *e, const struct bugorig_obs *ref,
                                   const struct bugorig_obs *o, struct text *why)
{
    /* a fixed test: only the expectation counts */
    if (!ref) {
        if (bugorig_matches(e, o))
            return BUGORIG_FIXED;
        if (why)
            explain(e, o, "observed", why);
        return BUGORIG_REGRESSED;
    }
    if (bugorig_matches(e, ref)) {
        if (why)
            text_add(why, "  the original shows the expected (correct) behaviour: either it does "
                     "not have the bug or the expectation describes the bug\n");
        return BUGORIG_BROKEN;
    }
    if (bugorig_matches(e, o))
        return BUGORIG_FIXED;
    if (same_as(e, ref, o)) {
        if (why)
            explain(e, o, "observed (as the original)", why);
        return BUGORIG_REPRODUCED;
    }
    if (why) {
        explain(e, o, "observed", why);
        explain(e, ref, "the original", why);
    }
    return BUGORIG_DIFFERS;
}

const char *bugorig_verdict_name(enum bugorig_verdict v)
{
    switch (v) {
    case BUGORIG_FIXED: return "FIXED";
    case BUGORIG_REPRODUCED: return "REPRODUCED";
    case BUGORIG_DIFFERS: return "DIFFERS";
    case BUGORIG_REGRESSED: return "REGRESSED";
    default: return "BROKEN";
    }
}

int bugorig_load_orig(const char *text, const char *path, struct bugorig_obs *o, char *err,
                      size_t errlen)
{
    char msg[300], *t;
    int r;

    memset(o, 0, sizeof *o);
    if (bugorigcmp_check_varies(text, path, err, errlen))
        return -1;
    if (!(t = strdup(text))) {
        snprintf(err, errlen, "out of memory");
        return -1;
    }
    bugorigcmp_strip_varies(t);
    r = bugorig_parse(t, o, msg, sizeof msg);
    free(t);
    if (r)
        snprintf(err, errlen, "%s: %s", path, msg);
    return r;
}

/* ---------------------------------------------------------- recording */

int bugorig_format(const struct bugorig_obs *o, const char *note, struct text *t, char *err,
                   size_t errlen)
{
    struct bugorig_obs back;
    size_t k;
    int r = -1;

    memset(t, 0, sizeof *t);
    if (note && *note) {
        if (strchr(note, '\n')) {
            snprintf(err, errlen, "the note has a line feed");
            return -1;
        }
        text_add(t, "# %s\n", note);
    }
    for (k = 0; k < o->n; k++)
        text_add(t, "[%s]\n%s", o->sec[k].name, o->sec[k].text);
    if (t->bad) {
        snprintf(err, errlen, "out of memory");
        goto fail;
    }
    /* it must read back as what it was: a line of the program's output
       that looks like a section header ([run]) would not */
    if (!bugorig_parse(t->p ? t->p : "", &back, err, errlen)) {
        r = back.n == o->n ? 0 : -1;
        for (k = 0; r == 0 && k < o->n; k++) {
            const char *s = bugorig_get(&back, o->sec[k].name);

            if (!s || strcmp(s, o->sec[k].text))
                r = -1;
        }
        bugorig_free(&back);
    }
    if (!r)
        return 0;
    snprintf(err, errlen, "the observation does not read back as it is (a line that looks "
             "like a [section] header)");
fail:
    free(t->p);
    memset(t, 0, sizeof *t);
    return -1;
}
