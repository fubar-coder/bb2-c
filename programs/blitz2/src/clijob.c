/*
 * clijob.c - the job of a command-line run (blitz2-compiler, blitz2-ab3;
 * clirun.h): the job the command line made, and its warnings (design D4
 * of the change compiler-warnings): -w and -werr change the setting of
 * the source, every warning is printed on the console and counted in the
 * job.  Behind the extension points ext_warnsets and ext_warning of the
 * programs (compargs.c, ab3main.c); also in tedstub-ab3 (no job).
 */
#include <string.h>
#include <dos/dos.h>
#include <proto/dos.h>
#include "blitz2.h"
#include "ab3job.h"
#include "clirun.h"

struct ab3job *clijob;                  /* clirun.h */
const char *cliname;

static void say(const char *s)
{
    BPTR out = Output();

    if (out)
        Write(out, (APTR)s, (LONG)strlen(s));
}

/* n in decimal on the console */
static void saynum(ULONG n)
{
    char t[12];
    int k = 11;

    t[k] = 0;
    do
        t[--k] = (char)('0' + n % 10);
    while ((n /= 10));
    say(t + k);
}

void cli_warnsets(const struct ab3job *job, ULONG *enabled, ULONG *errors)
{
    *enabled = (*enabled & job->warn_keep) | job->warn_add;
    *errors = (*errors & job->werr_keep) | job->werr_add;
}

BOOL cli_warning(struct ab3job *job, UWORD w, const char *msg, const char *detail, WORD line,
                 BOOL error, const char *inc, ULONG incline)
{
    if (error) {
        if (job->warnerrs < 255)
            job->warnerrs++;
        return FALSE;
    }
    if (job->warnings < 255)
        job->warnings++;
    if (line >= 0 && inc) {
        say(inc);
        say(":");
        saynum(incline);
    } else {
        say(job->source);
        if (line >= 0) {
            say(":");
            saynum((ULONG)line + 1);
        }
    }
    say(": warning: ");
    say(msg);
    if (detail) {
        say(" (");
        say(detail);
        say(")");
    }
    say(" [");
    say(ab3args_warnings[w]);
    say("]\n");
    return TRUE;
}
