/*
 * errscope.c - the open blocks of the source and the data the first pass of
 * a compile leaves behind for SetErr and Defer (errscope.h; changes
 * seterr-scope and scope-cleanup).
 * No asm counterpart.
 */
#include <stddef.h>
#include "errscope.h"

struct errscope errscope;

#define BODY (&errscope.body[errscope.inproc])

/* errbody.flags */
#define BODY_ENTRY  1       /* an entry was there */
#define BODY_LABEL  2       /* a label was there */
#define BODY_CALLED 4       /* an entry stands behind a label or in a loop with one */
#define BODY_GOSUB  8       /* this pass: a Gosub, On..Gosub, ?label or assembler was there */
#define BODY_POPS   16      /* a Pop Gosub was there */
#define BODY_DEAD   32      /* main program: the procedure stands directly behind a jump */
#define BODY_GIVEN  64      /* a later pass: the first one has found a BODY_GOSUB */

/* the words of a block in errplaces.nodes.  While the places are given out
   NODE_MOST and NODE_HMOST are the most that one of the blocks inside it needs
   that share theirs, NODE_LEFTS what those need that are left without their end */
enum {
    NODE_UP,                /* the block around it, 0: none */
    NODE_OWN,               /* the Defers directly in it */
    NODE_FLAGS,
    NODE_LEFTS,
    NODE_BASE,              /* its first place */
    NODE_MOST = NODE_BASE,
    NODE_HBASE,             /* the place of its handler */
    NODE_HMOST = NODE_HBASE,
    NODE_NEXT,              /* the next place for a block left without its end */
    NODE_WORDS = 8
};
/* NODE_FLAGS, and scope.flags while it is open */
#define NODE_HANDLER    1   /* it has a SetErr that counts */
#define NODE_GOSUB      2   /* a Gosub stands in it */
#define NODE_LABEL      4   /* a label stands in it; a node: it or a loop around it is a loop
                               with one */
#define NODE_LEFT       8   /* it can be left without its end */
#define NODE_BACK       16  /* a Goto leads back over an entry of it */
#define NODE_HLEFT      32  /* a block left without its end in it has a handler */
#define NODE_PROC       64  /* it stands in a procedure */

/* the words of a procedure in errplaces.procs: its places; a Gosub can run its code; its frame */
enum { PROC_PLACES, PROC_GOSUB, PROC_FRAME, PROC_WORDS = 4 };

/* the words of a region in errplaces.regions */
enum {
    REGION_DEFERS,          /* until the places are given out: the Defers outside every block */
    REGION_FIRST = REGION_DEFERS,   /* the place of the first of them */
    REGION_TOTAL,           /* the places of all that are connected */
    REGION_FLAGS,
    REGION_UP,              /* one further up it is connected with, 0: none */
    REGION_WORDS = 4
};
/* REGION_FLAGS, and errbody.regionflags in front of the line */
#define REGION_ENTRY    1   /* an entry stands outside every block */
#define REGION_SETERR   2   /* a SetErr that counts does */
#define REGION_BACK     4   /* a Goto leads back over an entry outside every block */
#define REGION_POP      8   /* a Pop Gosub stands in it */
#define REGION_LEFT     16  /* a block with an entry in it can be left without its end */
#define REGION_GOSUBS   32  /* one of them has a Gosub in it */
/* ---- given out, for all that are connected */
#define REGION_BEHIND   64  /* an entry outside every block stands in one further up */
#define REGION_WAITS    128 /* at each Return something can wait */
#define REGION_SEARCH   256 /* a Defer takes the first free place */

/* ------------------------------------------------------ words by number */

static struct wordblock *wordfind(struct wordmap *m, uint32_t index)
{
    struct wordblock **at, *b;

    for (at = &m->first; (b = *at) != NULL; at = &b->next)
        if (b->index == index) {
            *at = b->next;          /* to the front: the numbers rise */
            b->next = m->first;
            m->first = b;
            return b;
        }
    return NULL;
}

uint16_t wordmap_get(struct wordmap *m, uint32_t n)
{
    struct wordblock *b = wordfind(m, n / WORDMAP_N);

    return b ? b->w[n % WORDMAP_N] : 0;
}

void wordmap_or(struct wordmap *m, uint32_t n, uint16_t bits)
{
    struct wordblock *b = wordfind(m, n / WORDMAP_N);
    int i;

    if (!b) {
        b = errscope_getblock();
        if (!b)
            errscope_nomem();
        b->next = m->first;
        b->index = n / WORDMAP_N;
        for (i = 0; i < WORDMAP_N; i++)
            b->w[i] = 0;
        m->first = b;
    }
    b->w[n % WORDMAP_N] |= bits;
}

void wordmap_kill(struct wordmap *m)
{
    struct wordblock *b;

    while ((b = m->first) != NULL) {
        m->first = b->next;
        errscope_freeblock(b);
    }
}

/* the words of number n with size words each, a divisor of WORDMAP_N; made if
   there are none */
static uint16_t *record(struct wordmap *m, uint32_t n, unsigned size)
{
    wordmap_or(m, n * size, 0);     /* in front then */
    return m->first->w + n * size % WORDMAP_N;
}

static int bitget(struct wordmap *m, uint32_t n)
{
    return wordmap_get(m, n / 16) >> (n % 16) & 1;
}

static void bitset(struct wordmap *m, uint32_t n)
{
    wordmap_or(m, n / 16, (uint16_t)(1U << (n % 16)));
}

/* ------------------------------------------------------------ the check */

#ifdef BLITZ2_SIZECHECK
struct errscopecheck errscopecheck;

#define errscope_collected() (errscope.pass == ERRSCOPE_FIRST ? &errscope.given : &errscopecheck.given)

static void dumpplaces(char what, uint32_t number, uint16_t a, uint16_t b, uint16_t c)
{
    if (errscope_handlers() && errscopecheck.dump)
        errscopecheck.dump(what, number, a, b, c);
}

static void checksum(uint32_t v)
{
    errscopecheck.sum = ((errscopecheck.sum << 5) | (errscopecheck.sum >> 27)) + v;
}

/* what depends on the pass is not part of the sum: value but of a block,
   and the events the later passes do not have ('C') or have in a program
   that is compiled again only ('F') */
void errscope_event(char what, uint32_t number, uint16_t value)
{
    if (errscope.pass == ERRSCOPE_OFF)
        return;
    if (what != 'C' && what != 'F' && what != '.') {
        checksum((uint32_t)what << 16 | (what == 'B' ? value : 0));
        checksum(number);
        checksum((uint32_t)errscope_depth() << 16 | errscope_keep());
    }
    if (errscopecheck.dump)
        errscopecheck.dump(what, number, errscope_depth(), errscope_keep(), value);
}

/* errscope_removal of the open block of the depth d, 0: none */
static uint16_t removalat(uint16_t d)
{
    const struct scope *s;
    uint16_t n = errscope_depth();

    for (s = errscope.open; d && n > d; s = s->outer)
        n--;
    return d ? errscope_removal(s) : 0;
}

/* the sum over the places a pass has given out */
static uint32_t placesum(struct errplaces *p)
{
    uint32_t n, sum = errscopecheck.sum;

    errscopecheck.sum = 0;
    for (n = 0; n <= errscope.nodes * (uint32_t)NODE_WORDS + NODE_WORDS; n++)
        checksum(wordmap_get(&p->nodes, n));
    for (n = 0; n < (errscope.regions[0] + 1U) * REGION_WORDS; n++)
        checksum(wordmap_get(&p->regions, n));
    for (n = 0; n < (errscope.regions[1] + 1U) * REGION_WORDS; n++)
        checksum(wordmap_get(&p->regions, REGION_PROCS * REGION_WORDS + n));
    for (n = 0; n < (errscope.procs + 1U) * PROC_WORDS; n++)
        checksum(wordmap_get(&p->procs, n));
    checksum((uint32_t)p->places << 16 | p->own);
    checksum((uint32_t)p->storeplaces << 16 | p->storehandlers);
    checksum((uint32_t)p->handlers << 16 | (uint32_t)p->handler << 8 | p->gosub);
    n = errscopecheck.sum;
    errscopecheck.sum = sum;
    return n;
}
#else
#define errscope_collected() (&errscope.given)
#define dumpplaces(what, number, a, b, c) ((void)0)
#endif

/* ----------------------------------------------------------- the places */

static uint16_t *node(struct errplaces *p, uint16_t n)
{
    return record(&p->nodes, n, NODE_WORDS);
}

static uint16_t *region(struct errplaces *p, uint32_t n)
{
    return record(&p->regions, n, REGION_WORDS);
}

static uint16_t regionword(struct errplaces *p, uint32_t n, unsigned word)
{
    return wordmap_get(&p->regions, n * REGION_WORDS + word);
}

static uint16_t atleast(uint16_t a, uint16_t b)
{
    return a > b ? a : b;
}

/* the block s has an entry in it: its node in the places this pass gives out */
static void nodestart(const struct scope *s)
{
    uint16_t *n = node(errscope_collected(), s->node);

    if (!n[NODE_UP] && s->outer)
        n[NODE_UP] = s->outer->node;
    if (errscope.inproc)
        n[NODE_FLAGS] |= NODE_PROC;
}

/* an entry stands here: a Defer or the SetErr that counts */
static void entry(uint16_t defer)
{
    struct scope *s = errscope.open;
    struct errbody *b = BODY;

    if (errscope.pass == ERRSCOPE_OFF)
        return;
    errscope.clock++;
    if (s) {
        s->entered = errscope.clock;
        s->defers += defer;
        if (!defer)
            s->flags |= NODE_HANDLER;
    } else {
        b->outside = errscope.clock;
        b->defers += defer;
        b->regionflags |= defer ? REGION_ENTRY : REGION_ENTRY | REGION_SETERR;
    }
    b->flags |= b->flags & BODY_LABEL ? BODY_ENTRY | BODY_CALLED : BODY_ENTRY;
    if (errscope.pass != ERRSCOPE_FIRST) {
#ifdef BLITZ2_SIZECHECK
        for (; s; s = s->outer)
            if (s->node)
                nodestart(s);
#endif
        return;
    }
    errscope.any = 1;
    /* the blocks around it from the outside in, so a block has a greater number than
       that around it */
    while (errscope.open && !errscope.open->node) {
        for (s = errscope.open; s->outer && !s->outer->node; s = s->outer)
            ;
        if (errscope.nodes == 0xffff)
            errscope_nomem();
        s->node = ++errscope.nodes;
        wordmap_or(&errscope.held, s->number, s->node);
        nodestart(s);
    }
}

/* the block s, or its next branch, begins */
static void begins(struct scope *s)
{
    s->number = ++errscope.blocks;
    s->clock = ++errscope.clock;
    s->own = 0;
    s->entered = 0;
    s->node = s->defers = s->pending = s->flags = 0;
    if (errscope.pass != ERRSCOPE_LATER || !errscope.any)
        return;
    s->node = wordmap_get(&errscope.held, s->number);
#ifdef BLITZ2_SIZECHECK
    errscope.nodes = atleast(errscope.nodes, s->node);
#endif
}

/* the block s, or its branch, ends */
static void ends(const struct scope *s)
{
    uint16_t flags = s->flags, *n;
#ifdef BLITZ2_SIZECHECK
    struct endplaces e;

    if (errscope_endplaces(s, &e))
        dumpplaces('x', s->number, e.first, e.end, (uint16_t)((e.handler + 1) | e.between << 8));
#endif
    if (!errscope_judged())
        return;
    if (s->outer) {
        s->outer->pending += s->pending;
        s->outer->flags |= flags & (NODE_GOSUB | NODE_LABEL);
    }
    if (!s->node)
        return;
    if (s->pending)
        flags |= NODE_LEFT;
    if (s->kind > SCOPE_REPEAT)
        flags &= ~NODE_LABEL;
    BODY->regionflags |= flags & NODE_LEFT ? REGION_LEFT : flags & NODE_GOSUB ? REGION_GOSUBS : 0;
    n = node(errscope_collected(), s->node);
    n[NODE_OWN] = s->defers;
    n[NODE_FLAGS] |= flags;
}

/* the source is in a new region of the body b; of the same one if none is left */
static void regionstart(struct errbody *b)
{
    uint16_t *n = &errscope.regions[errscope.inproc];

    if (*n < REGION_MOST)
        b->region = (errscope.inproc ? REGION_PROCS : 0) + ++*n;
    b->defers = b->regionflags = 0;
}

/* the region the source is in ends: what stood in it */
static void regionend(const struct errbody *b)
{
    uint16_t *r;

    if (!errscope_judged() || !(b->defers | b->regionflags))
        return;
    if (!b->region)
        errscope_nomem();
    r = region(errscope_collected(), b->region);
    r[REGION_DEFERS] = b->defers;
    r[REGION_FLAGS] = b->regionflags;
}

/* the region the region n is connected with, the one furthest up */
static uint16_t root(struct errplaces *p, uint16_t n)
{
    uint16_t up, above;

    while ((up = regionword(p, n, REGION_UP)) != 0) {
        above = regionword(p, up, REGION_UP);
        if (above)
            region(p, n)[REGION_UP] = up = above;
        n = up;
    }
    return n;
}

static void connect(uint16_t a, uint16_t b)
{
    struct errplaces *p = errscope_collected();

    if (a == b)
        return;
    a = root(p, a);
    b = root(p, b);
    if (a < b)
        region(p, b)[REGION_UP] = a;
    else if (a != b)
        region(p, a)[REGION_UP] = b;
}

/* the places of the blocks of the body b, whose Defers outside every block have own
   places: first what each needs, from the inside out, then where it begins, from the
   outside in.  Returns N; *handlers: the same for the handlers, on entry those outside
   every block */
static uint16_t giveblocks(struct errplaces *p, const struct errbody *b, uint16_t own, uint16_t *handlers)
{
    uint16_t top[NODE_WORDS] = { 0 }, *n, *up, i, size;

    top[NODE_OWN] = own;
    for (i = errscope.nodes; i > b->firstnode; i--) {
        n = node(p, i);
        if (!b->proc && n[NODE_FLAGS] & NODE_PROC)
            continue;
        if (b->flags & BODY_POPS && n[NODE_FLAGS] & NODE_GOSUB)
            n[NODE_FLAGS] |= NODE_LEFT;
        size = n[NODE_OWN] + n[NODE_LEFTS] + n[NODE_MOST];
        up = n[NODE_UP] ? node(p, n[NODE_UP]) : top;
        if (n[NODE_FLAGS] & NODE_LEFT) {
            up[NODE_LEFTS] += size;
            if (n[NODE_FLAGS] & (NODE_HANDLER | NODE_HLEFT))
                up[NODE_FLAGS] |= NODE_HLEFT;
        } else
            up[NODE_MOST] = atleast(up[NODE_MOST], size);
        up[NODE_HMOST] = atleast(up[NODE_HMOST], n[NODE_HMOST] + (n[NODE_FLAGS] & NODE_HANDLER));
    }
    own += top[NODE_LEFTS] + top[NODE_MOST];
    top[NODE_FLAGS] = *handlers;        /* NODE_HANDLER */
    *handlers += top[NODE_HMOST];
    top[NODE_BASE] = top[NODE_HBASE] = 0;
    top[NODE_NEXT] = top[NODE_OWN];
    for (i = b->firstnode; i++ < errscope.nodes; ) {
        n = node(p, i);
        if (!b->proc && n[NODE_FLAGS] & NODE_PROC)
            continue;
        size = n[NODE_OWN] + n[NODE_LEFTS] + n[NODE_MOST];
        up = n[NODE_UP] ? node(p, n[NODE_UP]) : top;
        if (n[NODE_FLAGS] & NODE_LEFT) {
            n[NODE_BASE] = up[NODE_NEXT];
            up[NODE_NEXT] += size;
        } else
            n[NODE_BASE] = up[NODE_BASE] + up[NODE_OWN] + up[NODE_LEFTS];
        n[NODE_NEXT] = n[NODE_BASE] + n[NODE_OWN];
        n[NODE_HBASE] = up[NODE_HBASE] + (up[NODE_FLAGS] & NODE_HANDLER);
        n[NODE_FLAGS] |= up[NODE_FLAGS] & NODE_LABEL;
    }
    return own;
}

/* the body b ends: its places are given out */
static void give(struct errbody *b)
{
    struct errplaces *p = errscope_collected();
    uint16_t pops = b->flags & BODY_POPS ? b->firstregion : 0;
    uint16_t *r, *all, c, flags, own = 0, places, handlers = 0;
    uint32_t n;

    if (!(b->flags & BODY_ENTRY))
        return;                 /* nothing waits in it */
    regionend(b);
    /* the Defers outside every block: one place behind the other in the order of the
       source for all regions that are connected, with a Pop Gosub for all of the body */
    for (n = b->firstregion; n <= b->region; n++) {
        c = root(p, n);
        r = region(p, n);
        flags = r[REGION_FLAGS];
        if (flags & REGION_SETERR)
            handlers = 1;
        if (c != n) {
            all = region(p, c);
            if (all[REGION_FLAGS] & REGION_ENTRY)
                r[REGION_FLAGS] |= REGION_BEHIND;
            all[REGION_FLAGS] |= flags;
        }
        all = region(p, pops ? pops : c);
        places = all[REGION_TOTAL];
        all[REGION_TOTAL] += r[REGION_DEFERS];
        own = atleast(own, all[REGION_TOTAL]);
        r[REGION_FIRST] = places;
    }
    for (n = b->firstregion; n <= b->region; n++) {
        c = root(p, n);
        flags = regionword(p, c, REGION_FLAGS);
        places = regionword(p, pops ? pops : c, REGION_TOTAL);
        r = region(p, n);
        r[REGION_TOTAL] = places;
        if (flags & (REGION_BACK | REGION_POP | REGION_LEFT) ||
            (b->flags & BODY_POPS && flags & REGION_GOSUBS))
            r[REGION_FLAGS] |= REGION_WAITS;
        if (b->flags & BODY_POPS || flags & (REGION_BACK | REGION_SETERR))
            r[REGION_FLAGS] |= REGION_SEARCH;
    }
    if (handlers)
        p->handler = 1;
    places = giveblocks(p, b, own, &handlers);
    if (b->proc) {
        r = record(&p->procs, b->proc, PROC_WORDS);
        r[PROC_PLACES] = places;
        r[PROC_GOSUB] = (b->flags & BODY_GOSUB) != 0;
        r[PROC_FRAME] = b->frame;
    } else {
        p->places = places;
        p->own = own;
        p->handlers = handlers;
        p->gosub = (b->flags & BODY_GOSUB) != 0;
    }
    if (b->flags & BODY_GOSUB && b->flags & BODY_CALLED) {
        p->storeplaces = atleast(p->storeplaces, places);
        p->storehandlers = atleast(p->storehandlers, handlers);
    }
}

static void bodystart(struct errbody *b, uint16_t proc)
{
    b->region = 0;
    regionstart(b);
    b->firstregion = b->region;
    b->jumped = b->outside = 0;
    b->proc = proc;
    b->firstnode = errscope.nodes;
    b->frame = 0;
    b->nested = b->flags = 0;
    if (errscope_handlers() &&
        (proc ? wordmap_get(&errscope.given.procs, proc * (uint32_t)PROC_WORDS + PROC_GOSUB) : errscope.given.gosub))
        b->flags = BODY_GIVEN;
}

/* the statement here stands directly behind an unconditional jump outside every
   block */
static int behindjump(const struct errbody *b)
{
    return b->jumped && errscope.statements == b->jumped + 1;
}

void errscope_proc(uint16_t proc)
{
    if (behindjump(BODY))
        BODY->flags |= BODY_DEAD;
    errscope.inproc = 1;
#ifdef BLITZ2_SIZECHECK
    errscope.procs = proc;
#endif
    bodystart(BODY, proc);
    dumpplaces('n', proc, errscope_places(proc), 0, 0);
}

void errscope_setframe(uint16_t bytes)
{
    BODY->frame = bytes;
}

/* the text of the main program goes on as if the procedure were not there */
void errscope_endproc(void)
{
    if (!errscope.inproc)
        return;
    if (errscope_judged())
        give(BODY);
    errscope.inproc = 0;
    if (BODY->flags & BODY_DEAD) {
        BODY->flags &= ~BODY_DEAD;
        BODY->jumped = errscope.statements;
    }
}

void errscope_setint(void)
{
    BODY->nested++;
}

void errscope_endsetint(void)
{
    BODY->nested--;
}

void errscope_callable(void)
{
    BODY->flags |= BODY_GOSUB;
}

void errscope_gosub(void)
{
    errscope_callable();
    if (errscope.open)
        errscope.open->flags |= NODE_GOSUB;
}

/* ----------------------------------------------------------- the passes */

static void clearplaces(struct errplaces *p)
{
    wordmap_kill(&p->nodes);
    wordmap_kill(&p->regions);
    wordmap_kill(&p->procs);
    p->places = p->own = p->handlers = p->storeplaces = p->storehandlers = 0;
    p->handler = p->gosub = 0;
}

static void clear(void)
{
    clearplaces(&errscope.given);
#ifdef BLITZ2_SIZECHECK
    clearplaces(&errscopecheck.given);
#endif
    wordmap_kill(&errscope.held);
    wordmap_kill(&errscope.counted);
    wordmap_kill(&errscope.left);
    wordmap_kill(&errscope.proctests);
    errscope.any = errscope.anydefer = errscope.tests = errscope.again = 0;
}

void errscope_start(void)
{
    clear();
    errscope.pass = ERRSCOPE_FIRST;
#ifdef BLITZ2_SIZECHECK
    errscopecheck.bad = 0;
#endif
}

void errscope_stop(void)
{
    clear();
    errscope.pass = ERRSCOPE_OFF;
    errscope.handler = errscope.ended = 0;
    errscope.inproc = 0;
}

void errscope_passstart(void)
{
    errscope.open = NULL;
    errscope.blocks = errscope.seterrs = errscope.defers = errscope.gotos = 0;
    errscope.statements = errscope.ended = errscope.handler = 0;
    errscope.begun = 0;
    errscope.clock = 0;
    errscope.regions[0] = errscope.regions[1] = 0;
    errscope.nodes = 0;
    errscope.inproc = 0;
    bodystart(BODY, 0);
    errscope.gosubpopped = 0;
    errscope.again = 0;
#ifdef BLITZ2_SIZECHECK
    errscopecheck.sum = 0;
    errscope.procs = 0;
    clearplaces(&errscopecheck.given);
#endif
}

int errscope_passend(void)
{
#ifdef BLITZ2_SIZECHECK
    if (errscopecheck.placeskew && errscope.pass == ERRSCOPE_LATER)
        errscope_gosub();
#endif
    if (errscope_judged())
        give(BODY);
    dumpplaces('m', 0, errscope.given.places, errscope.given.handlers, 0);
    dumpplaces('s', 0, errscope.given.storeplaces, errscope.given.storehandlers, 0);
    errscope_event('.', (uint32_t)errscope.anydefer << 2 | (uint32_t)errscope.any << 1 | errscope.tests, 0);
    if (errscope.pass == ERRSCOPE_FIRST) {
        errscope.firstblocks = errscope.blocks;
        errscope.firstseterrs = errscope.seterrs;
        errscope.firstdefers = errscope.defers;
        errscope.firstgotos = errscope.gotos;
        errscope.again = errscope.any;
        errscope.pass = ERRSCOPE_LATER;
#ifdef BLITZ2_SIZECHECK
        errscopecheck.firstsum = errscopecheck.sum;
        errscopecheck.places = placesum(&errscope.given);
#endif
        return 1;
    }
#ifdef BLITZ2_SIZECHECK
    if (errscopecheck.sum != errscopecheck.firstsum || placesum(&errscopecheck.given) != errscopecheck.places)
        errscopecheck.bad = 1;
    errscope.gotos += errscopecheck.skew;
#endif
    return !errscope.any || (errscope.blocks == errscope.firstblocks &&
                             errscope.seterrs == errscope.firstseterrs &&
                             errscope.defers == errscope.firstdefers &&
                             errscope.gotos == errscope.firstgotos);
}

/* ----------------------------------------------------------- the blocks */

/* the SetErr just begun counts: a statement was in it that was not its End
   SetErr.  The open blocks still are those of the SetErr: the callers come
   here before they begin or end one */
static void counts(void)
{
    if (!errscope.begun || !errscope.filled)
        return;
    errscope.begun = 0;
    if (errscope.pass != ERRSCOPE_FIRST)
        return;
    bitset(&errscope.counted, errscope.seterrs);
    entry(0);
    errscope.tests |= errscope.behind;
    errscope_event('C', errscope.seterrs, 0);
}

/* the block s, NULL: the code outside every block, ends or is left: what a
   Pop Gosub in it said ends too */
static void gosubend(const struct scope *s)
{
    if (errscope.gosubin == s)
        errscope.gosubpopped = 0;
}

void errscope_popgosub(void)
{
    dumpplaces('r', 0, (uint16_t)errscope_waits(), 0, 0);
    errscope.gosubpopped = 1;
    errscope.gosubin = errscope.open;
    if (errscope.pass == ERRSCOPE_OFF)
        return;
    BODY->flags |= BODY_POPS;
    BODY->regionflags |= REGION_POP;
}

void errscope_jump(void)
{
    gosubend(errscope.open);
    if (!errscope.open && !BODY->nested)
        BODY->jumped = errscope.statements;
}

void errscope_open(struct scope *s, uint8_t kind)
{
    counts();
    s->outer = errscope.open;
    s->popped = 0;
    s->kind = kind;
    begins(s);
    errscope.open = s;
    errscope_event('B', s->number, kind);
}

/* the block s ends here: not in a handler it began in front of */
static void crossing(const struct scope *s)
{
    if (s->number < errscope.handler)
        errscope_crossed();
}

void errscope_branch(struct scope *s)
{
    crossing(s);
    counts();
    errscope_event('b', s->number, errscope_removal(s));
    gosubend(s);
    ends(s);
    begins(s);
}

/* the innermost block as a rule; "For : If : Next : End If" is accepted, as
   the original does */
void errscope_close(struct scope *s)
{
    struct scope **at;

    crossing(s);
    counts();
    errscope_event('e', s->number, errscope_removal(s));
    gosubend(s);
    ends(s);
    for (at = &errscope.open; *at; at = &(*at)->outer)
        if (*at == s) {
            *at = s->outer;
            return;
        }
}

void errscope_statement(void)
{
    counts();
    errscope.filled = 1;
    errscope.statements++;
}

void errscope_seterr(void)
{
    errscope.seterrs++;
    errscope.behind = (BODY->flags & BODY_LABEL) != 0;
    errscope.begun = 1;
    errscope.filled = 0;
    errscope.gosubpopped = 0;
    errscope.handler = errscope.blocks + 1;
    if (errscope.open)
        errscope.open->own |= SCOPE_SETERR;
    BODY->nested++;
    errscope_event('S', errscope.seterrs, (uint16_t)errscope_counts());
    if (errscope_counts()) {
        entry(0);
#ifdef BLITZ2_SIZECHECK
        {
            uint16_t behind, place = errscope_handlerplace(&behind);

            dumpplaces('h', errscope.seterrs, place, behind, (uint16_t)errscope_bygosub());
        }
#endif
    }
}

void errscope_endseterr(void)
{
    if (!errscope.begun && !errscope.open)
        errscope.ended = errscope.statements;
    errscope.begun = 0;
    errscope.gosubpopped = 0;
    errscope.handler = 0;
    BODY->nested--;
}

/* a call in the procedure proc, 0: in the main program, can run the SetErr or
   Defer that is judged (first pass) */
static void callruns(uint16_t proc)
{
    if (proc)
        bitset(&errscope.proctests, proc);
    else
        errscope.tests = 1;
}

/* its own statement has been met (errscope_statement), so a SetErr around it
   counts already */
void errscope_defer(uint16_t proc)
{
    errscope.defers++;
    errscope.gosubpopped = 0;
    if (errscope.open)
        errscope.open->own |= SCOPE_DEFER;
    entry(1);
    if (errscope.pass == ERRSCOPE_FIRST) {
        errscope.anydefer = 1;
        if (BODY->flags & BODY_LABEL)
            callruns(proc);
    }
    errscope_event('D', errscope.defers, (uint16_t)errscope_tests(proc));
#ifdef BLITZ2_SIZECHECK
    if (errscope_handlers()) {
        struct deferplace p;

        errscope_deferplace(&p);
        dumpplaces('d', errscope.defers, p.place, p.end, (uint16_t)(p.search | errscope_bygosub() << 1));
    }
#endif
}

int errscope_open_inside(void)
{
    const struct scope *s;

    for (s = errscope.open; s; s = s->outer)
        if (s->number >= errscope.handler)
            return 1;
    return 0;
}

int errscope_clrerr(void)
{
    return errscope.pass != ERRSCOPE_OFF && errscope.open && !(errscope.open->own & SCOPE_SETERR);
}

int errscope_returns(void)
{
    dumpplaces('r', 0, (uint16_t)errscope_waits(), 0, 0);
    return !errscope.open && errscope.ended && errscope.statements == errscope.ended + 1;
}

void errscope_label(struct spot *l)
{
    const struct scope *s;
    struct errbody *b = BODY;

    counts();
    errscope_event('l', errscope.blocks, 0);
    errscope.gosubpopped = 0;
    errscope.ended = 0;
    if (errscope.pass == ERRSCOPE_OFF)
        return;
    if (!errscope.open && behindjump(b) && errscope.regions[errscope.inproc] < REGION_MOST) {
        regionend(b);
        regionstart(b);
    }
    l->clock = errscope.clock;
    l->region = b->region;
    b->flags |= BODY_LABEL;
    if (errscope.open)
        errscope.open->flags |= NODE_LABEL;
    for (s = errscope.open; s; s = s->outer)
        if (s->kind <= SCOPE_REPEAT && s->node) {
            b->flags |= BODY_CALLED;
            if (errscope.pass == ERRSCOPE_FIRST)
                callruns(b->proc);
        }
}

/* ------------------------------------------------------------- the Goto */

/* how many of the open blocks were open at the earlier place with the
   errscope.clock clock: those that had begun */
static uint16_t openthen(uint32_t clock)
{
    const struct scope *s;
    uint16_t n = 0;

    for (s = errscope.open; s; s = s->outer)
        if (s->clock <= clock)
            n++;
    return n;
}

/* a Goto or On..Goto here to label, NULL: further down.  from: the innermost block of an
   On..Goto, which it leaves without its end, if it leaves it, and with it those around it that
   it leaves; NULL: a Goto, which leaves none so */
static void jump(struct spot *label, struct scope *from, struct errjump *g)
{
    struct errbody *b = BODY;
    struct scope *s;
    int left = 0;

    g->number = 0;
    g->leaves = from ? from->clock : 0;
    g->clock = errscope.clock;
    g->from = 0;
    if (!errscope_judged())
        return;
    g->from = b->region;
    if (!label) {
        if (from)
            from->pending++;
        return;
    }
    connect(b->region, label->region);
    for (s = errscope.open; s && s->clock > label->clock; s = s->outer) {
        left |= s == from;
        if (left)
            s->flags |= NODE_LEFT;
    }
    /* over an entry of the innermost block around both */
    if (s) {
        if (s->entered > label->clock)
            s->flags |= NODE_BACK;
    } else if (b->outside > label->clock)
        b->regionflags |= REGION_BACK;
}

uint16_t errscope_goto(struct spot *label, struct errjump *g, uint8_t *left)
{
    const struct scope *s, *loop = NULL;
    uint16_t stay, depth, d = 0;

    counts();
    *left = 0;
    errscope.gotos++;
    for (s = errscope.open; s && !loop; s = s->outer)
        if (s->kind == SCOPE_FOR && !s->popped)
            loop = s;
    if (errscope.gosubpopped) {
        /* the call has ended, and so has all that waited in it */
        jump(NULL, NULL, g);
        if (label && g->from)
            connect(g->from, label->region);
    } else {
        jump(label, NULL, g);
        if (loop && !label)
            g->leaves = loop->clock;
        *left = loop && label && loop->clock > label->clock;
    }
    if (errscope.open)
        g->number = errscope.gotos;
    if (errscope.pass == ERRSCOPE_LATER && errscope.any && !errscope.gosubpopped) {
        depth = errscope_depth();
        if (label)
            stay = openthen(label->clock);
        else {
            stay = wordmap_get(&errscope.left, errscope.gotos);
            stay = stay ? stay - 1 : depth;
        }
        if (depth > stay)
            d = stay + 1;
    }
    errscope_event('G', errscope.gotos, removalat(d));
    return d;
}

void errscope_ongoto(struct spot *label, struct errjump *g)
{
    counts();
    jump(label, errscope.open, g);
}

int errscope_forward(const struct errjump *g, struct spot *label)
{
    uint16_t stay = openthen(g->clock) + 1;
    struct scope *s;
    int left = 0;

    if (g->leaves) {
        for (s = errscope.open; s && s->clock > g->leaves; s = s->outer)
            ;
        if (g->number)          /* a Goto */
            left = !s || s->clock != g->leaves;
        else if (s && errscope_judged())
            s->pending--;       /* what it leaves has ended; of the others the innermost one has
                                   the jump among its pending ones (ends) */
    }
    if (errscope_judged() && g->from)
        connect(g->from, label->region);
    if (!g->number)
        return left;
    errscope_event('F', g->number, stay - 1);
#ifdef BLITZ2_SIZECHECK
    if (errscope.pass != ERRSCOPE_FIRST) {
        uint16_t then = wordmap_get(&errscope.left, g->number);

        if (then && then != stay)
            errscopecheck.bad = 1;
        return left;
    }
#endif
    /* the other blocks it leaves have ended: without a SetErr that counts or a Defer
       so far there is none in them */
    if (errscope.any || left)
        wordmap_or(&errscope.left, g->number, stay);
    return left;
}

/* -------------------------------------------------------- the questions */

uint16_t errscope_depth(void)
{
    const struct scope *s;
    uint16_t n = 0;

    if (errscope.pass != ERRSCOPE_OFF)
        for (s = errscope.open; s; s = s->outer)
            n++;
    return n;
}

uint16_t errscope_keep(void)
{
    const struct scope *s;
    uint16_t n = 0;

    if (errscope.pass != ERRSCOPE_OFF)
        for (s = errscope.open; s; s = s->outer)
            if (!s->popped)
                n += errscope_bytes(s);
    return n;
}

uint16_t errscope_removal(const struct scope *s)
{
    uint16_t n = 0;

    if (!s || errscope.pass != ERRSCOPE_LATER || !s->node)
        return 0;
    for (; s; s = s->outer)
        n++;
    return n;
}

int errscope_own(const struct scope *s)
{
    return s->own != 0;
}

uint16_t errscope_popremoval(const struct scope *s)
{
    return errscope.gosubpopped && !errscope_bytes(s) ? 0 : errscope_removal(s);
}

int errscope_expects(uint16_t d)
{
    const struct scope *s;
    uint16_t n = errscope_depth();

    if (!d)
        return 1;
    for (s = errscope.open; s && n >= d; s = s->outer, n--)
        if (s->own && !s->popped)
            return 1;
    return 0;
}

int errscope_tests(uint16_t proc)
{
    return errscope_handlers() && (proc ? bitget(&errscope.proctests, proc) : errscope.tests);
}

int errscope_counts(void)
{
    return errscope.pass == ERRSCOPE_LATER && errscope.any && bitget(&errscope.counted, errscope.seterrs);
}

void errscope_deferplace(struct deferplace *p)
{
    const struct scope *s = errscope.open;
    const uint16_t *n;

    if (s) {
        n = node(&errscope.given, s->node);
        p->first = n[NODE_BASE];
        p->end = n[NODE_BASE] + n[NODE_OWN];
        p->place = p->first + s->defers - 1;
        p->search = (n[NODE_FLAGS] & (NODE_HANDLER | NODE_LEFT | NODE_BACK)) != 0;
    } else {
        n = region(&errscope.given, BODY->region);
        p->first = 0;
        p->end = n[REGION_TOTAL];
        p->place = n[REGION_FIRST] + BODY->defers - 1;
        p->search = (n[REGION_FLAGS] & REGION_SEARCH) != 0;
    }
}

int errscope_endplaces(const struct scope *s, struct endplaces *p)
{
    const uint16_t *n;

    if (!errscope_handlers() || !s->node)
        return 0;
    n = node(&errscope.given, s->node);
    p->first = n[NODE_BASE];
    p->end = n[NODE_BASE] + n[NODE_OWN] + n[NODE_LEFTS];
    p->handler = n[NODE_FLAGS] & (NODE_HANDLER | NODE_HLEFT) ? n[NODE_HBASE] : ERRSCOPE_NONE;
    p->between = n[NODE_FLAGS] & NODE_HLEFT || (n[NODE_FLAGS] & NODE_HANDLER && n[NODE_LEFTS]);
    return p->first != p->end || p->handler != ERRSCOPE_NONE;
}

uint16_t errscope_handlerplace(uint16_t *behind)
{
    const struct scope *s = errscope.open;
    const uint16_t *n;

    if (!errscope_handlers() || (s ? !s->node : errscope.inproc))
        return ERRSCOPE_NONE;
    if (!s) {
        if (behind)
            *behind = errscope.given.own;
        return errscope.given.handler ? 0 : ERRSCOPE_NONE;
    }
    n = node(&errscope.given, s->node);
    if (behind)
        *behind = n[NODE_BASE] + n[NODE_OWN];
    return n[NODE_FLAGS] & NODE_HANDLER ? n[NODE_HBASE] : ERRSCOPE_NONE;
}

int errscope_bygosub(void)
{
    const struct errbody *b = BODY;
    const struct scope *s = errscope.open;

    while (s && !s->node)           /* a block without an entry, in that of the entry */
        s = s->outer;
    return b->flags & BODY_GIVEN &&
           (b->flags & BODY_LABEL || (s && node(&errscope.given, s->node)[NODE_FLAGS] & NODE_LABEL));
}

int errscope_waits(void)
{
    const struct scope *s;

    if (!errscope_handlers())
        return 0;
    for (s = errscope.open; s; s = s->outer)
        if (s->entered || (s->node && node(&errscope.given, s->node)[NODE_FLAGS] & NODE_BACK))
            return 1;
    return BODY->regionflags & REGION_ENTRY ||
           regionword(&errscope.given, BODY->region, REGION_FLAGS) & (REGION_BEHIND | REGION_WAITS);
}

uint16_t errscope_places(uint16_t proc)
{
    return proc ? wordmap_get(&errscope.given.procs, proc * (uint32_t)PROC_WORDS + PROC_PLACES)
                : errscope.given.places;
}

uint16_t errscope_frame(uint16_t proc)
{
    return wordmap_get(&errscope.given.procs, proc * (uint32_t)PROC_WORDS + PROC_FRAME);
}
