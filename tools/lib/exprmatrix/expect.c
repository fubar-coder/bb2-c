/*
 * expect.c - the committed tests of the expression matrix (OpenSpec changes
 * expression-type-matrix, task 3.1, and exprmatrix-model-tests;
 * exprmatrix.h, em_expect): from the description, the model and the few
 * measured values the model cannot compute (em_measured), the tests of the
 * BASIC test model of the agreement, baseline and fixed cells, the
 * bug-orig tests of the open cells, the tests of the refused cells and the
 * list of the cells left out; and the named cells of type-system-rework
 * (the cells whose value the rework's rules change, named_cells; their
 * tests of #1235, sort_named).
 *
 * Every cell is looked at in its modes: a cell of a destination,
 * parameter, If or Print context in one ('v'), an index cell unchecked
 * ('u', only where every compiler reads an element of the array) and
 * checked ('c', runtime error checking on; a cell outside the array is
 * the runtime error, caught by SetErr).  In a mode the original's value o,
 * the expected value e and the port's value p (the port before
 * type-system-rework, EM_RULES_PORTNOW; the port of this commit has the
 * rework's rules, EM_RULES_PORTFIX, whose named cells are the cells of the
 * tests of #1235, sort_named) give the cell's class there: o = e = p agreement (or
 * baseline: the original's measured value where no recorded rule covers
 * the cell), o != e = p fixed by its issue, o = p != e open, anything
 * else left out (a port defect, reported).  The cells of an issue fixed
 * after the matrix was committed (its rule outside EM_RULES_MATRIX: #1178
 * and later) stay in their bug-orig tests when the fix comes (option T1 of
 * quick-long-arithmetic, design decision 13; ~/.local/share/bb2-c-work/decisions/rounds/quick/decisions.md 2026-11-22,
 * "T1 for all fixes", and rounds/tree/decisions.md 2026-11-24,
 * "exprmatrix-model-tests: Q1 and Q2"): o != e = p gives the open test
 * again, with fixed-orig = N in its configuration; a cell of two such
 * issues of which one is fixed stays in its test without fixed-orig (it
 * fails until the second fix).  A source holds the cells of one context,
 * value set, mode and class (design decision 2b), at most
 * cells-per-source; its foldable constant MOD cells come last (#1049: a
 * folded constant MOD as modlib's first use drops its relocations, and a
 * Long or Float MOD after it crashes the originals).
 *
 * A test checks each cell under its key (em_case_text) and declares the
 * values of the configurations with original material that differ from
 * the expected ones as deviations (deviate); the refused cells are data
 * sources of tests per operator or issue set (emit_refused).
 *
 * The agreement and fixed sources of a destination, parameter, If or Print
 * context and the unchecked index sources are also AmiBlitz3 tests (task
 * 3.5, design decision 9; change ab3-test-model): tests of the BASIC test
 * model in tests/ab3/model/exprmatrix/ without the cells AmiBlitz3
 * refuses, the cells of blitz2-ab3 (compiler = "ab3": the port's compiler,
 * one core, with AmiBlitz3's libraries, which have the CD's #199 and #234:
 * the port's value with the CD's libraries) and of AmiBlitz3's compiler
 * (compiler = "amiblitz3"), its measured values where they differ as the
 * deviations of its cells with their row of docs/ab3/variant.md
 * (emit_ab3).
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "exprmatrix.h"

struct buf {
    char *s;
    size_t n, cap;
    int oom;
};

static void put(struct buf *b, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

static void put(struct buf *b, const char *fmt, ...)
{
    va_list ap;
    int n;

    if (b->oom)
        return;
    for (;;) {
        size_t room = b->cap - b->n;

        va_start(ap, fmt);
        n = vsnprintf(b->s ? b->s + b->n : NULL, room, fmt, ap);
        va_end(ap);
        if (n < 0) {
            b->oom = 1;
            return;
        }
        if ((size_t)n < room) {
            b->n += (size_t)n;
            return;
        }
        size_t cap = b->cap ? b->cap * 2 : 1024;
        while (cap - b->n <= (size_t)n)
            cap *= 2;
        char *s = realloc(b->s, cap);
        if (!s) {
            b->oom = 1;
            return;
        }
        b->s = s;
        b->cap = cap;
    }
}

/* ---------------------------------------------------------- the places */

#define DIR_SRC "tests/corpus/tests-exprmatrix/"
#define DIR_BUG "tests/bug-orig/compiler/"
#define DIR_CORPUS "tests/bug-orig/exprmatrix/"
#define DIR_REG "tests/bug-orig/regression/"
#define DIR_AB3 "tests/ab3/model/exprmatrix/"
#define LEFT_OUT DIR_SRC "left-out.txt"
#define NAMED DIR_SRC "named-cells.tsv"

static int ends(const char *s, const char *suffix)
{
    size_t n = strlen(s), m = strlen(suffix);

    return n >= m && !strcmp(s + n - m, suffix);
}

/* a file of the BASIC test model in dir: ID.test.bas, ID.test.toml or a
   data source ID.test/NAME.bas; *id the start of ID (rest of the path) */
static int model_file(const char *path, const char *dir, const char **id)
{
    size_t n = strlen(dir);
    const char *r = path + n, *slash, *t;

    if (strncmp(path, dir, n) || !*r)
        return 0;
    *id = r;
    slash = strchr(r, '/');
    if (!slash)
        return ends(r, ".test.bas") || ends(r, ".test.toml");
    if (strchr(slash + 1, '/') || !slash[1] || !ends(slash, ".bas"))
        return 0;
    t = slash - 5;
    return t > r && !strncmp(t, ".test", 5);
}

int em_expect_owns(const char *path)
{
    const char *r;

    if (!strcmp(path, LEFT_OUT) || !strcmp(path, NAMED) || model_file(path, DIR_CORPUS, &r))
        return 1;
    if (model_file(path, DIR_BUG, &r))
        return !strncmp(r, "compiler-expr-", 14) && r[14] >= '1' && r[14] <= '9';
    if (model_file(path, DIR_REG, &r))
        return !strncmp(r, "compiler-expr-refused-", 22);
    if (model_file(path, DIR_AB3, &r))
        return 1;
    return 0;
}

/* ------------------------------------------------- the measured values */

static int is_index(const struct em_cell *c)
{
    return c->ctx == EM_I1 || c->ctx == EM_I2;
}

/* an index cell with checked values (the string cells were measured
   unchecked only) */
static int has_checked(const struct em_cell *c)
{
    return is_index(c) && c->left != EM_S;
}

/* the rule sets whose value a row of the measured table may have to give */
static const uint64_t want_rules[] = { EM_RULES_ORIG, EM_RULES_FIXED, EM_RULES_PORTNOW,
                                       (EM_RULES_PORTNOW & ~EM_RULES_LIBFIX) | EM_R_CDLIB };

static int model_unknown(const struct em_matrix *m, const struct em_cell *c)
{
    for (size_t i = 0; i < sizeof want_rules / sizeof want_rules[0]; i++)
        for (int chk = 0; chk <= has_checked(c); chk++) {
            struct em_value v;

            em_model(m, c, want_rules[i], chk, &v);
            if (v.text[0] == '?')
                return 1;
        }
    return 0;
}

static int by_key(const void *a, const void *b)
{
    return strcmp((*(const struct em_cell *const *)a)->key, (*(const struct em_cell *const *)b)->key);
}

static const struct em_cell *find_cell(const struct em_cell *const *idx, size_t n, const char *key)
{
    size_t lo = 0, hi = n;

    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        int c = strcmp(idx[mid]->key, key);

        if (!c)
            return idx[mid];
        if (c < 0)
            lo = mid + 1;
        else
            hi = mid;
    }
    return NULL;
}

static const char *const header =
    "key\tsource\tc210\tc195\tportcd\tclib\tab3\tc210_on\tc195_on\tportcd_on\tclib_on\n";

char *em_measured(const struct em_matrix *m, const struct em_table *t)
{
    const struct em_cell **idx = malloc((m->ncells ? m->ncells : 1) * sizeof *idx);
    struct buf b = { 0 };

    if (!idx)
        return NULL;
    for (size_t i = 0; i < m->ncells; i++)
        idx[i] = &m->cells[i];
    qsort(idx, m->ncells, sizeof *idx, by_key);
    put(&b, "%s", header);
    for (size_t i = 0; i < t->n; i++) {
        const struct em_row *r = &t->rows[i];
        const struct em_cell *c = find_cell(idx, m->ncells, r->key);

        if (!c)
            continue;
        if (!model_unknown(m, c)
            && !(r->has[EM_AB3] && strcmp(r->v[EM_AB3], r->v[EM_C195])))
            continue;
        put(&b, "%s\t-", r->key);
        for (int k = 0; k < EM_NCOLS; k++)
            put(&b, "\t%s", r->has[k] ? r->v[k] : "");
        put(&b, "\n");
    }
    free(idx);
    if (b.oom) {
        free(b.s);
        return NULL;
    }
    return b.s;
}

static int by_sig(const void *a, const void *b)
{
    unsigned long long x = ((const struct em_pow *)a)->sig, y = ((const struct em_pow *)b)->sig;

    return x < y ? -1 : x > y;
}

int em_pows(const struct em_matrix *m, const struct em_table *t, struct em_pow **out, size_t *n, char **errors)
{
    const struct em_cell **idx = malloc((m->ncells ? m->ncells : 1) * sizeof *idx);
    struct em_pow *p = malloc((t->n ? t->n : 1) * sizeof *p);
    struct buf err = { 0 };
    size_t np = 0, k = 0;
    int nerr = 0;

    *out = NULL;
    *n = 0;
    *errors = NULL;
    if (!idx || !p) {
        free(idx);
        free(p);
        return -1;
    }
    for (size_t i = 0; i < m->ncells; i++)
        idx[i] = &m->cells[i];
    qsort(idx, m->ncells, sizeof *idx, by_key);
    for (size_t i = 0; i < t->n; i++) {
        const struct em_row *r = &t->rows[i];
        const struct em_cell *c = find_cell(idx, m->ncells, r->key);
        const char *v = r->v[EM_C195];
        struct em_value o;
        char *end;
        unsigned long f;

        if (!c || c->ctx != EM_DF || c->op != EM_POW || !r->has[EM_C195])
            continue;
        f = strtoul(v, &end, 16);
        if (strlen(v) != 8 || *end) {
            put(&err, "%s: the measured power %s is no Float\n", r->key, v);
            nerr++;
            continue;
        }
        em_model(m, c, EM_RULES_ORIG, 0, &o);
        p[np].sig = o.sig;
        p[np].bits = (uint32_t)f;
        np++;
    }
    free(idx);
    qsort(p, np, sizeof *p, by_sig);
    for (size_t i = 0; i < np; i++) {
        if (k && p[k - 1].sig == p[i].sig) {
            if (p[k - 1].bits != p[i].bits) {
                put(&err, "the operands %016llX have the measured powers %08X and %08X\n", p[i].sig,
                    (unsigned)p[k - 1].bits, (unsigned)p[i].bits);
                nerr++;
            }
            continue;
        }
        p[k++] = p[i];
    }
    if (err.oom) {
        free(err.s);
        free(p);
        return -1;
    }
    if (nerr) {
        *errors = err.s;
        free(p);
        return 1;
    }
    free(err.s);
    if (!k) {
        free(p);
        p = NULL;
    }
    *out = p;
    *n = k;
    return 0;
}

/* ---------------------------------------------------- the files */

void em_files_free(struct em_file *f, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        free(f[i].path);
        free(f[i].text);
    }
    free(f);
}

struct out {
    struct em_file *f;
    size_t n, cap;
    int oom;
};

/* adds a file (takes text) */
static void add_file(struct out *o, char *path, char *text)
{
    if (o->oom || !path || !text) {
        free(path);
        free(text);
        o->oom = 1;
        return;
    }
    if (o->n == o->cap) {
        size_t cap = o->cap ? o->cap * 2 : 256;
        struct em_file *f = realloc(o->f, cap * sizeof *f);

        if (!f) {
            free(path);
            free(text);
            o->oom = 1;
            return;
        }
        o->f = f;
        o->cap = cap;
    }
    o->f[o->n].path = path;
    o->f[o->n].text = text;
    o->n++;
}

static char *str_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

static char *str_printf(const char *fmt, ...)
{
    va_list ap;
    int n;
    char *s;

    va_start(ap, fmt);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0 || !(s = malloc((size_t)n + 1)))
        return NULL;
    va_start(ap, fmt);
    vsnprintf(s, (size_t)n + 1, fmt, ap);
    va_end(ap);
    return s;
}

/* ------------------------------------------------- the cells by mode */

enum kind_of {
    K_CORPUS,                   /* agreement, baseline, fixed: a corpus source */
    K_OPEN,                     /* open: a bug-orig test */
    K_REFUSED,                  /* refused by the original and the port: one representative */
    K_OPEN_REFUSED              /* refused after a fix: one representative, a bug-orig test */
};

struct ent {
    const struct em_cell *c;
    char o[EM_TEXT_MAX], e[EM_TEXT_MAX];
    char a[EM_TEXT_MAX];        /* AmiBlitz3's value (unchecked only; "" in mode c) */
    char pc[EM_TEXT_MAX];       /* the port's value with the CD's libraries */
    char oc[EM_TEXT_MAX];       /* the original compiler's value with the C libraries (the corpus) */
};

struct group {
    enum kind_of kind;
    char mode;                  /* 'v', 'u', 'c' */
    enum em_ctx ctx;
    size_t set;
    char tag[48];               /* agree, base, fixed-N, open-N; refused: OP-L-R */
    char issues[32];
    struct ent *e;
    size_t n, cap;
};

/* a group of the named cells that compile after the change (sort_named) */
static int is_now(const struct group *g)
{
    return !strncmp(g->tag, "now-", 4);
}

/* the operand class of a refused cell: I a whole number, Q, F, C (a
   fraction constant), S */
static char kind_class(int k)
{
    switch (k) {
    case EM_Q: return 'Q';
    case EM_F: return 'F';
    case EM_CF: return 'C';
    case EM_S: return 'S';
    default: return 'I';
    }
}

static int is_const(int k)
{
    return k == EM_CB || k == EM_CW || k == EM_CL || k == EM_CF;
}

/* a MOD the original folds: both operands constants and the operation
   Byte, Word or Quick (a Long or Float MOD is not folded).  #1049: such a
   MOD as the first use of modlib drops modlib's relocations and a Long or
   Float MOD after it crashes the originals, so these go last */
static int folded_mod(const struct em_matrix *m, const struct em_cell *c, int checked)
{
    struct em_value v;

    if (c->op != EM_MOD || !is_const(c->left) || c->right < 0 || !is_const(c->right))
        return 0;
    em_model(m, c, EM_RULES_ORIG, checked, &v);
    return !(v.flags & EM_F_MODLF);
}

struct groups {
    struct group *g;
    size_t n, cap;
    int oom;
};

static struct group *group_of(struct groups *gs, enum kind_of kind, char mode, const struct em_cell *c,
                              const char *tag, const char *issues)
{
    for (size_t i = 0; i < gs->n; i++) {
        struct group *g = &gs->g[i];

        if (g->kind == kind && g->mode == mode && !strcmp(g->tag, tag) && !strcmp(g->issues, issues)
            && (kind == K_REFUSED || kind == K_OPEN_REFUSED || (g->ctx == c->ctx && g->set == c->set)))
            return g;
    }
    if (gs->n == gs->cap) {
        size_t cap = gs->cap ? gs->cap * 2 : 64;
        struct group *g = realloc(gs->g, cap * sizeof *g);

        if (!g) {
            gs->oom = 1;
            return NULL;
        }
        gs->g = g;
        gs->cap = cap;
    }
    struct group *g = &gs->g[gs->n++];

    memset(g, 0, sizeof *g);
    g->kind = kind;
    g->mode = mode;
    g->ctx = c->ctx;
    g->set = c->set;
    snprintf(g->tag, sizeof g->tag, "%s", tag);
    snprintf(g->issues, sizeof g->issues, "%s", issues);
    return g;
}

static void group_add(struct groups *gs, struct group *g, const struct em_cell *c, const char *o, const char *e,
                      const char *a, const char *pc, const char *oc)
{
    if (!g)
        return;
    if (g->n == g->cap) {
        size_t cap = g->cap ? g->cap * 2 : 64;
        struct ent *n = realloc(g->e, cap * sizeof *n);

        if (!n) {
            gs->oom = 1;
            return;
        }
        g->e = n;
        g->cap = cap;
    }
    g->e[g->n].c = c;
    snprintf(g->e[g->n].o, EM_TEXT_MAX, "%s", o);
    snprintf(g->e[g->n].e, EM_TEXT_MAX, "%s", e);
    snprintf(g->e[g->n].a, EM_TEXT_MAX, "%s", a);
    snprintf(g->e[g->n].pc, EM_TEXT_MAX, "%s", pc);
    snprintf(g->e[g->n].oc, EM_TEXT_MAX, "%s", oc);
    g->n++;
}

/* a printed value or a runtime error caught by SetErr (mode c) */
static int printable(const char *v, char mode)
{
    if (v[0] != '!')
        return v[0] != '?';
    return mode == 'c' && !strcmp(v, "!runtime");
}

/* ------------------------------------------------------------- texts */

static const struct {
    const char *issue, *bug;
} bugs[] = {
    { "1177", "a comparison is computed in the type so far of its context, not with its operands' own values" },
    { "1178", "a Quick fetched while the type so far is Long is cut to a whole number at once" },
    { "1179", "a later array index is computed as a Word without runtime error checking" },
    { "1187", "a Float condition tests d1, what the code before left there, not the value" },
    { "1188", "a constant with a fraction is cut to a whole number when the type so far is Byte" },
    { "1189", "^ with a negative base drops the sign of the power" },
    { "1209", "NOT, AND, OR and EOR under a Quick type so far work on the 16.16 bits, the fraction included" },
    { "1218", "a Byte AND, OR and EOR keeps bits 8-15 of its left operand, so widened it is a wrong Word or Long" },
    { "1235", "the operand-only type system: every operation is typed by its operands, the destination only converts the finished value" },
    { "199", "the CD's quickmult adds the high words' product beyond the Quick range" },
    { "234", "the CD's printlib prints a Quick that rounds to 0 as \"-.\"" },
};

static const char *bug_text(const char *issue)
{
    for (size_t i = 0; i < sizeof bugs / sizeof bugs[0]; i++)
        if (!strcmp(bugs[i].issue, issue))
            return bugs[i].bug;
    return NULL;
}

/* the rule of an issue of the model (0: none, a library issue) */
static uint64_t issue_rule(const char *issue)
{
    static const struct {
        const char *issue;
        uint64_t rule;
    } rules[] = {
        { "1177", EM_R_1177 }, { "1178", EM_R_1178 }, { "1179", EM_R_1179 },
        { "1187", EM_R_1187 }, { "1188", EM_R_1188 }, { "1189", EM_R_1189 }, { "1209", EM_R_1209 },
        { "1218", EM_R_1218 }, { "1235", EM_R_TSR },
    };

    for (size_t i = 0; i < sizeof rules / sizeof rules[0]; i++)
        if (!strcmp(rules[i].issue, issue))
            return rules[i].rule;
    return 0;
}

/* the rules of the issues "1178+1189" */
static uint64_t issue_rules(const char *issues)
{
    char tmp[32];
    char *p, *save = NULL;
    uint64_t r = 0;

    snprintf(tmp, sizeof tmp, "%s", issues);
    for (p = strtok_r(tmp, "+", &save); p; p = strtok_r(NULL, "+", &save))
        r |= issue_rule(p);
    return r;
}

/* issues ("1178+1189") all fixed after the matrix was committed (their
   rules outside EM_RULES_MATRIX): returns 1 with *nfixed the number of
   them in the port's rules port and *n their number; 0 otherwise */
static int late_issues(const char *issues, uint64_t port, int *nfixed, int *n)
{
    char tmp[32];
    char *p, *save = NULL;

    *nfixed = *n = 0;
    if (!issues[0])
        return 0;
    snprintf(tmp, sizeof tmp, "%s", issues);
    for (p = strtok_r(tmp, "+", &save); p; p = strtok_r(NULL, "+", &save)) {
        uint64_t r = issue_rule(p);

        if (!r || (r & EM_RULES_MATRIX))
            return 0;
        ++*n;
        if (r & port)
            ++*nfixed;
    }
    return 1;
}

/* the issue of "fixed-orig = N" of a test of issues fixed after the matrix,
   all of them in the port's rules port: N the last of them (the order of
   the model's steps, the order the fixes are planned in); NULL: none */
static const char *fixed_issue(const char *issues, uint64_t port)
{
    int nf, n;
    const char *last;

    if (!late_issues(issues, port, &nf, &n) || nf != n)
        return NULL;
    last = strrchr(issues, '+');
    return last ? last + 1 : issues;
}

/* the issue of type-system-rework, an extension of the port (Q19: its tests
   have extension = N, not fixed-orig) */
#define EXTENSION_ISSUE "1235"

/* the key of the configuration that names the issue of a fixed test */
static const char *fixed_key(const char *issue)
{
    return !strcmp(issue, EXTENSION_ISSUE) ? "extension" : "fixed-orig";
}

/* "1178+1189" -> "#1178 and #1189" */
static void issue_list(char *out, size_t n, const char *issues)
{
    char tmp[32];
    char *p, *save = NULL;
    size_t k = 0, count = 0;

    snprintf(tmp, sizeof tmp, "%s", issues);
    for (p = strtok_r(tmp, "+", &save); p; p = strtok_r(NULL, "+", &save))
        count++;
    snprintf(tmp, sizeof tmp, "%s", issues);
    out[0] = 0;
    for (p = strtok_r(tmp, "+", &save); p; p = strtok_r(NULL, "+", &save)) {
        k++;
        snprintf(out + strlen(out), n - strlen(out), "%s#%s", k == 1 ? "" : k == count ? " and " : ", ", p);
    }
}

static void put_wrapped(struct buf *b, const char *prefix, const char *text)
{
    const char *p = text;

    while (*p) {
        const char *end = p, *brk = NULL;
        size_t width = 72 - strlen(prefix);

        while (*end && (size_t)(end - p) <= width) {
            if (*end == ' ')
                brk = end;
            end++;
        }
        if (!*end)
            brk = end;
        else if (!brk)
            brk = end;
        put(b, "%s%.*s\n", prefix, (int)(brk - p), p);
        p = *brk ? brk + 1 : brk;
    }
}

static const char *mode_text(char mode)
{
    return mode == 'c' ? ", runtime error checking on" : mode == 'u' ? ", runtime error checking off" : "";
}

/* ---------------------------------------------------------- em_expect */

struct ctx {
    const struct em_matrix *m;
    const char *desc;
    uint64_t port;              /* the port's rules the classes and the named cells are made by
                                   (EM_RULES_PORTNOW, the port before type-system-rework) */
    uint64_t now;               /* the port's rules of this commit (EM_RULES_PORTFIX) */
    int fixnamed;               /* now has the rework's rules: the named cells are its tests (#1235) */
    struct out out;
    struct buf left, rep, err;
    size_t nerr;
    size_t counts[8];           /* cells per kind_of, and left out (4) */
    size_t files_kind[4];
    size_t nm[4];               /* the named cells: in value tests, in compile-now tests, in refused tests, left out */
    size_t ab3_cases, ab3_cells, ab3_refused, ab3_d1, ab3_ref, ab3_differ;
};

/* the cells of a group in the order they are written: the folded
   constant MOD cells last */
static void order(const struct em_matrix *m, struct group *g)
{
    size_t k = 0;
    struct ent *tmp = malloc((g->n ? g->n : 1) * sizeof *tmp);

    if (!tmp)
        return;
    for (int pass = 0; pass < 2; pass++)
        for (size_t i = 0; i < g->n; i++)
            if (folded_mod(m, g->e[i].c, g->mode == 'c') == pass)
                tmp[k++] = g->e[i];
    memcpy(g->e, tmp, g->n * sizeof *tmp);
    free(tmp);
}

static char *text_of(struct buf *b)
{
    if (b->oom) {
        free(b->s);
        return NULL;
    }
    return b->s ? b->s : strdup("");
}

/* the header head, every comment line of it longer than 96 characters
   wrapped (TED takes lines of at most 128); malloc'd, NULL out of memory */
static char *wrap_head(struct buf *head)
{
    struct buf b = { 0 };
    const char *p = head->s;

    if (head->oom || !p)
        return NULL;
    while (*p) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);

        if (len > 96 && !strncmp(p, "; ", 2)) {
            char *line = strndup(p + 2, len - 2);

            if (!line)
                b.oom = 1;
            else
                put_wrapped(&b, "; ", line);
            free(line);
        } else
            put(&b, "%.*s\n", (int)len, p);
        p += len + (eol ? 1 : 0);
    }
    return text_of(&b);
}

/* the source of the cells with the header head (wrap_head) in the old
   form (em_source_text); malloc'd, NULL out of memory */
static char *source_of(const struct em_matrix *m, const struct em_cell *const *cells, size_t n, struct buf *head,
                       int seterr, int *line_of)
{
    char *h = wrap_head(head), *src;

    if (!h)
        return NULL;
    src = em_source_text(m, cells, n, h, seterr, line_of);
    free(h);
    return src;
}

/* an If cell that AmiBlitz3 folds to a Float constant: arithmetic or a
   unary minus of constants, one with a fraction (AmiBlitz3 keeps it, as the
   fix of #1188).  Its condition is a Float, which AmiBlitz3 tests in d1
   without loading it there (#1187), and a folded constant leaves d1 as the
   line before left it: the value depends on the cells before it in the
   source (measured: if-div-cb-cf-A F in the measurement, T in its corpus
   source), so it is no value of the cell */
static int ab3_d1(const struct em_cell *c)
{
    if (c->ctx != EM_IF || (c->op > EM_POW && c->op != EM_NEG))
        return 0;
    return is_const(c->left) && (c->right < 0 || is_const(c->right)) && (c->left == EM_CF || c->right == EM_CF);
}

/* the header of a bug-orig test of issues */
static void bug_header(struct buf *b, const char *id, const char *issues, const char *what, const char *correct)
{
    char list[64], tmp[32];
    char *p, *save = NULL;
    int two = strchr(issues, '+') != NULL;

    issue_list(list, sizeof list, issues);
    put(b, "; %s (%s) - expression matrix: %s\n", id, list, what);
    snprintf(tmp, sizeof tmp, "%s", issues);
    for (p = strtok_r(tmp, "+", &save); p; p = strtok_r(NULL, "+", &save)) {
        const char *t = bug_text(p);
        struct buf l = { 0 };

        if (!strcmp(p, EXTENSION_ISSUE))
            put(&l, "An extension of the port (#%s): %s; the original computes by the type so far.", p,
                t ? t : "?");
        else
            put(&l, "BUG(orig) (#%s): %s.", p, t ? t : "?");
        if (!l.oom)
            put_wrapped(b, "; ", l.s);
        free(l.s);
    }
    put(b, "%s", correct);
    if (two)
        put(b, "; The cells need the fixes of both issues: after the first fix the port\n"
               "; neither reproduces the original nor meets the expectation and the test fails;\n"
               "; the commit of the second fix marks it fixed.\n");
}

/* ------------------------------------------------- the model's files */

/* text as the inside of a TOML basic string (quote also escapes '"' and
   '\' a second time: a string of a predicate inside the TOML string) */
static void put_toml(struct buf *b, const char *text, int quote)
{
    for (const char *p = text; *p; p++) {
        if (*p == '\n')
            put(b, "\\n");
        else if (*p == '"' || *p == '\\')
            put(b, quote ? "\\\\\\%c" : "\\%c", *p);
        else
            put(b, "%c", *p);
    }
}

/* the configurations with original material of a test: the port with the
   CD's libraries, the original compiler with them and (the corpus) with
   the C libraries */
enum { CF_PC, CF_OD, CF_OC, CF_N };

/* the tables of the deviations: the original compiler's cells, the CD's
   libraries' cells, one per configuration */
enum { T_COMPILER, T_LIBS, T_PC, T_OD, T_OC, T_N };

struct devs {
    const char *orig;           /* "orig195" (bug-orig area), "orig210" (the corpus) */
    int has_oc;                 /* the configuration CF_OC is a cell */
    struct buf t[T_N];
    size_t n;                   /* the deviations written */
};

typedef void (*devline)(struct buf *b, const char *query, const char *value);

/* the deviation of query with the expected value e and the value v[CF]
   of each configuration: in the table of the original compiler when it
   alone differs (both library sets alike), in that of the CD's libraries
   when they alone differ (both compilers alike), else in the table of each
   configuration that differs; f writes its lines */
static void deviate(struct devs *d, const char *query, const char *e, const char *const v[CF_N], devline f)
{
    int s[CF_N] = { 0 };
    int nc = d->has_oc ? CF_N : CF_OC, any = 0;

    for (int c = 0; c < nc; c++)
        any |= s[c] = strcmp(v[c], e) != 0;
    if (!any)
        return;
    d->n++;
    if (s[CF_OD] && !s[CF_PC] && (!d->has_oc || (s[CF_OC] && !strcmp(v[CF_OD], v[CF_OC]))))
        f(&d->t[T_COMPILER], query, v[CF_OD]);
    else if (s[CF_PC] && s[CF_OD] && (!d->has_oc || !s[CF_OC]) && !strcmp(v[CF_PC], v[CF_OD]))
        f(&d->t[T_LIBS], query, v[CF_PC]);
    else
        for (int c = 0; c < nc; c++)
            if (s[c])
                f(&d->t[T_PC + c], query, v[c]);
}

/* the tables of d, each behind its header */
static void put_devs(struct buf *b, struct devs *d)
{
    for (int k = 0; k < T_N; k++) {
        if (!d->t[k].n)
            continue;
        switch (k) {
        case T_COMPILER: put(b, "\n[deviations.\"compiler=%s\"]\n", d->orig); break;
        case T_LIBS: put(b, "\n[deviations.\"libs=cd\"]\n"); break;
        case T_PC: put(b, "\n[deviations.\"compiler=port,libs=cd\"]\n"); break;
        case T_OD: put(b, "\n[deviations.\"compiler=%s,libs=cd\"]\n", d->orig); break;
        default: put(b, "\n[deviations.\"compiler=%s,libs=clib\"]\n", d->orig); break;
        }
        if (d->t[k].oom)
            b->oom = 1;
        else
            put(b, "%s", d->t[k].s);
    }
}

static void devs_free(struct devs *d)
{
    for (int k = 0; k < T_N; k++)
        free(d->t[k].s);
}

/* the compile result of a data source as a predicate value */
static void data_line(struct buf *b, const char *query, const char *value)
{
    put(b, "\"%s\" = \"== ", query);
    if (!strcmp(value, "ok"))
        put(b, "ok\"\n");
    else {
        put(b, "\\\"");
        put_toml(b, value, 1);
        put(b, "\\\"\"\n");
    }
}

/* the operands of a refused cell as the header names them */
static void operands_text(struct buf *b, const struct em_cell *c)
{
    if (c->right >= 0)
        put(b, "the operands %c and %c", kind_class(c->left), kind_class(c->right));
    else
        put(b, "the operand %c", kind_class(c->left));
}

/*
 * The test of the refused cells of the groups gl[0..n) (one operator, or
 * one issue set: bug): a data source ID.test/NAME.bas per group, the
 * source of one representative cell, compiled by each cell of the test,
 * which asserts its error; for a bug-orig test the original's compile,
 * which gives no error, is the deviation.  The case only makes the driver.
 */
static void emit_refused_test(struct ctx *x, struct group *const *gl, size_t n, const char *id, int bug)
{
    const struct em_matrix *m = x->m;
    const char *dir = bug ? DIR_BUG : DIR_REG;
    struct buf src = { 0 }, conf = { 0 }, opts = { 0 }, as = { 0 };
    struct devs d = { .orig = "orig195" };
    const char *op = em_op_text(gl[0]->e[0].c->op);
    size_t cells = 0;

    for (size_t i = 0; i < n; i++)
        cells += gl[i]->n;
    if (bug) {
        struct buf what = { 0 };

        put(&what, "the cells refused after the fix, %zu cells in %zu data sources of %s.test/, each one cell of "
                   "an operator and operand classes", cells, n, id);
        bug_header(&src, id, gl[0]->issues, what.oom ? "" : what.s,
                   "; Correct: the compile refuses each cell (Illegal Operator for Type); the original\n"
                   "; compiles it (the declared deviations).\n");
        free(what.s);
    } else
        put(&src, "; %s - expression matrix: the refused cells of the operator %s, %zu cells in %zu data sources "
                  "of %s.test/, each one cell of an operand class; blitz2 refuses them, as 1.95 and 2.10 do\n",
            id, op, cells, n, id);
    put(&src, "; The operand classes: I a whole number, Q a Quick, F a Float, C a constant with a fraction, S a "
              "string.  The compile of each data source is judged (%s.test.toml); the case only makes the "
              "driver.\n", id);
    put(&src, "; generated by exprmatrix expect from %s (tools/exprmatrix/README.md); do not edit\n", x->desc);
    put(&src, "!TestCase{cells}\n  !Check{1,\"driver\"}\n!EndTestCase\n");
    add_file(&x->out, str_printf("%s%s.test.bas", dir, id), wrap_head(&src));
    free(src.s);
    put(&conf, "# %s.test.bas: the data sources %s.test/*.bas, each a cell the compilers refuse%s; generated by "
               "exprmatrix expect from %s (tools/exprmatrix/README.md); do not edit\n",
        id, id, bug ? " after the fix (the original compiles it: the deviations)" : "", x->desc);
    if (bug && fixed_issue(gl[0]->issues, x->now))
        put(&conf, "%s = %s\n", fixed_key(fixed_issue(gl[0]->issues, x->now)),
            fixed_issue(gl[0]->issues, x->now));
    put(&conf, "\n[data]\n");
    for (size_t i = 0; i < n; i++) {
        const struct group *g = gl[i];
        const struct ent *e = &g->e[0];
        const struct em_cell *c = e->c;
        struct buf head = { 0 };
        char name[64], query[80], err[64];
        const char *v[CF_N];
        int line = 0;
        char *text;

        /* OP-L-R, the regression tests' without the operator */
        snprintf(name, sizeof name, "%s%s.bas", bug ? g->tag : strchr(g->tag, '-') + 1, g->mode == 'c' ? "-c" : "");
        put(&head, "; %s.test/%s - expression matrix: a refused cell, %s of the %zu cells with the operator %s and ",
            id, name, c->key, g->n, em_op_text(c->op));
        operands_text(&head, c);
        put(&head, "%s\n; generated by exprmatrix expect from %s (tools/exprmatrix/README.md); do not edit\n",
            mode_text(g->mode), x->desc);
        text = source_of(m, &c, 1, &head, 0, &line);
        free(head.s);
        add_file(&x->out, str_printf("%s%s.test/%s", dir, id, name), text);
        if (g->mode == 'c')
            put(&opts, "\n[data.\"%s\"]\naction = \"basic-compile\"\nruntime-errors = \"on\"\n", name);
        else
            put(&conf, "\"%s\" = \"basic-compile\"\n", name);
        snprintf(query, sizeof query, "data.%s", name);
        snprintf(err, sizeof err, "error %d Illegal Operator for Type", line);
        data_line(&as, query, err);
        v[CF_PC] = e->pc[0] == '!' ? err : "ok";
        v[CF_OD] = e->o[0] == '!' ? err : "ok";
        v[CF_OC] = err;
        if (bug)
            deviate(&d, query, err, v, data_line);
    }
    if (!opts.oom && opts.s)
        put(&conf, "%s", opts.s);
    put(&conf, "\n[asserts]\n");
    if (!as.oom && as.s)
        put(&conf, "%s", as.s);
    if (opts.oom || as.oom)
        conf.oom = 1;
    put_devs(&conf, &d);
    add_file(&x->out, str_printf("%s%s.test.toml", dir, id), text_of(&conf));
    free(opts.s);
    free(as.s);
    devs_free(&d);
    x->files_kind[bug ? K_OPEN_REFUSED : K_REFUSED]++;
}

/* the tests of the refused cells: one per operator (regression), one per
   issue set (bug-orig) */
static void emit_refused(struct ctx *x, struct groups *gs)
{
    struct group **gl = malloc((gs->n ? gs->n : 1) * sizeof *gl);
    unsigned char *done = calloc(gs->n ? gs->n : 1, 1);

    if (!gl || !done) {
        free(gl);
        free(done);
        x->out.oom = 1;
        return;
    }
    for (size_t i = 0; i < gs->n; i++) {
        struct group *g = &gs->g[i];
        int bug = g->kind == K_OPEN_REFUSED;
        size_t n = 0;
        char id[96], iss[32];

        if (done[i] || (g->kind != K_REFUSED && !bug))
            continue;
        for (size_t j = i; j < gs->n; j++) {
            struct group *h = &gs->g[j];

            if (done[j] || h->kind != g->kind
                || (bug ? strcmp(h->issues, g->issues) : h->e[0].c->op != g->e[0].c->op))
                continue;
            gl[n++] = h;
            done[j] = 1;
        }
        snprintf(iss, sizeof iss, "%s", g->issues);
        for (char *p = iss; *p; p++)
            if (*p == '+')
                *p = '-';
        if (bug)
            snprintf(id, sizeof id, "compiler-expr-%s-refused", iss);
        else
            snprintf(id, sizeof id, "compiler-expr-refused-%s", em_op_name(g->e[0].c->op));
        emit_refused_test(x, gl, n, id, bug);
    }
    free(gl);
    free(done);
}

static void left_out(struct ctx *x, const struct em_cell *c, char mode, const char *why)
{
    put(&x->left, "%s%s%s\t%s\n", c->key, mode == 'c' ? " (checked)" : mode == 'u' ? " (unchecked)" : "", "",
        why);
    x->counts[4]++;
}

/* the rules of the named cells: those of type-system-rework (EM_RULES_TSR) */
#define NAMED_RULES EM_RULES_TSR

/* the value of cell c in mode chk by the named cells' rules (NAMED_RULES)
   against the port's rules port: where the port's value is unknown (a
   power, SPPow is not modelled) and the power has the same operands and
   the same conversion (em_value.sig), the rework's is the same unknown
   value, also where the model knows it by the rework's rules alone */
static void decided_model(const struct em_matrix *m, const struct em_cell *c, uint64_t port, int chk,
                          struct em_value *dv)
{
    struct em_value pv;

    em_model(m, c, NAMED_RULES, chk, dv);
    em_model(m, c, port, chk, &pv);
    if (dv->text[0] == '?') {
        /* not known by either: the same only with the same operands */
        if (pv.text[0] == '?' && pv.sig != dv->sig)
            snprintf(dv->text, sizeof dv->text, "?o");
        return;
    }
    if (pv.text[0] == '?' && pv.sig == dv->sig && !(dv->flags & EM_F_POWCONV))
        snprintf(dv->text, sizeof dv->text, "%s", pv.text);
}

/* the named cell c in mode chk (sort_named's results) */
static const char *pc_now(struct ctx *x, const struct em_cell *c, int chk, const char *pc, char *buf, size_t n);
enum { NM_NOT, NM_TAKEN, NM_LEFT, NM_SKIPPED };

static int sort_named(struct ctx *x, struct groups *gs, const struct em_cell *c, const struct em_row *r, int chk,
                      int dry);

/* the cell k in mode (0 unchecked or 'v', 1 checked) of the table row r */
static void sort_cell(struct ctx *x, struct groups *gs, const struct em_class *k, const struct em_row *r, int chk)
{
    const struct em_cell *c = k->cell;
    char mode = !is_index(c) ? 'v' : chk ? 'c' : 'u';
    const char *o = r->v[chk ? EM_C195_ON : EM_C195], *p = r->v[chk ? EM_CLIB_ON : EM_CLIB],
               *pc = r->v[chk ? EM_PORTCD_ON : EM_PORTCD], *e = chk ? k->exp_on : k->exp,
               *ab = chk || !r->has[EM_AB3] ? "" : r->v[EM_AB3];
    char tag[48];
    struct group *g;
    int nf, ni, late = late_issues(k->issues, x->now, &nf, &ni);
    struct em_value ov;
    char oc[EM_TEXT_MAX], pcbuf[EM_TEXT_MAX];
    const char *pcn = pc;

    /* the original compiler with the C libraries (the corpus's 2.10 with
       them, never measured): the model's value, the original's where the
       model does not know it (a Float power, the If on a Float); modlib
       of the C libraries has the floor Mod (#1197) */
    em_model(x->m, c, (EM_RULES_ORIG & ~EM_R_CDLIB) | EM_R_1197, chk, &ov);
    snprintf(oc, sizeof oc, "%s", ov.text[0] == '?' ? o : ov.text);

    if (x->fixnamed) {
        /* the rework (#1235): a named cell is a cell of its tests (sort_named,
           also where it leaves the cell out), every other cell declares the
           value of the fixed port with the CD's libraries */
        if (c->left != EM_S && c->right != EM_S && sort_named(x, gs, c, r, chk, 1) != NM_NOT)
            return;
        pcn = pc_now(x, c, chk, pc, pcbuf, sizeof pcbuf);
    }

    if (!strcmp(e, "!noncompile")) {
        /* one representative per operator and operand classes; a checked
           index cell refused unchecked too is represented by that */
        if (mode == 'c' && !strcmp(k->exp, e) && !strcmp(r->v[EM_C195], o))
            return;
        if (mode == 'u')
            mode = 'v';
        if (!strcmp(o, "!noncompile") && !strcmp(p, e)) {
            snprintf(tag, sizeof tag, "%s-%c-%c", em_op_name(c->op), kind_class(c->left),
                     c->right >= 0 ? kind_class(c->right) : 'x');
            g = group_of(gs, K_REFUSED, mode, c, tag, "");
            group_add(gs, g, c, o, e, "", pcn, "");
            x->counts[K_REFUSED]++;
        } else if ((!strcmp(p, o) && !strcmp(pc, o) && k->issues[0])
                   || (late && nf && (nf < ni || (!strcmp(p, e) && !strcmp(pc, e))))) {
            snprintf(tag, sizeof tag, "%s-%c-%c", em_op_name(c->op), kind_class(c->left),
                     c->right >= 0 ? kind_class(c->right) : 'x');
            g = group_of(gs, K_OPEN_REFUSED, mode, c, tag, k->issues);
            group_add(gs, g, c, o, e, "", pcn, "");
            x->counts[K_OPEN_REFUSED]++;
        } else
            left_out(x, c, mode, "refused after a fix, but the port differs");
        return;
    }
    if (mode == 'u' && (o[0] == '!' || e[0] == '!' || p[0] == '!' || pc[0] == '!'))
        return;                 /* outside the array: only with checking (design decision 8) */
    if (!printable(o, mode) || !printable(e, mode) || !printable(p, mode) || !printable(pc, mode)) {
        left_out(x, c, mode, "no value to compare");
        return;
    }
    if (!strcmp(o, e) && !strcmp(p, e) && !strcmp(pc, e) && strcmp(oc, e)) {
        /* only the original compiler with the C libraries differs (their
           fixes under the original's rules: 3 MOD 100000 under a Quick type
           so far is the floor Mod of the wrapped Quick, #1197): an
           agreement or baseline source has no fixed issue that could
           declare it */
        char why[160];

        snprintf(why, sizeof why, "the original compiler with the C libraries gives %s (the libraries' fixes, "
                 "#1197)", oc);
        left_out(x, c, mode, why);
    } else if (!strcmp(o, e) && !strcmp(p, e) && !strcmp(pc, e)) {
        g = group_of(gs, K_CORPUS, mode, c, k->base ? "base" : "agree", "");
        group_add(gs, g, c, o, e, ab, pcn, oc);
        x->counts[K_CORPUS]++;
    } else if (strcmp(o, e) && late && nf
               && (nf < ni || (!strcmp(p, e) && (!strcmp(pc, e) || !strcmp(pc, o)
                                                 || (issue_rules(k->issues) & EM_RULES_LIBFIX))))) {
        /* T1: an issue fixed after the matrix keeps its bug-orig test, with
           fixed-orig when every issue of it is fixed (emit_open); with an
           issue fixed in the C libraries the port with the CD's libraries
           may give a third value (that issue's original rule with the
           port's other rules) */
        snprintf(tag, sizeof tag, "open-%s", k->issues);
        g = group_of(gs, K_OPEN, mode, c, tag, k->issues);
        group_add(gs, g, c, o, e, "", pcn, "");
        x->counts[K_OPEN]++;
    } else if (strcmp(o, e) && !strcmp(p, e) && k->issues[0] && !strchr(k->issues, '+')
               && (!strcmp(pc, e) || !strcmp(pc, o))) {
        snprintf(tag, sizeof tag, "fixed-%s", k->issues);
        g = group_of(gs, K_CORPUS, mode, c, tag, k->issues);
        group_add(gs, g, c, o, e, ab, pcn, oc);
        x->counts[K_CORPUS]++;
    } else if (strcmp(o, e) && !strcmp(p, o) && !strcmp(pc, o) && k->issues[0]) {
        snprintf(tag, sizeof tag, "open-%s", k->issues);
        g = group_of(gs, K_OPEN, mode, c, tag, k->issues);
        group_add(gs, g, c, o, e, "", pcn, "");
        x->counts[K_OPEN]++;
    } else {
        char why[320];

        snprintf(why, sizeof why, "the port differs: original %s, expected %s, port %s, port with the CD's "
                 "libraries %s", o, e, p, pc);
        left_out(x, c, mode, why);
    }
}

/*
 * The named cells of type-system-rework (task 6.1) as the tests of the issue NAMED_ISSUE
 * in tests/bug-orig/compiler, in a mode: a cell whose value under the
 * rework's rules (NAMED_RULES) differs from the port's before the rework
 * (x->port).  With the port of the rework (x->fixnamed: its rules x->now
 * have EM_R_TSR) the tests have extension = NAMED_ISSUE (Q19: the rework is
 * an extension of the port, its tests extension = 1235 with 1.95's values
 * as the deviations), declare the original's value and the port's with the
 * CD's libraries, and take every named cell with a value to compare (a
 * cell the original compiles with another value is a cell with another
 * value; one it compiles with the rework's value stays a cell of a source
 * that compiles now); the named cells are in no other test (sort_cell).
 * Before the rework an open test is judged against its declared deviations
 * in every cell, the port's included, so a cell is a test cell where the
 * port with the C libraries, the port with the CD's libraries and the
 * original agree:
 *
 *   value        the port gives a value, the rework another: a source of
 *                the cells of a context, value set and mode
 *                (compiler-expr-1235-CTX-SET[-u|-c]-NN), the original's value
 *                the deviation;
 *   compiles now the port and the original refuse the cell and the rework
 *                gives a value: a source (compiler-expr-1235-CTX-SET-now
 *                [-u|-c]-NN) that compiles after the change and checks each
 *                value, now refused by both (the compile error the deviation);
 *   refused now  the port and the original compile the cell and the rework
 *                refuses it: a data source per context, operator and
 *                operand classes (compiler-expr-1235-refused), the
 *                original's compile the deviation.
 *
 * Every other named cell is left out with its reason (left-out.txt).
 */
#define NAMED_ISSUE EXTENSION_ISSUE

/* the port's value with the CD's libraries in mode chk for a test of this
   commit: the fixed port's (x->now) where the named cells are fixed and the
   model knows it, else pc (the table's: the port before the fix) */
static const char *pc_now(struct ctx *x, const struct em_cell *c, int chk, const char *pc, char *buf, size_t n)
{
    struct em_value v;

    if (!x->fixnamed)
        return pc;
    em_model(x->m, c, (x->now & ~EM_RULES_LIBFIX) | EM_R_CDLIB, chk, &v);
    if (v.text[0] == '?')
        return pc;
    snprintf(buf, n, "%s", v.text);
    return buf;
}

static int sort_named(struct ctx *x, struct groups *gs, const struct em_cell *c, const struct em_row *r, int chk,
                      int dry)
{
    char mode = !is_index(c) ? 'v' : chk ? 'c' : 'u';
    const char *o = r->v[chk ? EM_C195_ON : EM_C195], *pc = r->v[chk ? EM_PORTCD_ON : EM_PORTCD];
    struct em_value dv, pv;
    const char *e, *p;
    char tag[48], why[320], pcbuf[EM_TEXT_MAX];
    struct group *g;
    int now, refused, fix = x->fixnamed;

    decided_model(x->m, c, x->port, chk, &dv);
    em_model(x->m, c, x->port, chk, &pv);
    e = dv.text;
    p = pv.text;
    if (!strcmp(e, p))
        return NM_NOT;          /* not a named cell in this mode */
    now = !strcmp(p, "!noncompile");
    refused = !strcmp(e, "!noncompile");
    if (fix) {
        /* the fixed port: its test is judged by the port with the C
           libraries alone and declares the original's value and that of the
           fixed port with the CD's libraries; the port before the fix does
           not matter */
        pc = pc_now(x, c, chk, pc, pcbuf, sizeof pcbuf);
        if (now && strcmp(o, "!noncompile") && strcmp(o, e))
            now = 0;            /* the original compiles it with another value: a cell with another value; with
                                   the same value it stays a cell of a source that compiles now (no test of
                                   the fixed port without a deviation) */
    }
    if (!now && !refused && mode == 'u' && (o[0] == '!' || e[0] == '!' || (!fix && p[0] == '!') || pc[0] == '!'))
        return NM_SKIPPED;      /* outside the array: only with checking (design decision 8) */
    if (now) {
        if (mode == 'u' && e[0] == '!')
            return NM_SKIPPED;
        if (!printable(e, mode) || (fix && !printable(pc, mode))) {
            if (!dry) {
                snprintf(why, sizeof why, "named cell, compiles now: no value to compare (%s)", e);
                left_out(x, c, mode, why);
            }
            return NM_LEFT;
        }
        if (!fix && (strcmp(o, "!noncompile") || strcmp(pc, "!noncompile"))) {
            if (!dry) {
                snprintf(why, sizeof why, "named cell, compiles now: the port refuses it, the original gives %s "
                         "(port with the CD's libraries %s)", o, pc);
                left_out(x, c, mode, why);
                x->nm[3]++;
            }
            return NM_LEFT;
        }
        if (!dry) {
            snprintf(tag, sizeof tag, "now-%s", NAMED_ISSUE);
            g = group_of(gs, K_OPEN, mode, c, tag, NAMED_ISSUE);
            group_add(gs, g, c, o, e, "", pc, "");
            x->nm[1]++;
        }
        return NM_TAKEN;
    }
    if (refused) {
        if (o[0] == '!' || (fix ? pc[0] == '!' && strcmp(pc, "!noncompile") : pc[0] == '!' || p[0] == '!')
            || mode != 'v') {
            if (!dry) {
                snprintf(why, sizeof why, "named cell, refused now: the port gives %s, the original %s (port with "
                         "the CD's libraries %s)", p, o, pc);
                left_out(x, c, mode, why);
                x->nm[3]++;
            }
            return NM_LEFT;
        }
        if (!dry) {
            snprintf(tag, sizeof tag, "%s-%s-%c-%c", em_ctx_name(c->ctx), em_op_name(c->op), kind_class(c->left),
                     c->right >= 0 ? kind_class(c->right) : 'x');
            g = group_of(gs, K_OPEN_REFUSED, mode, c, tag, NAMED_ISSUE);
            group_add(gs, g, c, o, e, "", pc, "");
            x->nm[2]++;
        }
        return NM_TAKEN;
    }
    if (!printable(o, mode) || !printable(e, mode) || (!fix && !printable(p, mode)) || !printable(pc, mode)) {
        if (!dry) {
            left_out(x, c, mode, "named cell: no value to compare");
            x->nm[3]++;
        }
        return NM_LEFT;
    }
    if (!fix && (strcmp(o, p) || strcmp(pc, p))) {
        if (!dry) {
            snprintf(why, sizeof why, "named cell: the port gives %s, the original %s, the port with the CD's "
                     "libraries %s", p, o, pc);
            left_out(x, c, mode, why);
            x->nm[3]++;
        }
        return NM_LEFT;
    }
    if (!dry) {
        snprintf(tag, sizeof tag, "open-%s", NAMED_ISSUE);
        g = group_of(gs, K_OPEN, mode, c, tag, NAMED_ISSUE);
        /* AmiBlitz3's value (unchecked only): the AmiBlitz3 test of the
           rework's cells (emit_open, task 6.2) */
        group_add(gs, g, c, o, e, !chk && r->has[EM_AB3] ? r->v[EM_AB3] : "", pc, "");
        x->nm[0]++;
    }
    return NM_TAKEN;
}

/* an id of the BASIC test model is lower-case (the value sets are
   upper-case letters) */
static void lower(char *s)
{
    for (; *s; s++)
        if (*s >= 'A' && *s <= 'Z')
            *s = (char)(*s - 'A' + 'a');
}

/* a Quick or Float destination or parameter: the check takes the raw bits */
static int raw_bits(enum em_ctx x)
{
    return x == EM_DQ || x == EM_DF || x == EM_PQ || x == EM_PF;
}

/* a value of a cell in context x as the signed decimal Long its check
   sees: the raw bits of a Quick or Float, 1 or 0 of an If, -1 of the
   runtime error */
static void check_value(char *out, size_t n, enum em_ctx x, const char *v)
{
    if (!strcmp(v, "!runtime"))
        snprintf(out, n, "-1");
    else if (x == EM_IF)
        snprintf(out, n, "%d", !strcmp(v, "T"));
    else if (raw_bits(x))
        snprintf(out, n, "%ld", (long)(int)(unsigned)strtoul(v, NULL, 16));
    else
        snprintf(out, n, "%ld", strtol(v, NULL, 10));
}

/* the expected value of a cell as the check's constant: the raw bits as
   $BITS (as the old form printed them), else check_value */
static void check_literal(char *out, size_t n, enum em_ctx x, const char *v)
{
    if (raw_bits(x) && strcmp(v, "!runtime"))
        snprintf(out, n, "$%s", v);
    else
        check_value(out, n, x, v);
}

static void check_line(struct buf *b, const char *query, const char *value)
{
    put(b, "\"%s\" = \"== fail\"\n\"%s.actual\" = \"== %s\"\n", query, query, value);
}

static void output_line(struct buf *b, const char *query, const char *value)
{
    put(b, "%s = \"== \\\"", query);
    put_toml(b, value, 1);
    put(b, "\\\"\"\n");
}

/* the printed output of the cells, each "KEY VALUE" (which: 'e' the
   expected values, 'p' the port's with the CD's libraries, 'o' the
   original's, 'c' the original compiler's with the C libraries) */
static char *output_of(const struct ent *e, size_t n, char which)
{
    struct buf b = { 0 };

    for (size_t i = 0; i < n; i++)
        put(&b, "%s %s\n", e[i].c->key,
            which == 'e' ? e[i].e : which == 'p' ? e[i].pc : which == 'o' ? e[i].o : e[i].oc);
    return text_of(&b);
}

/*
 * A test of the BASIC test model of the cells e[0..n) of group g (an open
 * or T1 bug-orig test, corpus 0; a corpus source, corpus 1): ID.test.bas
 * with the header head and the case of the cells (em_case_text), and
 * ID.test.toml: fixed-orig for a test of fixed issues, runtime error
 * checking for the checked index cells, the output of the Print cells,
 * and the values of the configurations with original material that
 * differ from the expected ones as deviations.
 */
static void emit_model(struct ctx *x, struct group *g, const char *path, struct buf *head, struct ent *e, size_t n,
                       int corpus, const char *fixed)
{
    const struct em_matrix *m = x->m;
    const struct em_cell **cells = malloc((n ? n : 1) * sizeof *cells);
    char (*lit)[EM_TEXT_MAX] = malloc((n ? n : 1) * sizeof *lit);
    const char **lits = malloc((n ? n : 1) * sizeof *lits);
    struct buf conf = { 0 };
    struct devs d = { .orig = corpus ? "orig210" : "orig195", .has_oc = corpus };
    const char *id = strrchr(path, '/') + 1;
    char *h;

    if (!cells || !lit || !lits) {
        free(cells);
        free(lit);
        free(lits);
        x->out.oom = 1;
        return;
    }
    for (size_t i = 0; i < n; i++) {
        cells[i] = e[i].c;
        check_literal(lit[i], sizeof lit[i], g->ctx, e[i].e);
        lits[i] = lit[i];
    }
    h = wrap_head(head);
    add_file(&x->out, str_printf("%s.test.bas", path),
             h ? em_case_text(m, cells, n, h, g->ctx == EM_PRINT ? NULL : lits, g->mode == 'c') : NULL);
    free(h);
    put(&conf, "# %s.test.bas: generated by exprmatrix expect from %s (tools/exprmatrix/README.md); do not edit\n",
        id, x->desc);
    if (fixed && *fixed)
        put(&conf, "%s = %s\n", fixed_key(fixed), fixed);
    if (g->mode == 'c')
        put(&conf, "runtime-errors = \"on\"\n");
    if (g->ctx == EM_PRINT) {
        char *v[CF_N], *ex = output_of(e, n, 'e');

        v[CF_PC] = output_of(e, n, 'p');
        v[CF_OD] = output_of(e, n, 'o');
        v[CF_OC] = output_of(e, n, 'c');
        if (ex && v[CF_PC] && v[CF_OD] && v[CF_OC]) {
            put(&conf, "\n[asserts]\n");
            output_line(&conf, "output", ex);
            if (!is_now(g))
                deviate(&d, "output", ex, (const char *const *)v, output_line);
            else if (x->fixnamed) {
                /* the fixed port compiles it with the CD's libraries too;
                   the original's refusal is the compile deviation below */
                const char *w[CF_N] = { v[CF_PC], ex, ex };

                deviate(&d, "output", ex, w, output_line);
            }
        } else
            conf.oom = 1;
        free(ex);
        for (int c = 0; c < CF_N; c++)
            free(v[c]);
    } else
        for (size_t i = 0; i < n; i++) {
            char query[64], ev[24], vv[CF_N][24];
            const char *v[CF_N] = { vv[CF_PC], vv[CF_OD], vv[CF_OC] };

            snprintf(query, sizeof query, "check.cells.%s", e[i].c->key);
            check_value(ev, sizeof ev, g->ctx, e[i].e);
            check_value(vv[CF_PC], sizeof vv[CF_PC], g->ctx, e[i].pc);
            check_value(vv[CF_OD], sizeof vv[CF_OD], g->ctx, e[i].o);
            check_value(vv[CF_OC], sizeof vv[CF_OC], g->ctx, corpus ? e[i].oc : e[i].e);
            if (is_now(g) && x->fixnamed)
                v[CF_OD] = v[CF_OC] = ev;       /* as the output above */
            if (!is_now(g) || x->fixnamed)
                deviate(&d, query, ev, v, check_line);
        }
    put_devs(&conf, &d);
    if (is_now(g))
        /* the named cells that compile after the change: the compile of the
           whole source is refused by the original (and the port before the
           fix), nothing runs */
        put(&conf, "\n[deviations.\"compiler=%s\"]\ncompile = \"contains \\\"Illegal Operator for Type\\\"\"\n"
                   "\"end.case\" = \"not exists\"\n\"end.run\" = \"not exists\"\nrc = \"not exists\"\n%s",
            d.orig, g->ctx == EM_PRINT ? "output = \"not exists\"\n" : "");
    add_file(&x->out, str_printf("%s.test.toml", path), text_of(&conf));
    devs_free(&d);
    free(cells);
    free(lit);
    free(lits);
}

/* the row of docs/ab3/variant.md that records AmiBlitz3's values of the
   fixed cells of issue (the first name of its first column; the build
   checks it, design decision D6 of ab3-test-model); NULL: none */
static const char *ab3_variant(const char *issues)
{
    static const struct {
        const char *issue, *row;
    } rows[] = {
        { "1177", "compiler-quick-compare" },       /* comparisons, #1177 */
        { "1187", "compiler-float-condition" },     /* Float conditions, #1187 */
        { "234", "compiler-operand-order" },        /* NPrint vq/vl: #1216's row */
        { "1235", "tsr_matrix" },                   /* the rework's cells (task 6.2) */
        /* the cells of #199 are whole products under a Quick: blitz2-ab3
           computes them as a Long (the rework's whole class, wrapped to
           the Quick, 2026-11-29 Q12), AmiBlitz3 with its quickmult, which
           has #199: the rework's difference */
        { "199", "tsr_matrix" },
    };

    for (size_t i = 0; i < sizeof rows / sizeof *rows; i++)
        if (!strcmp(issues, rows[i].issue))
            return rows[i].row;
    return NULL;
}

/* the AmiBlitz3 test of the corpus source name (task 3.5): ID.test.bas
   with the cells AmiBlitz3 compiles, checked with the port's values with
   the CD's libraries (blitz2-ab3 links AmiBlitz3's libraries, measured
   with the same values in the cells of #199 and #234), the Print cells by
   their output; ID.test.toml: compiled with -r (runtime-errors = "off":
   runtime error checking off, as the corpus source; AB3 mode's own
   default is on) and AmiBlitz3's measured values where they differ as the
   deviations of its cells, with their variant.md row */
static void emit_ab3(struct ctx *x, struct group *g, const char *name, const struct ent *e, size_t n)
{
    const struct em_matrix *m = x->m;
    const struct em_cell **cells = malloc((n ? n : 1) * sizeof *cells);
    char (*lit)[EM_TEXT_MAX] = malloc((n ? n : 1) * sizeof *lit);
    const char **lits = malloc((n ? n : 1) * sizeof *lits);
    struct ent *kept = malloc((n ? n : 1) * sizeof *kept);
    struct buf head = { 0 }, conf = { 0 }, dev = { 0 };
    size_t k = 0, refused = 0, differ = 0, d1 = 0;
    char id[160];

    if (!cells || !lit || !lits || !kept) {
        free(cells);
        free(lit);
        free(lits);
        free(kept);
        x->out.oom = 1;
        return;
    }
    snprintf(id, sizeof id, "%s", name);
    lower(id);
    for (size_t i = 0; i < n; i++) {
        /* refused by AmiBlitz3 ("Illegal operator for this type"): left
           out of its variant, as the measurement did */
        if (e[i].a[0] == '!' || !e[i].a[0]) {
            refused++;
            continue;
        }
        if (ab3_d1(e[i].c)) {
            d1++;
            continue;
        }
        kept[k] = e[i];
        cells[k] = e[i].c;
        check_literal(lit[k], sizeof lit[k], g->ctx, e[i].pc);
        lits[k] = lit[k];
        if (strcmp(e[i].a, e[i].pc)) {
            differ++;
            if (g->ctx != EM_PRINT) {
                char query[64], av[24];

                snprintf(query, sizeof query, "check.cells.%s", e[i].c->key);
                check_value(av, sizeof av, g->ctx, e[i].a);
                check_line(&dev, query, av);
            }
        }
        k++;
    }
    if (k) {
        const char *row = differ ? ab3_variant(g->issues) : NULL;
        char *h;

        if (differ && !row) {
            put(&x->err, "%s: AmiBlitz3 differs in %zu cells of issue %s, which has no row of docs/ab3/variant.md "
                         "here (ab3_variant)\n", name, differ, g->issues[0] ? g->issues : "(none)");
            x->nerr++;
        }
        if (g->kind == K_OPEN)
            put(&head, "; %s - expression matrix, AmiBlitz3 test of the cells of type-system-rework (#1235) of "
                       DIR_BUG "%s.test.bas: %zu of its %zu cells", id, name, k, n);
        else
            put(&head, "; %s - expression matrix, AmiBlitz3 test of tests/corpus/tests-exprmatrix/%s.bas: %zu of "
                       "its %zu cells", id, name, k, n);
        if (refused)
            put(&head, ", the %zu AmiBlitz3 refuses left out", refused);
        if (d1)
            put(&head, ", %zu If on a folded Float constant left out (AmiBlitz3 tests d1, #1187)", d1);
        put(&head, "\n; the checks have the values of blitz2-ab3 -r in AB3 mode (the port's compiler with "
                   "AmiBlitz3's libraries)");
        if (differ)
            put(&head, "; AmiBlitz3's measured values of %zu cells differ, the deviations of its cells (%s.test.toml, "
                       "docs/ab3/variant.md)", differ, id);
        put(&head, "\n; generated by exprmatrix expect from %s (tools/exprmatrix/README.md); do not edit\n",
            x->desc);
        h = wrap_head(&head);
        add_file(&x->out, str_printf(DIR_AB3 "%s.test.bas", id),
                 h ? em_case_text(m, cells, k, h, g->ctx == EM_PRINT ? NULL : lits, 0) : NULL);
        free(h);
        put(&conf, "# %s.test.bas: generated by exprmatrix expect from %s (tools/exprmatrix/README.md); do not "
                   "edit\n# compiled with -r, as the corpus source\nruntime-errors = \"off\"\n", id, x->desc);
        if (g->ctx == EM_PRINT) {
            char *ex = output_of(kept, k, 'p'), *ab = NULL;
            struct buf a = { 0 };

            for (size_t i = 0; i < k; i++)
                put(&a, "%s %s\n", kept[i].c->key, kept[i].a);
            ab = text_of(&a);
            if (ex && ab) {
                put(&conf, "\n[asserts]\n");
                output_line(&conf, "output", ex);
                if (differ && row) {
                    put(&conf, "\n[deviations.\"compiler=amiblitz3\"]\nvariant = \"%s\"\n", row);
                    output_line(&conf, "output", ab);
                }
            } else
                conf.oom = 1;
            free(ex);
            free(ab);
        } else if (differ && row && !dev.oom)
            put(&conf, "\n[deviations.\"compiler=amiblitz3\"]\nvariant = \"%s\"\n%s", row, dev.s);
        if (dev.oom)
            conf.oom = 1;
        add_file(&x->out, str_printf(DIR_AB3 "%s.test.toml", id), text_of(&conf));
        x->ab3_cases++;
        x->ab3_cells += k;
        x->ab3_differ += differ;
        x->ab3_ref += differ != 0;
    }
    x->ab3_refused += refused;
    x->ab3_d1 += d1;
    free(head.s);
    free(dev.s);
    free(cells);
    free(lit);
    free(lits);
    free(kept);
}

static void emit_open(struct ctx *x, struct group *g, const char *id, struct ent *e, size_t n)
{
    const struct em_matrix *m = x->m;
    struct buf head = { 0 }, keys = { 0 }, what = { 0 };
    char *path;

    for (size_t i = 0; i < n; i++)
        put(&keys, "%s%s", i ? " " : "", e[i].c->key);
    put(&what, "%s cells, context %s, value set %s%s, %zu cells", is_now(g) ? "named" : "open", em_ctx_name(g->ctx),
        m->sets[g->set].name, mode_text(g->mode), n);
    if (is_now(g) && x->fixnamed)
        bug_header(&head, id, g->issues, what.oom ? "" : what.s,
                   "; Correct: the source compiles and each cell has the value of the rework's rules\n"
                   "; (EM_RULES_TSR, tools/lib/exprmatrix/model.c); the original refuses a cell of\n"
                   "; it (Illegal Operator for Type), so nothing runs: the declared deviations.\n");
    else if (is_now(g))
        bug_header(&head, id, g->issues, what.oom ? "" : what.s,
                   "; Correct: the source compiles and each cell has the value of the rework's rules\n"
                   "; (EM_RULES_TSR, tools/lib/exprmatrix/model.c); the port and the original refuse\n"
                   "; a cell of it (Illegal Operator for Type), so nothing runs: the declared deviations.\n");
    else if (g->issues[0] && !strcmp(g->issues, NAMED_ISSUE) && x->fixnamed)
        bug_header(&head, id, g->issues, what.oom ? "" : what.s,
                   "; Correct: the values of the rework's rules (EM_RULES_TSR, tools/lib/exprmatrix/\n"
                   "; model.c); the original's values are the declared deviations of the test.\n");
    else if (g->issues[0] && !strcmp(g->issues, NAMED_ISSUE))
        bug_header(&head, id, g->issues, what.oom ? "" : what.s,
                   "; Correct: the values of the rework's rules (EM_RULES_TSR, tools/lib/exprmatrix/\n"
                   "; model.c); the values of the port and the original, which agree, are the declared\n"
                   "; deviations of the test.\n");
    else
        bug_header(&head, id, g->issues, what.oom ? "" : what.s,
                   "; Correct: the values of the fixed rules of the matrix's model (tools/lib/exprmatrix/\n"
                   "; model.c); the original's values are the declared deviations of the test.\n");
    if (!keys.oom)
        put_wrapped(&head, "; cells: ", keys.s);
    put(&head, "; generated by exprmatrix expect from %s (tools/exprmatrix/README.md); do not edit\n", x->desc);
    path = str_printf(DIR_BUG "%s", id);
    if (path)
        emit_model(x, g, path, &head, e, n, 0, fixed_issue(g->issues, x->now));
    else
        x->out.oom = 1;
    free(path);
    free(head.s);
    free(keys.s);
    free(what.s);
    x->files_kind[K_OPEN]++;
    /* the rework's cells with another value are also AmiBlitz3 tests (task
       6.2): AB3 mode follows the rework's rules (task 4.8), AmiBlitz3 the
       original's, its values the deviations (row tsr_matrix) */
    if (x->fixnamed && !strcmp(g->issues, NAMED_ISSUE) && !is_now(g) && g->mode != 'c')
        emit_ab3(x, g, id, e, n);
}

/* a source of agreement, baseline or fixed cells: a test of the BASIC
   test model in DIR_CORPUS (its id the lower-case name), and the
   AmiBlitz3 case of the agreement and fixed sources (name) */
static void emit_corpus(struct ctx *x, struct group *g, const char *name, struct ent *e, size_t n)
{
    const struct em_matrix *m = x->m;
    struct buf head = { 0 };
    char id[160];
    char *path;
    int fixed = !strncmp(g->tag, "fixed-", 6);

    snprintf(id, sizeof id, "%s", name);
    lower(id);
    put(&head, "; %s - expression matrix: context %s, value set %s%s, %zu cells\n", id,
        em_ctx_name(g->ctx), m->sets[g->set].name, mode_text(g->mode), n);
    if (!strcmp(g->tag, "agree"))
        put(&head, "; agreement cells: the value a recorded rule or the exact result gives, which the\n"
                   "; originals and the port give\n");
    else if (!strcmp(g->tag, "base"))
        put(&head, "; baseline cells (the original's measured value): no recorded rule covers them, the\n"
                   "; value is kept as a regression check, not as a decision that it is right\n");
    else
        put(&head, "; fixed cells of #%s (%s): the checks have the port's values, the original's are the "
                   "declared deviations of the test\n",
            g->issues, bug_text(g->issues) ? bug_text(g->issues) : "?");
    put(&head, "; generated by exprmatrix expect from %s (tools/exprmatrix/README.md); do not edit\n", x->desc);
    path = str_printf(DIR_CORPUS "%s", id);
    if (path)
        emit_model(x, g, path, &head, e, n, 1, fixed ? g->issues : NULL);
    else
        x->out.oom = 1;
    free(path);
    free(head.s);
    x->files_kind[K_CORPUS]++;
    if (g->mode != 'c' && strcmp(g->tag, "base"))
        emit_ab3(x, g, name, e, n);
}

/* the source names: CTX-SET[-MODE]-TAG-NN (corpus), compiler-expr-ISSUES-CTX-SET[-MODE]-NN (open);
   the refused cells: emit_refused */
static void emit_group(struct ctx *x, struct group *g)
{
    const struct em_matrix *m = x->m;
    char iss[32], ms[4] = "";
    size_t per = m->per_source > 0 ? (size_t)m->per_source : 100;

    snprintf(iss, sizeof iss, "%s", g->issues);
    for (char *p = iss; *p; p++)
        if (*p == '+')
            *p = '-';
    if (g->mode != 'v')
        snprintf(ms, sizeof ms, "-%c", g->mode);
    if (g->kind == K_REFUSED || g->kind == K_OPEN_REFUSED)
        return;                 /* emit_refused */
    order(m, g);
    for (size_t first = 0, part = 1; first < g->n; first += per, part++) {
        size_t k = g->n - first < per ? g->n - first : per;
        char name[160];

        if (g->kind == K_CORPUS) {
            const char *t = !strncmp(g->tag, "fixed-", 6) ? "fix" : g->tag;

            snprintf(name, sizeof name, "%s-%s%s-%s%s-%02zu", em_ctx_name(g->ctx), m->sets[g->set].name, ms, t,
                     !strncmp(g->tag, "fixed-", 6) ? g->issues : "", part);
            emit_corpus(x, g, name, g->e + first, k);
        } else {
            snprintf(name, sizeof name, "compiler-expr-%s-%s-%s%s%s-%02zu", iss, em_ctx_name(g->ctx),
                     m->sets[g->set].name, is_now(g) ? "-now" : "", ms, part);
            lower(name);
            emit_open(x, g, name, g->e + first, k);
        }
    }
}

/* the value of cell c by rules (decided: by the rework's rules against the
   port's rules, decided_model) as the named-cell list shows it: an index
   cell unchecked/checked */
static void named_value(const struct em_matrix *m, const struct em_cell *c, uint64_t rules, int decided, char *out,
                        size_t n)
{
    struct em_value v, vc;

    if (decided)
        decided_model(m, c, rules, 0, &v);
    else
        em_model(m, c, rules, 0, &v);
    if (!is_index(c)) {
        snprintf(out, n, "%s", v.text);
        return;
    }
    if (decided)
        decided_model(m, c, rules, 1, &vc);
    else
        em_model(m, c, rules, 1, &vc);
    snprintf(out, n, "%s/%s", v.text, vc.text);
}

static const char *named_group(enum em_op op)
{
    switch (op) {
    case EM_ADD: case EM_SUB: case EM_MUL: case EM_DIV: return "arith";
    case EM_MOD: return "mod";
    case EM_POW: return "pow";
    case EM_AND: case EM_OR: case EM_EOR: case EM_NOT: return "bit";
    case EM_LSL: case EM_LSR: case EM_ASL: case EM_ASR: return "shift";
    case EM_NEG: return "neg";
    default: return "compare";
    }
}

/* the named cells of type-system-rework (task 6.1): every cell whose model
   value under the rework's rules (NAMED_RULES) differs from the port's
   before it (port), the only cells the rework changes */
static char *named_cells(const struct em_matrix *m, const char *desc, uint64_t port, size_t *count)
{
    struct buf b = { 0 };

    *count = 0;
    put(&b, "# the named cells of type-system-rework: the cells whose value the rework's rules\n"
        "# (EM_RULES_TSR) change against the port's before it; kind: value, compiles now, refused now\n"
        "# generated by exprmatrix expect from %s (tools/exprmatrix/README.md); do not edit\n"
        "key\tcontext\tgroup\tkind\tport\trework\n", desc);
    for (size_t i = 0; i < m->ncells; i++) {
        const struct em_cell *c = &m->cells[i];
        char a[2 * EM_TEXT_MAX + 2], d[2 * EM_TEXT_MAX + 2];

        if (c->left == EM_S || c->right == EM_S)
            continue;           /* strings: not typed by the rule */
        named_value(m, c, port, 0, a, sizeof a);
        named_value(m, c, port, 1, d, sizeof d);
        if (!strcmp(a, d))
            continue;
        put(&b, "%s\t%s\t%s\t%s\t%s\t%s\n", c->key, em_ctx_name(c->ctx), named_group(c->op),
            strstr(a, "!noncompile") ? "compiles now" : strstr(d, "!noncompile") ? "refused now" : "value", a, d);
        (*count)++;
    }
    if (b.oom) {
        free(b.s);
        return NULL;
    }
    return b.s;
}

static int by_path(const void *a, const void *b)
{
    return strcmp(((const struct em_file *)a)->path, ((const struct em_file *)b)->path);
}

int em_expect(const struct em_matrix *m, const char *desc, const struct em_table *meas, struct em_file **files,
              size_t *nfiles, char **report, char **errors)
{
    return em_expect_port(m, desc, meas, EM_RULES_PORTFIX, files, nfiles, report, errors);
}

int em_expect_port(const struct em_matrix *m, const char *desc, const struct em_table *meas, uint64_t port,
                   struct em_file **files, size_t *nfiles, char **report, char **errors)
{
    struct ctx x;
    struct em_table t = { 0 };
    struct em_class *k = NULL;
    struct groups gs = { 0 };
    const struct em_cell **idx = NULL;
    const struct em_row **mrow = NULL;
    char *cerr = NULL;
    int rc = -1;
    struct em_matrix mp = *m;
    struct em_pow *pows = NULL;

    *files = NULL;
    *nfiles = 0;
    *report = NULL;
    *errors = NULL;
    /* the measured Float powers: the model of the rework converts them
       where its conversion is not the one before the rework (Q10, way 1) */
    rc = em_pows(m, meas, &pows, &mp.npows, errors);
    if (rc)
        return rc;
    rc = -1;
    mp.pows = pows;
    m = &mp;
    memset(&x, 0, sizeof x);
    x.m = m;
    x.desc = desc;
    /* with the rules of type-system-rework the port is the rework's: the
       classes and the named cells stay those of the port before it (its
       other rules), the named cells get the values of the rework's port
       (sort_named) */
    x.now = port;
    x.fixnamed = (port & EM_R_TSR) != 0;
    if (x.fixnamed)
        port &= ~EM_R_TSR;
    x.port = port;
    *files = NULL;
    *nfiles = 0;
    *report = NULL;
    *errors = NULL;
    idx = malloc((m->ncells ? m->ncells : 1) * sizeof *idx);
    mrow = calloc(m->ncells ? m->ncells : 1, sizeof *mrow);
    t.rows = calloc(m->ncells ? m->ncells : 1, sizeof *t.rows);
    if (!idx || !mrow || !t.rows)
        goto out;
    for (size_t i = 0; i < m->ncells; i++)
        idx[i] = &m->cells[i];
    qsort(idx, m->ncells, sizeof *idx, by_key);
    for (size_t i = 0; i < meas->n; i++) {
        const struct em_cell *c = find_cell(idx, m->ncells, meas->rows[i].key);

        if (!c) {
            put(&x.err, "measured line %d: %s: not a cell of the description\n", meas->rows[i].line,
                meas->rows[i].key);
            x.nerr++;
            continue;
        }
        mrow[c - m->cells] = &meas->rows[i];
    }
    /* the table of every cell: the model's values, the measured ones where
       the model does not know them; the port is the port of this commit */
    for (size_t i = 0; i < m->ncells; i++) {
        const struct em_cell *c = &m->cells[i];
        struct em_row *r = &t.rows[t.n];
        int chk = has_checked(c);

        memset(r, 0, sizeof *r);
        if (mrow[i])
            *r = *mrow[i];
        r->key = (char *)c->key;
        for (int on = 0; on <= 1; on++) {
            struct em_value o, p, pc, pf;

            if (on && !chk) {
                r->has[EM_C210_ON] = r->has[EM_C195_ON] = r->has[EM_PORTCD_ON] = r->has[EM_CLIB_ON] = 0;
                continue;
            }
            em_model(m, c, EM_RULES_ORIG, on, &o);
            em_model(m, c, port, on, &p);
            em_model(m, c, (port & ~EM_RULES_LIBFIX) | EM_R_CDLIB, on, &pc);
            /* a power the model does not compute: with the CD's libraries
               the port calls the original's SPPow; the same operands give
               the original's value */
            if (pc.text[0] == '?' && pc.sig == o.sig) {
                const char *ov = mrow[i] ? mrow[i]->v[on ? EM_C195_ON : EM_C195] : o.text;

                if (ov[0] != '?')
                    snprintf(pc.text, sizeof pc.text, "%s", ov);
            }
            if (!mrow[i]) {
                if (o.text[0] == '?' || p.text[0] == '?' || pc.text[0] == '?') {
                    put(&x.err, "%s: the model does not know its value and the measured table has no row\n",
                        c->key);
                    x.nerr++;
                }
                snprintf(r->v[on ? EM_C210_ON : EM_C210], EM_TEXT_MAX, "%s", o.text);
                snprintf(r->v[on ? EM_C195_ON : EM_C195], EM_TEXT_MAX, "%s", o.text);
                if (!on)
                    snprintf(r->v[EM_AB3], EM_TEXT_MAX, "%s", o.text);
            }
            if (p.text[0] != '?')
                snprintf(r->v[on ? EM_CLIB_ON : EM_CLIB], EM_TEXT_MAX, "%s", p.text);
            if (pc.text[0] != '?')
                snprintf(r->v[on ? EM_PORTCD_ON : EM_PORTCD], EM_TEXT_MAX, "%s", pc.text);
            em_model(m, c, port | EM_R_CDLIB, on, &pf);
            if (mrow[i] && (p.text[0] == '?') != (pf.text[0] == '?')) {
                put(&x.err, "%s: the model knows the port's value with one library set only\n", c->key);
                x.nerr++;
            }
            if (on)
                r->has[EM_C210_ON] = r->has[EM_C195_ON] = r->has[EM_PORTCD_ON] = r->has[EM_CLIB_ON] = 1;
            else
                r->has[EM_C210] = r->has[EM_C195] = r->has[EM_PORTCD] = r->has[EM_CLIB] = r->has[EM_AB3] = 1;
        }
        t.n++;
    }
    if (x.nerr) {
        rc = 1;
        goto out;
    }
    rc = em_classes(m, &t, &k, &cerr);
    if (rc) {
        if (rc == 1)
            put(&x.err, "%s", cerr ? cerr : "");
        free(cerr);
        goto out;
    }
    rc = -1;
    for (size_t i = 0; i < t.n; i++) {
        const struct em_class *kk = &k[i];
        struct em_value ov;

        /* BUG(orig) (#1187): the original's If on a Float tests d1, and
           what d1 holds depends on the libraries (measured: the port before
           the fix gave another value with the C libraries than with the
           CD's); the original's value is no value for the comparison with
           2.10 and the C libraries (orig-clib) */
        em_model(m, kk->cell, EM_RULES_ORIG, 0, &ov);
        if ((ov.flags & EM_F_D1) && mrow[i] && strcmp(mrow[i]->v[EM_CLIB], mrow[i]->v[EM_PORTCD])) {
            left_out(&x, kk->cell, 'v', "the original's value depends on the libraries (d1, #1187)");
            continue;
        }
        if (!strcmp(kk->cls, "question")) {
            char why[64];

            snprintf(why, sizeof why, "question Q-%c (design.md, findings of task 2.4)", kk->q);
            left_out(&x, kk->cell, 'v', why);
            continue;
        }
        if (!strcmp(kk->cls, "new") || !strcmp(kk->cls, "port")) {
            left_out(&x, kk->cell, 'v', kk->cls);
            continue;
        }
        sort_cell(&x, &gs, kk, &t.rows[i], 0);
        if (has_checked(kk->cell))
            sort_cell(&x, &gs, kk, &t.rows[i], 1);
    }
    for (size_t i = 0; i < m->ncells; i++) {
        const struct em_cell *c = &m->cells[i];

        if (c->left == EM_S || c->right == EM_S)
            continue;           /* strings: not typed by the rule */
        sort_named(&x, &gs, c, &t.rows[i], 0, 0);
        if (has_checked(c))
            sort_named(&x, &gs, c, &t.rows[i], 1, 0);
    }
    if (gs.oom)
        goto out;
    for (size_t i = 0; i < gs.n; i++)
        emit_group(&x, &gs.g[i]);
    emit_refused(&x, &gs);
    /* a difference of AmiBlitz3 without its variant.md row (emit_ab3) */
    if (x.nerr) {
        rc = 1;
        goto out;
    }
    add_file(&x.out, strdup(LEFT_OUT),
             str_printf("# the cells of the matrix left out of the committed tests, with the reason\n"
                        "# generated by exprmatrix expect from %s (tools/exprmatrix/README.md); do not edit\n%s",
                        desc, x.left.s ? x.left.s : ""));
    {
        size_t nn = 0;
        char *named = named_cells(m, desc, port, &nn);

        if (!named)
            goto out;
        add_file(&x.out, strdup(NAMED), named);
        put(&x.rep, "named cells of the rework %zu\n", nn);
    }
    if (x.out.oom || x.left.oom || x.rep.oom)
        goto out;
    qsort(x.out.f, x.out.n, sizeof *x.out.f, by_path);
    put(&x.rep, "cells in corpus sources %zu (%zu sources)\n", x.counts[K_CORPUS], x.files_kind[K_CORPUS]);
    put(&x.rep, "cells in bug-orig tests %zu (%zu tests)\n", x.counts[K_OPEN], x.files_kind[K_OPEN]);
    put(&x.rep, "refused cells %zu (%zu representatives)\n", x.counts[K_REFUSED], x.files_kind[K_REFUSED]);
    put(&x.rep, "cells refused after a fix %zu (%zu representatives, bug-orig tests)\n", x.counts[K_OPEN_REFUSED],
        x.files_kind[K_OPEN_REFUSED]);
    put(&x.rep, "AmiBlitz3 tests %zu (%zu cells; left out: %zu refused by AmiBlitz3, %zu If on a folded Float "
        "constant; %zu tests with deviations of AmiBlitz3, %zu cells differ)\n", x.ab3_cases, x.ab3_cells, x.ab3_refused,
        x.ab3_d1, x.ab3_ref, x.ab3_differ);
    put(&x.rep, "named cells in tests: with another value %zu, compiling after the change %zu, refused after the "
        "change %zu; left out %zu\n", x.nm[0], x.nm[1], x.nm[2], x.nm[3]);
    put(&x.rep, "left out %zu\nfiles %zu\n", x.counts[4], x.out.n);
    if (x.rep.oom)
        goto out;
    *files = x.out.f;
    *nfiles = x.out.n;
    x.out.f = NULL;
    x.out.n = 0;
    *report = x.rep.s;
    x.rep.s = NULL;
    rc = 0;
out:
    if (rc == 1) {
        *errors = x.err.s;
        x.err.s = NULL;
    }
    for (size_t i = 0; i < gs.n; i++)
        free(gs.g[i].e);
    free(gs.g);
    free(k);
    free(idx);
    free(mrow);
    free(t.rows);
    free(pows);
    em_files_free(x.out.f, x.out.n);
    free(x.left.s);
    free(x.rep.s);
    free(x.err.s);
    return rc;
}
