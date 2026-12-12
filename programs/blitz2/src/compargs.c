/*
 * compargs.c - the command line of blitz2-compiler (cli_args of clirun.h;
 * spec compiler/command-line-compiler, design D8 and Q4 (a) of the change
 * compiler-static-library): the options of blitz2-ab3 without -mode,
 * parsed with shared/ab3job; the source is compiled in Blitz Basic 2
 * mode.  A message inside an include is placed at the include's name
 * and line, and an include of text is tokenised first (cliinc.c, an
 * extension: the original names the INCLUDE line and refuses text).
 *
 *   blitz2-compiler -s SOURCE -e EXE [-r] [-w LIST] [-werr LIST]
 */
#include <string.h>
#include <dos/dos.h>
#include <proto/dos.h>
#include "blitz2.h"
#include "ab3job.h"
#include "xtra.h"
#include "clirun.h"

/* the job of the run */
static struct ab3job job;
/* only CREATE EXECUTABLE: blitz2:defaultdbug is never loaded */
const BOOL cli_debugger = FALSE;

static void say(const char *s)
{
    BPTR out = Output();

    if (out)
        Write(out, (APTR)s, (LONG)strlen(s));
}

static void sayline(const char *a, const char *b)
{
    say("blitz2-compiler: ");
    say(a);
    if (b)
        say(b);
    say("\n");
}

/* the command line, before anything is loaded: every problem is printed
   with the usage and ends the run with 20; -h prints the usage, 0 */
int cli_args(int argc, char **argv)
{
    char msg[AB3JOB_PATHLEN + 64];
    BPTR fh;
    int r;

    cliname = "blitz2-compiler";
    if (!argc)                          /* from the Workbench: no options */
        return AB3JOB_RC_FAIL;
    r = ab3args_parse_bb2(argc, argv, &job, msg, sizeof msg);
    switch (r) {
    case AB3ARGS_HELP:
        say(ab3args_usage_bb2);
        return AB3JOB_RC_OK;
    case AB3ARGS_EDITOR:
        sayline("no source given (-s)", NULL);
        say(ab3args_usage_bb2);
        return AB3JOB_RC_FAIL;
    case AB3ARGS_UNSUPPORTED:
    case AB3ARGS_FAIL:
        sayline(msg, NULL);
        say(ab3args_usage_bb2);
        return AB3JOB_RC_FAIL;
    }
    if (!(fh = Open((CONST_STRPTR)job.source, MODE_OLDFILE))) {
        sayline("cannot read the source ", job.source);
        say(ab3args_usage_bb2);
        return AB3JOB_RC_FAIL;
    }
    Close(fh);
    job.mode = XTRA_MODE_BB2;
    clijob = &job;
    return -1;
}

/* -w and -werr change the setting of the source (design D4 of the change
   compiler-warnings) */
void ext_warnsets(ULONG *enabled, ULONG *errors)
{
    cli_warnsets(&job, enabled, errors);
}

/* every warning on the console (clijob.c): the line of the source, the
   place as the run gives an error's (inside an include its name and
   line); a warning that is an error is printed by the run as the error
   that follows */
BOOL ext_warning(UWORD w, const char *msg, const char *detail, WORD line, BOOL error)
{
    const char *inc = NULL;
    ULONG incline = 0;

    if (!error && line >= 0)
        inc = cli_incplace(&incline);
    return cli_warning(&job, w, msg, detail, line, error, inc, incline);
}

/* an include: its lines are counted (cliinc.c); of text or tokenised by
   its contents (xtra_detect of its first INCLEN bytes, as a source):
   only TED's tokenised form and BB22's are read as they are, any other
   file is tokenised first.  The file position is the start again. */
void ext_incopen(struct include *inc)
{
    LONG got;
    int type;

    cli_incopen(inc);
    got = Read(inc->fh, inc->buf, INCLEN);
    if (got < 0)
        readerr();
    Seek(inc->fh, 0, OFFSET_BEGINNING);
    type = xtra_detect(inc->buf, (size_t)got, (const char *)namebuff);
    if (type != XTRA_T_TED && type != XTRA_T_BB22)
        cli_inctext(inc, (const char *)namebuff);
}
