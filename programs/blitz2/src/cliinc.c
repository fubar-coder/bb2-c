/*
 * cliinc.c - the includes of a command-line run (blitz2-compiler;
 * clirun.h): the place of a message inside an include and the
 * includes of text.  The original keeps no line count per include
 * (blitz2.s:2044 nextline counts only the main source's lines), so its
 * messages name the line of the INCLUDE in the main source; a run counts
 * the lines readinc takes of every open include (host_incread,
 * host_incline and host_incdone, defined here) and places a message at the
 * innermost include's name and line (cli_incplace, cli_errplace).
 * readinc takes only tokenised lines; an include of text is tokenised by
 * the run first (cli_inctext, the job's tokfile).  The program's
 * host_incopen (compargs.c) takes the slot of an include (cli_incopen) and
 * decides whether it is text.  Nothing without a job: includes are read
 * as blitz2 reads them.
 */
#include <string.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include "blitz2.h"
#include "cmdline.h"
#include "clirun.h"

#define MAXINC 16                       /* open at the same time (nested) */
static struct {
    struct include *inc;                /* NULL: a free slot */
    ULONG line;                         /* its lines read so far */
    UBYTE *mem;                         /* a text include: its lines,
                                           AllocMem(len + 1) by the run */
    ULONG len, pos;
} incs[MAXINC];

/* the slot of inc (NULL: a free one); MAXINC if there is none */
static int incslot(const struct include *inc)
{
    int i;

    for (i = 0; i < MAXINC && incs[i].inc != inc; i++)
        ;
    return i;
}

/* up to 16 nested includes are counted; the messages of a deeper one are
   placed at the next outer one */
void cli_incopen(struct include *inc)
{
    int i;

    if (clijob && (i = incslot(NULL)) < MAXINC) {
        memset(&incs[i], 0, sizeof incs[i]);
        incs[i].inc = inc;
    }
}

/* the run tokenises a text include first, as TED loads a source, with the
   program's token list (job tokfile); readinc then reads those lines
   (host_incread) instead of the file.  An error stops the compile. */
void cli_inctext(struct include *inc, const char *name)
{
    static char msg[] = "Can't read include";
    ULONG len = 0;
    UBYTE *mem;
    int i;

    if (!clijob || !clijob->tokfile)
        return;
    if ((i = incslot(inc)) == MAXINC)
        err("Too many includes of text");
    if (!(mem = clijob->tokfile(name, &len)))
        err(msg);                       /* the run printed why */
    incs[i].mem = mem;
    incs[i].len = len;
    incs[i].pos = 0;
}

/* the tokenised lines of a text include, else the file (not handled) */
BOOL host_incread(struct include *inc, UBYTE *dst, LONG len, LONG *got)
{
    ULONG n;
    int i = incslot(inc);

    if (i == MAXINC || !incs[i].mem)
        return FALSE;
    n = incs[i].len - incs[i].pos;
    if (n > (ULONG)len)
        n = (ULONG)len;
    memcpy(dst, incs[i].mem + incs[i].pos, n);
    incs[i].pos += n;
    *got = (LONG)n;
    return TRUE;
}

void host_incline(struct include *inc)
{
    int i = incslot(inc);

    if (i < MAXINC)
        incs[i].line++;
}

/* its tokenised lines go */
void host_incdone(struct include *inc)
{
    int i;

    if (!inc || (i = incslot(inc)) == MAXINC)
        return;
    if (incs[i].mem)
        FreeMem(incs[i].mem, incs[i].len + 1);
    incs[i].inc = NULL;
    incs[i].mem = NULL;
}

/* the place of an error inside an include in the job, when a pass ends
   (b2host.h B2PHASE_END): at an error, also out of memory, which is no
   message, its includes are still open; at the end of a pass there are
   none.  The include's name and the line read last (the innermost include
   that has a line read); without one the place stays as the run set it. */
void cli_errplace(void)
{
    const char *name;
    ULONG line;

    if (clijob && (name = cli_incplace(&line)))
        cli_errat(name, line);
}

void cli_errat(const char *name, ULONG line)
{
    strncpy(clijob->errfile, name, CMDLINE_PATHLEN - 1);
    clijob->errfile[CMDLINE_PATHLEN - 1] = 0;
    clijob->errline = line;
}

/* the places inside includes that the compiler keeps for a message at the end
   of a pass, when the include is closed (host_place): the value is
   the index in places, from -32768 up.  The names are copies.  Without
   memory, or behind MAXPLACE of them, the message names the line of the
   INCLUDE */
#define MAXPLACE 32000
struct incname {
    struct incname *next;
    char name[];
};
static struct place {
    const struct incname *inc;
    ULONG line;
} *places;
static ULONG nplaces, placecap;
static struct incname *incnames;        /* the last one first */

static ULONG namesize(const char *name)
{
    return sizeof(struct incname) + strlen(name) + 1;
}

static const struct incname *keepname(const char *name)
{
    struct incname *n;

    for (n = incnames; n; n = n->next)
        if (!strcmp(n->name, name))
            return n;
    if ((n = AllocMem(namesize(name), MEMF_PUBLIC))) {
        strcpy(n->name, name);
        n->next = incnames;
        incnames = n;
    }
    return n;
}

WORD host_place(WORD line)
{
    const struct incname *n;
    const char *name;
    ULONG at;

    if (!clijob || !(name = cli_incplace(&at)) || !(n = keepname(name)))
        return line;
    if (nplaces && places[nplaces - 1].line == at && places[nplaces - 1].inc == n)
        return (WORD)(nplaces - 1 - 32768);
    if (nplaces == placecap) {
        ULONG cap = placecap ? placecap * 2 : 32;
        struct place *p;

        if (nplaces >= MAXPLACE || !(p = AllocMem(cap * sizeof *p, MEMF_PUBLIC)))
            return line;
        if (places) {
            memcpy(p, places, nplaces * sizeof *p);
            FreeMem(places, placecap * sizeof *p);
        }
        places = p;
        placecap = cap;
    }
    places[nplaces].inc = n;
    places[nplaces].line = at;
    return (WORD)(nplaces++ - 32768);
}

const char *cli_placed(WORD place, ULONG *line)
{
    ULONG i = (ULONG)(place + 32768L);

    if (i >= nplaces)
        return NULL;
    *line = places[i].line;
    return places[i].inc->name;
}

void cli_freeplaces(void)
{
    struct incname *n;

    if (places)
        FreeMem(places, placecap * sizeof *places);
    places = NULL;
    nplaces = placecap = 0;
    while ((n = incnames)) {
        incnames = n->next;
        FreeMem(n, namesize(n->name));
    }
}

/* the innermost include with a line read; one just opened (an error in
   opening it, or of its kind) belongs to the INCLUDE line outside */
const char *cli_incplace(ULONG *line)
{
    struct include *inc;
    int i;

    for (inc = firstinc; inc; inc = inc->next)
        if ((i = incslot(inc)) < MAXINC && incs[i].line) {
            *line = incs[i].line;
            return (const char *)inc->name;
        }
    return NULL;
}
