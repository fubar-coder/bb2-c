/*
 * ab3main.c - the command line run of blitz2-ab3 (cli_args of clirun.h
 * and extension points of ext.h; spec ab3-compat/command-line, design
 * D2/D4 of the change ab3-mode-g1).  Only in blitz2-ab3 (and tedstub-ab3,
 * which has no command line).
 *
 *   blitz2-ab3 -s SOURCE -e EXE [-r] [-mode ab3|bb2]
 *
 * The arguments are parsed with shared/ab3job; the mode of the program is
 * decided before the compiler loads anything (progmode, shared/xtra
 * xtra_mode: -mode, AmiBlitz3's embedded header or a .ab3 name, the
 * companion .xtra of a tokenised source); then the compiler compiles the
 * job on the headless editor (climain.c, clirun.c).
 */
#include <string.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "blitz2.h"
#include "ab3.h"
#include "tokenizer.h"
#include "clirun.h"

struct ab3job *ab3job;                  /* ab3.h */
static struct ab3job job;
/* a command-line run loads blitz2:defaultdbug as the editor session
   does (b2_start) */
const BOOL cli_debugger = TRUE;
UBYTE ab3version[3];                    /* ab3.h */
ULONG ab3builds;
ULONG ab3hdrlines;

static void say(const char *s)
{
    BPTR out = Output();

    if (out)
        Write(out, (APTR)s, (LONG)strlen(s));
}

static void sayline(const char *a, const char *b)
{
    say("blitz2-ab3: ");
    say(a);
    if (b)
        say(b);
    say("\n");
}

/* a whole file into memory (AllocMem, *len bytes, at least 1 allocated);
   NULL if it cannot be opened or read */
static UBYTE *readall(const char *name, LONG *len)
{
    BPTR fh = Open((CONST_STRPTR)name, MODE_OLDFILE);
    UBYTE *buf = NULL;
    LONG size;

    *len = 0;
    if (!fh)
        return NULL;
    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);
    if (size >= 0 && (buf = AllocMem((ULONG)size + 1, MEMF_PUBLIC))
        && Read(fh, buf, size) != size) {
        FreeMem(buf, (ULONG)size + 1);
        buf = NULL;
    }
    Close(fh);
    if (buf)
        *len = size;
    return buf;
}

/* the Version and NumberOfBuilds of AmiBlitz3's embedded header of the
   source src (len bytes) for the escapes \\__VER_* (ab3str.c); 0 without
   a header or a value.  A header xtra_load refuses is reported by the
   run (ab3cli.c), which loads it again for the options. */
static void headerversion(const UBYTE *src, LONG len)
{
    static struct xtra x;               /* not on the shell's small stack */

    if (xtra_detect(src, (size_t)len, job.source) != XTRA_T_AB3
        || xtra_load(&x, XTRA_T_AB3, src, (size_t)len, 0, 0, 0) != XTRA_OK)
        return;
    memcpy(ab3version, x.ab3.version, sizeof ab3version);
    ab3builds = x.ab3.builds;
}

/* the empty lines the run makes of the embedded header of the source src
   (len bytes) in AB3 mode, as ab3cli.c's ab3_loadsource does (a text
   source not named .bb, .bb2 or .ab2): not counted by \\__CODELINE
   (ab3str.c) */
static void headerlines(const UBYTE *src, LONG len)
{
    int type = xtra_detect(src, (size_t)len, job.source);

    if ((type == XTRA_T_AB3 || type == XTRA_T_TEXT)
        && (tokenizer_ab3_source(job.source, strlen(job.source)) & TOKENIZER_AB3_HEADER))
        ab3hdrlines = tokenizer_lines(src, tokenizer_ab3_header(src, (size_t)len));
}

/* the command line (-s SOURCE -e EXE ...), before anything is loaded (the
   libraries depend on the mode): decide the program's mode and set ab3job
   and the job of the run.  Prints the usage and the messages of argument
   errors itself.  Without options (and from the Workbench) nothing to
   compile: the editor is not part of blitz2-ab3 */
int cli_args(int argc, char **argv)
{
    char msg[AB3JOB_PATHLEN + 64], compname[AB3JOB_PATHLEN + 8];
    UBYTE *src, *x;
    LONG len, xlen = 0;
    int r;

    cliname = "blitz2-ab3";
    if (!argc)
        return AB3JOB_RC_FAIL;
    r = ab3args_parse(argc, argv, &job, msg, sizeof msg);
    switch (r) {
    case AB3ARGS_EDITOR:
        sayline("no source given (-s)", NULL);
        say(ab3args_usage);
        return AB3JOB_RC_FAIL;
    case AB3ARGS_HELP:
        say(ab3args_usage);
        return ab3args_rc(r);
    case AB3ARGS_UNSUPPORTED:
        sayline(msg, NULL);
        return ab3args_rc(r);
    case AB3ARGS_FAIL:
        sayline(msg, NULL);
        say(ab3args_usage);
        return ab3args_rc(r);
    }
    /* the mode: by the source and its companion .xtra (D4) */
    if (!(src = readall(job.source, &len))) {
        sayline("cannot read the source ", job.source);
        return AB3JOB_RC_FAIL;
    }
    x = NULL;
    if (xtra_companion_name(job.source, compname, sizeof compname) == XTRA_OK)
        x = readall(compname, &xlen);
    job.mode = (uint8_t)xtra_mode(job.force, src, (size_t)len, job.source, x,
                                  x ? (size_t)xlen : 0);
    if (job.mode == XTRA_MODE_AB3) {
        headerversion(src, len);
        headerlines(src, len);
    }
    if (x)
        FreeMem(x, (ULONG)xlen + 1);
    FreeMem(src, (ULONG)len + 1);
    ab3_setmode(job.mode);
    clijob = ab3job = &job;
    return -1;
}

/* the warnings: the numbers of the compiler core are the job's (both
   from warnlist.h) */
_Static_assert((int)W_RESCLASH == (int)AB3JOB_W_RESCLASH, "W_RESCLASH");
_Static_assert((int)W_COUNT == (int)AB3JOB_W_COUNT && W_ALL == AB3JOB_W_ALL, "W_COUNT");

/* a command line run: -w and -werr change the setting of the source
   (design D4 of the change compiler-warnings) */
void ext_warnsets(ULONG *enabled, ULONG *errors)
{
    if (ab3job)
        cli_warnsets(ab3job, enabled, errors);
}

/* a command line run: "SOURCE: warning: MSG (DETAIL) [NAME]" on the
   console ("SOURCE:LINE: ..." for a warning with a line, the place as
   the run gives an error's: inside an include its name and line), every
   one, counted (the run's rc 5 when the compile succeeds); a warning that
   is an error is counted (the run's rc 10) and printed by the run as the
   error that follows */
BOOL ext_warning(UWORD w, const char *msg, const char *detail, WORD line, BOOL error)
{
    const char *inc = NULL;
    ULONG incline = 0;

    if (!ab3job)
        return FALSE;
    if (!error && line >= 0)
        inc = ab3_incplace(&incline);
    return cli_warning(ab3job, w, msg, detail, line, error, inc, incline);
}

/* a command line run: the run's return code (it left it in the job) */
BOOL ext_result(int *rc)
{
    ab3_procfree();
    if (!ab3job)
        return FALSE;
    if (!job.started) {
        sayline("the compiler did not start", NULL);
        *rc = AB3JOB_RC_FAIL;
    } else
        *rc = job.result;
    return TRUE;
}
