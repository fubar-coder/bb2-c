/*
 * compargs.c - the command line of blitz2-compiler (cli_args of clirun.h;
 * spec compiler/command-line-compiler, design D8 and Q4 (a) of the change
 * compiler-static-library): the options, parsed with shared/cmdline; the
 * source is compiled as Blitz Basic 2.  A message inside an include is placed at the include's name
 * and line, and an include of text is tokenised first (cliinc.c, an
 * extension: the original names the INCLUDE line and refuses text).
 *
 *   blitz2-compiler -s SOURCE -e EXE [-r] [-w LIST] [-werr LIST]
 */
#include <string.h>
#include <dos/dos.h>
#include <proto/dos.h>
#include "blitz2.h"
#include "cmdline.h"
#include "xtra.h"
#include "clirun.h"

/* the job of the run */
static struct cmdline_job job;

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
    char msg[CMDLINE_PATHLEN + 64];
    BPTR fh;
    int r;

    cliname = "blitz2-compiler";
    if (!argc)                          /* from the Workbench: no options */
        return CMDLINE_RC_FAIL;
    r = cmdline_parse(argc, argv, &job, msg, sizeof msg);
    switch (r) {
    case CMDLINE_HELP:
        say(cmdline_usage);
        return CMDLINE_RC_OK;
    case CMDLINE_EDITOR:
        sayline("no source given (-s)", NULL);
        say(cmdline_usage);
        return CMDLINE_RC_FAIL;
    case CMDLINE_UNSUPPORTED:
    case CMDLINE_FAIL:
        sayline(msg, NULL);
        say(cmdline_usage);
        return CMDLINE_RC_FAIL;
    }
    if (!(fh = Open((CONST_STRPTR)job.source, MODE_OLDFILE))) {
        sayline("cannot read the source ", job.source);
        say(cmdline_usage);
        return CMDLINE_RC_FAIL;
    }
    Close(fh);
    clijob = &job;
    return -1;
}

/* -w and -werr change the setting of the source (design D4 of the change
   compiler-warnings) */
void host_warnsets(ULONG *enabled, ULONG *errors)
{
    cli_warnsets(&job, enabled, errors);
}

/* an error: the run prints it (clirun.c), a warning that is an error is
   counted too; a warning on the console at once (clijob.c): the line of the
   source, the place as the run gives an error's (inside an include its
   name and line) */
void host_message(UWORD kind, const char *text, const char *detail, WORD line)
{
    const char *inc = NULL;
    ULONG incline = 0;

    if ((kind & B2MSG_KIND) == B2MSG_WARNING) {
        if (line < -1)
            inc = cli_placed(line, &incline);
        else if (line >= 0)
            inc = cli_incplace(&incline);
        cli_warning(&job, kind & B2MSG_NUMBER, text, detail, line, inc, incline);
        return;
    }
    if ((kind & B2MSG_KIND) == B2MSG_WARNERROR && job.warnerrs < 255)
        job.warnerrs++;
    if (line < -1 && (inc = cli_placed(line, &incline)))
        cli_errat(inc, incline);
    cli_error(text);
}

/* an include: its lines are counted (cliinc.c); of text or tokenised by
   its contents (xtra_detect of its first INCLEN bytes, as a source):
   only TED's tokenised form and BB22's are read as they are, any other
   file is tokenised first.  The file position is the start again. */
void host_incopen(struct include *inc)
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
