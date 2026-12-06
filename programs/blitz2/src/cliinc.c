/*
 * cliinc.c - the includes of a command-line run (blitz2-compiler,
 * blitz2-ab3; clirun.h): the place of a message inside an include and the
 * includes of text.  The original keeps no line count per include
 * (blitz2.s:2044 nextline counts only the main source's lines), so its
 * messages name the line of the INCLUDE in the main source; a run counts
 * the lines readinc takes of every open include (the extension points
 * ext_readinc, ext_incline, ext_incdone, ext_errpos of ext.h, defined
 * here) and places a message at the innermost include's name and line.
 * readinc takes only tokenised lines; an include of text is tokenised by
 * the run first (cli_inctext, the job's tokfile).  The program's
 * ext_incopen (compargs.c, ab3inc.c) takes the slot of an include
 * (cli_incopen) and decides whether it is text.  Nothing without a job
 * (tedstub-ab3): includes are read as blitz2 reads them.
 */
#include <string.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include "blitz2.h"
#include "ab3job.h"
#include "clirun.h"

#define MAXINC 16                       /* open at the same time (nested) */
static struct {
    struct include *inc;                /* NULL: a free slot */
    ULONG line;                         /* its lines read so far */
    ULONG hdr;                          /* its first hdr lines are the
                                           empty lines of its embedded
                                           header (the run, AB3 mode) */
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
   (ext_readinc) instead of the file.  An error stops the compile. */
void cli_inctext(struct include *inc, const char *name)
{
    static char msg[] = "Can't read include";
    ULONG len = 0, nh = 0;
    UBYTE *mem;
    int i;

    if (!clijob || !clijob->tokfile)
        return;
    if ((i = incslot(inc)) == MAXINC)
        err("Too many includes of text");
    if (!(mem = clijob->tokfile(name, &len, &nh)))
        err(msg);                       /* the run printed why */
    incs[i].mem = mem;
    incs[i].len = len;
    incs[i].hdr = nh;
    incs[i].pos = 0;
}

BOOL cli_incheaderline(void)
{
    int i;

    if (!numincs || !firstinc || (i = incslot(firstinc)) == MAXINC)
        return FALSE;
    return incs[i].line <= incs[i].hdr;
}

/* the tokenised lines of a text include, else the file (not handled) */
BOOL ext_readinc(struct include *inc, UBYTE *dst, LONG len, LONG *got)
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

void ext_incline(struct include *inc)
{
    int i = incslot(inc);

    if (i < MAXINC)
        incs[i].line++;
}

/* its tokenised lines go */
void ext_incdone(struct include *inc)
{
    int i;

    if (!inc || (i = incslot(inc)) == MAXINC)
        return;
    if (incs[i].mem)
        FreeMem(incs[i].mem, incs[i].len + 1);
    incs[i].inc = NULL;
    incs[i].mem = NULL;
}

/* a compile error: its place for the run in the job - the first error of a
   compile only.  Inside an include: its name and the line read last (the
   innermost include that has a line read), else line 0 (the compiler's
   line of the source, the editor's line number).  Nothing without a
   job. */
void ext_errpos(void)
{
    const char *name;
    ULONG line;

    if (!clijob || clijob->errset)
        return;
    clijob->errset = 1;
    clijob->errline = 0;
    if ((name = cli_incplace(&line))) {
        strncpy(clijob->errfile, name, AB3JOB_PATHLEN - 1);
        clijob->errfile[AB3JOB_PATHLEN - 1] = 0;
        clijob->errline = line;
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
