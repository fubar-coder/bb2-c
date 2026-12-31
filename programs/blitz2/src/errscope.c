/*
 * errscope.c - the open blocks of the source and the data the first pass of
 * a compile leaves behind for SetErr and Defer (errscope.h; changes
 * seterr-scope and scope-cleanup).
 * No asm counterpart.
 */
#include <stddef.h>
#include "errscope.h"

struct errscope errscope;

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
#endif

/* ----------------------------------------------------------- the passes */

static void clear(void)
{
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
}

void errscope_passstart(void)
{
    errscope.open = NULL;
    errscope.blocks = errscope.seterrs = errscope.defers = errscope.gotos = 0;
    errscope.statements = errscope.ended = errscope.handler = 0;
    errscope.label = errscope.begun = 0;
    errscope.labelproc = 0;
    errscope.gosubpopped = 0;
    errscope.again = 0;
#ifdef BLITZ2_SIZECHECK
    errscopecheck.sum = 0;
#endif
}

int errscope_passend(void)
{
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
#endif
        return 1;
    }
#ifdef BLITZ2_SIZECHECK
    if (errscopecheck.sum != errscopecheck.firstsum)
        errscopecheck.bad = 1;
    errscope.gotos += errscopecheck.skew;
#endif
    return !errscope.any || (errscope.blocks == errscope.firstblocks &&
                             errscope.seterrs == errscope.firstseterrs &&
                             errscope.defers == errscope.firstdefers &&
                             errscope.gotos == errscope.firstgotos);
}

/* ----------------------------------------------------------- the blocks */

/* a SetErr that counts or a Defer stands here (first pass): the open blocks
   are marked.  One that is marked has marked those around it */
static void hold(void)
{
    const struct scope *s;

    for (s = errscope.open; s && !bitget(&errscope.held, s->number); s = s->outer)
        bitset(&errscope.held, s->number);
    errscope.any = 1;
}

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
    hold();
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
    errscope.gosubpopped = 1;
    errscope.gosubin = errscope.open;
}

void errscope_jump(void)
{
    gosubend(errscope.open);
}

void errscope_open(struct scope *s, uint8_t kind)
{
    counts();
    s->outer = errscope.open;
    s->number = ++errscope.blocks;
    s->popped = 0;
    s->kind = kind;
    s->own = 0;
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
    s->number = ++errscope.blocks;
    s->own = 0;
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
    errscope.behind = errscope.label;
    errscope.begun = 1;
    errscope.filled = 0;
    errscope.gosubpopped = 0;
    errscope.handler = errscope.blocks + 1;
    if (errscope.open)
        errscope.open->own |= SCOPE_SETERR;
    errscope_event('S', errscope.seterrs, (uint16_t)errscope_counts());
}

void errscope_endseterr(void)
{
    if (!errscope.begun && !errscope.open)
        errscope.ended = errscope.statements;
    errscope.begun = 0;
    errscope.gosubpopped = 0;
    errscope.handler = 0;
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
    if (errscope.pass == ERRSCOPE_FIRST) {
        hold();
        errscope.anydefer = 1;
        if (proc ? errscope.labelproc == proc : errscope.label)
            callruns(proc);
    }
    errscope_event('D', errscope.defers, (uint16_t)errscope_tests(proc));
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
    return !errscope.open && errscope.ended && errscope.statements == errscope.ended + 1;
}

void errscope_label(uint16_t proc)
{
    const struct scope *s;

    counts();
    errscope_event('l', errscope.blocks, 0);
    errscope.gosubpopped = 0;
    errscope.ended = 0;
    if (proc)
        errscope.labelproc = proc;
    else
        errscope.label = 1;
    if (errscope.pass != ERRSCOPE_FIRST || !errscope.any)
        return;
    for (s = errscope.open; s; s = s->outer)
        if (s->kind <= SCOPE_REPEAT && bitget(&errscope.held, s->number))
            callruns(proc);
}

/* ------------------------------------------------------------- the Goto */

/* how many of the open blocks were open at the earlier place with the
   number blocks: those that had begun */
static uint16_t openthen(uint32_t blocks)
{
    const struct scope *s;
    uint16_t n = 0;

    for (s = errscope.open; s; s = s->outer)
        if (s->number <= blocks)
            n++;
    return n;
}

uint16_t errscope_goto(int defined, uint32_t blocks)
{
    const struct scope *s, *last = NULL;
    uint16_t stay, depth, d = 0;

    counts();
    errscope.gotos++;
    if (errscope.pass == ERRSCOPE_LATER && errscope.any && !errscope.gosubpopped) {
        depth = errscope_depth();
        if (defined)
            stay = openthen(blocks);
        else {
            stay = wordmap_get(&errscope.left, errscope.gotos);
            stay = stay ? stay - 1 : depth;
        }
        /* last: the outermost block left.  A For that no Pop For has
           removed counts as not left, and so do the blocks around it */
        for (s = errscope.open; s && depth > stay; s = s->outer, depth--) {
            if (s->kind == SCOPE_FOR && !s->popped)
                break;
            last = s;
        }
        d = errscope_removal(last);
    }
    errscope_event('G', errscope.gotos, d);
    return d;
}

void errscope_forward(uint32_t number, uint32_t blocks)
{
    uint16_t stay = openthen(blocks) + 1;

    errscope_event('F', number, stay - 1);
#ifdef BLITZ2_SIZECHECK
    if (errscope.pass != ERRSCOPE_FIRST) {
        uint16_t then = wordmap_get(&errscope.left, number);

        if (then && then != stay)
            errscopecheck.bad = 1;
        return;
    }
#endif
    /* the blocks it leaves have ended: without a SetErr that counts or a Defer
       so far there is none in them */
    if (errscope.any)
        wordmap_or(&errscope.left, number, stay);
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

    if (!s || errscope.pass != ERRSCOPE_LATER || !errscope.any || !bitget(&errscope.held, s->number))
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
