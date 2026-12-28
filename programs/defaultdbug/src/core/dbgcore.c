/*
 * dbgcore.c - the OS-free core of defaultdbug (dbgcore.h).  No C library
 * call: the module is linked without a C runtime.
 */
#include "dbgcore.h"

/* the umlaut codes 26-31 of the editor (TED's germs table, ted.s:6022) as
   Latin-1 */
static const unsigned char umlauts[6] = { 228, 246, 252, 196, 214, 220 };

static const char unknown[] = "?????";

const char *dbg_tokname(const struct dbg_tok *toks, unsigned num)
{
    const struct dbg_tok *t;

    for (t = toks; t; t = t->next)
        if (t->num == num)
            return t->name;
    return unknown;
}

size_t dbg_detoke(const struct dbg_tok *toks, const uint8_t *src, char *dst, size_t cap,
                  int stop, int *col)
{
    size_t n = 0;
    int i = 0;

    if (col)
        *col = -1;
    if (!cap)
        return 0;
    for (;;) {
        unsigned c = src[i];

        if (col && *col < 0 && stop >= 0 && i >= stop)
            *col = (int)n;
        if (!c)
            break;
        if (c & 0x80) {
            unsigned lo = src[i + 1];
            const char *name;

            if (!lo)
                break;                  /* a half pair: never stored */
            i += 2;
            if (c == DBG_LITHI && lo > 0x80) {
                if (n + 1 < cap)
                    dst[n++] = (char)lo;
                continue;
            }
            name = dbg_tokname(toks, ((c << 8) | lo) & 0x7fff);
            while (*name && n + 1 < cap)
                dst[n++] = *name++;
            continue;
        }
        i++;
        if (c >= 26 && c <= 31)
            c = umlauts[c - 26];
        if (n + 1 < cap)
            dst[n++] = (char)c;
    }
    dst[n] = 0;
    return n;
}

/* a equals b, letters without case (b lower case) */
static int nameis(const char *a, const char *b)
{
    for (; *a && *b; a++, b++) {
        char c = *a;

        if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
        if (c != *b)
            return 0;
    }
    return !*a && !*b;
}

void dbg_findinc(const struct dbg_tok *toks, struct dbg_inctoks *it)
{
    const struct dbg_tok *t;

    it->inc = it->xinc = 0;
    for (t = toks; t; t = t->next) {
        if (!it->inc && nameis(t->name, "include"))
            it->inc = t->num;
        if (!it->xinc && nameis(t->name, "xinclude"))
            it->xinc = t->num;
    }
}

int dbg_recoff(const struct dbg_rec *r, const struct dbg_inctoks *it)
{
    const uint8_t *s;
    int o, len, p, inc = -1;

    if (!r || !r->item)
        return DBG_OFF_NONE;
    o = (int)r->off - (int)DBG_CHARS;
    s = r->item->chars;
    for (len = 0; len < 256 && s[len]; len++)
        ;
    /* the first Include/XInclude token of the line */
    for (p = 0; p < len && inc < 0; p++) {
        if (s[p] & 0x80) {
            unsigned w = ((unsigned)(s[p] << 8) | s[p + 1]) & 0x7fff;

            if (w && (w == it->inc || w == it->xinc))
                inc = p;
            if (!s[p + 1])
                break;
            p++;
        }
    }
    if (inc >= 0 && (o < 0 || o > inc))
        return DBG_OFF_INCLUDED;
    if (o < 0 || o > len)
        return DBG_OFF_NONE;
    return o;
}

/* ------------------------------------------------------------ history */

const struct dbg_rec *dbg_hist_rec(const struct dbg_hist *h)
{
    unsigned k;

    if (!h->count || h->view >= h->count)
        return 0;
    k = (h->pos / 4 + DBG_RING - h->view) % DBG_RING;
    return h->ring[k];
}

int dbg_hist_back(struct dbg_hist *h)
{
    if (h->view + 1 >= h->count)
        return -1;
    h->view++;
    return 0;
}

int dbg_hist_fwd(struct dbg_hist *h)
{
    if (!h->view)
        return -1;
    h->view--;
    return 0;
}

/* ------------------------------------------------------------ the rows */

int dbg_hscroll(int len, int mcol, int cols)
{
    int avail = cols - (mcol >= 0 ? 1 : 0), start;

    if (avail < 1 || len <= avail || mcol < 0)
        return 0;
    start = mcol - avail / 2;
    if (start > len - avail)
        start = len - avail;
    if (start < 0)
        start = 0;
    return start;
}

/* one row: kind, the part of text (len characters, mark at mcol) that
   fits cols cells */
static void setrow(struct dbgm_row *row, int kind, const char *text, int len, int mcol, int cols)
{
    int start = dbg_hscroll(len, mcol, cols), avail = cols - (mcol >= 0 ? 1 : 0), i;

    if (cols > DBGM_COLS)
        cols = DBGM_COLS;
    if (avail > DBGM_COLS)
        avail = DBGM_COLS;
    row->kind = (unsigned char)kind;
    row->mcol = (short)(mcol >= 0 ? mcol - start : -1);
    for (i = 0; i < avail && start + i < len; i++)
        row->text[i] = text[start + i];
    row->text[i < 0 ? 0 : i] = 0;
}

static void clearrow(struct dbgm_row *row)
{
    row->kind = DBGM_EMPTY;
    row->mcol = -1;
    row->text[0] = 0;
}

static char linebuf[DBG_LINEMAX + 1];

static const char incnote[] = "  (in an included file)";

void dbg_rows(struct dbgm *m, int nrows, int cols, const struct dbg_rec *r, int kind,
              const struct dbg_tok *toks, const struct dbg_inctoks *it)
{
    const struct dbg_item *item;
    int centre, i, o, col, len;

    if (nrows > DBGM_ROWS - 1)
        nrows = DBGM_ROWS - 1;
    if (nrows < 0)
        nrows = 0;
    m->magic = DBGM_MAGIC;
    m->nrows = (unsigned short)nrows;
    m->cols = (unsigned short)cols;
    for (i = 0; i < nrows; i++)
        clearrow(&m->row[i]);
    if (!r || !r->item || !nrows)
        return;
    centre = (nrows - 1) / 2;
    o = dbg_recoff(r, it);
    item = r->item;
    len = (int)dbg_detoke(toks, item->chars, linebuf, sizeof linebuf, o, &col);
    if (o == DBG_OFF_INCLUDED) {
        /* the note must stay visible: the line cut in front of it */
        int nl = (int)sizeof incnote - 1, keep = cols - nl;

        if (keep < 0)
            keep = 0;
        if (len > keep)
            len = keep;
        for (i = 0; i < nl && len < DBG_LINEMAX; i++)
            linebuf[len++] = incnote[i];
        setrow(&m->row[centre], DBGM_INC, linebuf, len, -1, cols);
    } else
        setrow(&m->row[centre], kind, linebuf, len, col, cols);
    for (i = centre - 1, item = r->item->prev; i >= 0 && item; i--, item = item->prev) {
        len = (int)dbg_detoke(toks, item->chars, linebuf, sizeof linebuf, -1, 0);
        setrow(&m->row[i], DBGM_LINE, linebuf, len, -1, cols);
    }
    for (i = centre + 1, item = r->item->next; i < nrows && item; i++, item = item->next) {
        len = (int)dbg_detoke(toks, item->chars, linebuf, sizeof linebuf, -1, 0);
        setrow(&m->row[i], DBGM_LINE, linebuf, len, -1, cols);
    }
}

void dbg_msgrow(struct dbgm *m, int nrows, int cols, const char *text)
{
    int len = 0;

    if (nrows > DBGM_ROWS - 1)
        nrows = DBGM_ROWS - 1;
    if (nrows < 0)
        nrows = 0;
    while (text && text[len] && len < DBG_LINEMAX)
        len++;
    setrow(&m->row[nrows], text ? DBGM_MSG : DBGM_EMPTY, text ? text : "", len, -1, cols);
}

/* ------------------------------------------------------------ the size */

void dbg_drawn_reset(struct dbg_drawn *d)
{
    int i;

    for (i = 0; i < DBGM_ROWS; i++)
        d->cells[i] = 0;
}

int dbg_rowtail(struct dbg_drawn *d, int r, const struct dbgm_row *row, int *cells)
{
    int n = 0, old = d->cells[r];

    if (row->kind != DBGM_EMPTY) {
        while (row->text[n])
            n++;
        if (row->mcol >= 0)
            n++;
    }
    d->cells[r] = (short)n;
    *cells = n;
    return old > n ? old - n : 0;
}

int dbg_grow_ask(struct dbg_grow *g, int top, int h, int need, int sh, int *dmove, int *dsize)
{
    int bt, bh, want, nt;

    *dmove = *dsize = 0;
    if (g->pend && h == g->h)
        g->pend = 0;                    /* carried out */
    bt = g->pend ? g->top : top;
    bh = g->pend ? g->h : h;
    want = need < sh ? need : sh;
    if (bh >= want)
        return 0;
    nt = bt;
    if (nt + want > sh)
        nt = sh - want;
    if (nt < 0)
        nt = 0;
    *dmove = nt - bt;
    *dsize = want - bh;
    g->pend = 1;
    g->top = nt;
    g->h = want;
    return 1;
}

/* ------------------------------------------------------------ the gadgets */

const char *const dbg_glabel[DBG_NGAD] = {
    "BRK", "STP", "OVR", "SKP", "TRC", "RUN", "<<", ">>", "EXC", "EVL"
};

const char *const dbg_title[DBG_NGAD + 1] = {
    DBG_TITLE,
    DBG_TITLE " - BRK: stop the program",
    DBG_TITLE " - STP: step into the next statement",
    DBG_TITLE " - OVR: step over procedures, Gosub and loops",
    DBG_TITLE " - SKP: skip the statement",
    DBG_TITLE " - TRC: trace statement by statement",
    DBG_TITLE " - RUN: let the program run on",
    DBG_TITLE " - <<: back in the history",
    DBG_TITLE " - >>: forward in the history",
    DBG_TITLE " - EXC: execute a command",
    DBG_TITLE " - EVL: evaluate an expression",
};

int dbg_hit(const struct dbg_box *b, int n, int x, int y)
{
    int i;

    for (i = 0; i < n; i++)
        if (x >= b[i].l && x < b[i].l + b[i].w && y >= b[i].t && y < b[i].t + b[i].h)
            return i;
    return -1;
}
