/*
 * clirun.c - a command-line run of the compiler (blitz2-compiler,
 * blitz2-ab3; design D8 of the change compiler-static-library): the
 * program on the headless editor (shared/edstub, the direct binding) that
 * compiles the job the command line made (clijob, the program's cli_args).  It
 *   - loads SOURCE with TED's core as TED does (fileopen2: a text source
 *     is tokenised with the token list of the program's mode, a tokenised
 *     source is taken as it is); a mode that loads a source otherwise does
 *     it in ext_cliload (AB3 mode, ab3cli.c),
 *   - hands the compiler the options of the source (loadxtra): those the
 *     mode finds first (ext_clioptions; AB3 mode: AmiBlitz3's embedded
 *     header), else the companion SOURCE.xtra, else the compiler's own;
 *     with -r without runtime error checking, debugger and debug
 *     information (shared/xtra, written as a Blitz 2 .xtra image),
 *   - compiles with CREATE EXECUTABLE into EXE,
 *   - prints what went wrong on the console - a compile error as
 *     "FILE:LINE: MESSAGE", inside an include with the include's name and
 *     line (ext_errpos places it in the job: cliinc.c, in blitz2-ab3
 *     ab3inc.c) - and leaves the return code in the job (ab3job_rc): 0
 *     compiled, 5 compiled with warnings, 10 compile error (or a warning
 *     that is an error), 20 set-up error.
 * Relative names (source, executable, includes) are relative to the
 * shell's current directory.
 */
#include <exec/memory.h>
#include <exec/tasks.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "edstub.h"
#include "clirun.h"
#include "ext.h"
#include "ab3job.h"
#include "xtra.h"
#include "fileio.h"
#include "hooks.h"
#include "loadsave.h"
#include "state.h"
#include "tokit.h"

/* the job's return codes are AmigaDOS's (dos/dos.h) */
_Static_assert(AB3JOB_RC_OK == RETURN_OK && AB3JOB_RC_WARN == RETURN_WARN
               && AB3JOB_RC_ERROR == RETURN_ERROR && AB3JOB_RC_FAIL == RETURN_FAIL,
               "AB3JOB_RC");

static struct ab3job *job;
static const char *curfile;             /* the file messages are about */
static int in_menu, errpending, loaderr, setuperr;
static char errmsg[256];

/* ---------------------------------------------------------------------
 * the console
 * ------------------------------------------------------------------- */
static char obuf[600];
#define OUT_BEGIN struct sb L = { obuf, 0, sizeof obuf }; obuf[0] = 0
#define OUT_END   sbc(&L, '\n'); cli_say(obuf)

void cli_say(const char *s)
{
    BPTR out = Output();

    if (out)
        Write(out, (APTR)s, (LONG)edstub_strlen(s));
}

void cli_report(const char *msg)
{
    OUT_BEGIN;

    sbs(&L, curfile ? curfile : cliname);
    sbs(&L, ": ");
    sbs(&L, msg);
    OUT_END;
}

void cli_fatal(const char *why)
{
    cli_report(why);
    if (job)
        job->result = AB3JOB_RC_FAIL;
    in_menu = 0;
    edstub_abort();
}

void cli_loaderror(const char *msg)
{
    loaderr = 1;
    cli_report(msg);
}

/* ---------------------------------------------------------------------
 * the compiler's services
 * ------------------------------------------------------------------- */
/* the compiler's error requester: during the compile the first message
   is kept (the line is known when the menu call returns), else (loading
   libraries or residents) it is a set-up error */
static void error_hook(const char *m)
{
    if (in_menu) {
        if (!errpending) {
            edstub_strcpy(errmsg, m, sizeof errmsg);
            errpending = 1;
        }
        return;
    }
    setuperr++;
    cli_report(m);
}

static const char *ezfreq_hook(const char *title)
{
    return job && edstub_streq(title, "Name of Executable to create") ? job->exe : 0;
}

/* the frame gives up (the compiler waits for input forever) */
static void abort_hook(const char *why)
{
    cli_report(why);
    if (job)
        job->result = AB3JOB_RC_FAIL;
    in_menu = 0;
}

void edstub_init(void)
{
    edstub_quiet = 1;                   /* the frame's log is not for the user */
    edstub_error_hook = error_hook;
    edstub_ezfreq_hook = ezfreq_hook;
    edstub_abort_hook = abort_hook;
}

#define MENU_CREATE_EXECUTABLE 2        /* blitz2.s menuadds: menu0,menu10,menu1 */

/* the compiler's menu item; returns the line of an error (menuret,
   0-based) */
static WORD call_menu(UWORD item)
{
    WORD ret;

    errpending = 0;
    in_menu = 1;
    ret = edstub_menu(item, firstitem, numlines);
    in_menu = 0;
    return ret;
}

/* ---------------------------------------------------------------------
 * files
 * ------------------------------------------------------------------- */
UBYTE *cli_readfile(const char *name, LONG *len)
{
    BPTR fh = Open((CONST_STRPTR)name, MODE_OLDFILE);
    UBYTE *buf = 0;
    LONG size;

    *len = 0;
    if (!fh)
        return 0;
    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);
    *len = -1;
    if (size >= 0 && (buf = AllocMem((ULONG)size + 1, MEMF_PUBLIC))) {
        if (Read(fh, buf, size) == size)
            *len = size;
        else {
            FreeMem(buf, (ULONG)size + 1);
            buf = 0;
        }
    }
    Close(fh);
    return buf;
}

void cli_freefile(UBYTE *buf, LONG len)
{
    if (buf)
        FreeMem(buf, (ULONG)len + 1);
}

static int exists(const char *name)
{
    BPTR l = Lock((CONST_STRPTR)name, ACCESS_READ);

    if (l)
        UnLock(l);
    return l != 0;
}

/* a temporary file for an .xtra image: T:, else RAM: (T: may be on a
   read-only disk); NEWFILE handle, name in name[] */
static BPTR tempfile(char *name, ULONG cap)
{
    static const char *const dirs[] = { "T:", "RAM:" };
    BPTR fh = 0;
    int i;

    for (i = 0; i < 2 && !fh; i++) {
        struct sb n = { name, 0, cap };

        name[0] = 0;
        sbs(&n, dirs[i]);
        sbs(&n, "blitz2-");
        sbx(&n, (ULONG)FindTask(0), 8);
        sbs(&n, ".xtra");
        fh = Open((CONST_STRPTR)name, MODE_NEWFILE);
    }
    if (!fh)
        cli_report("cannot write a temporary file in T: or RAM:");
    return fh;
}

/* the compiler's options now, as a Blitz 2 .xtra (savextra); NULL if not
   written */
static UBYTE *saveoptions(LONG *len)
{
    char name[40];
    BPTR fh = tempfile(name, sizeof name);
    UBYTE *buf;

    *len = 0;
    if (!fh)
        return 0;
    edstub_savextra(fh);
    Close(fh);
    buf = cli_readfile(name, len);
    DeleteFile((CONST_STRPTR)name);
    if (!buf)
        cli_report("cannot read the compiler's options back");
    return buf;
}

/* hand the compiler an .xtra image (loadxtra); 0 if not possible */
static int loadimage(const UBYTE *img, ULONG len)
{
    char name[40];
    BPTR fh = tempfile(name, sizeof name);
    int ok;

    if (!fh)
        return 0;
    ok = Write(fh, (APTR)img, (LONG)len) == (LONG)len;
    Close(fh);
    if (ok && (fh = Open((CONST_STRPTR)name, MODE_OLDFILE))) {
        edstub_loadxtra(fh);
        Close(fh);
    } else {
        cli_report("cannot write a temporary file");
        ok = 0;
    }
    DeleteFile((CONST_STRPTR)name);
    return ok;
}

void cli_xtraerror(const char *file, const struct xtra_error *e)
{
    OUT_BEGIN;

    sbs(&L, file);
    if (e->line) {
        sbc(&L, ':');
        sbn(&L, (LONG)e->line);
    }
    sbs(&L, ": ");
    sbs(&L, xtra_strerror(e->code));
    OUT_END;
}

/* ---------------------------------------------------------------------
 * the options of the source
 * ------------------------------------------------------------------- */
/* the options: those the mode finds (ext_clioptions), else the companion
   .xtra (handed over as it is unless -r changes it), else the compiler's
   own (nothing to do unless -r).  1 = done, 0 = set-up error (printed) */
/* the big ones static: this runs on the shell's stack (4096 bytes by
   default) below the compiler's loadxtra and loadres */
static char xname[AB3JOB_PATHLEN + 8];
static struct xtra x;
static struct xtra_error e;
static struct xtra_base base;

static int load_options(void)
{
    UBYTE *src, *xb = 0, *img = 0;
    LONG slen, xlen = 0;
    ULONG imglen = 0;
    size_t written;
    int type, ok = 0, have = 0, mode;

    src = cli_readfile(job->source, &slen);
    if (!src) {
        cli_report("cannot read the source");
        return 0;
    }
    type = xtra_detect(src, (size_t)slen, job->source);
    if (xtra_has_companion(type)
        && xtra_companion_name(job->source, xname, sizeof xname) == XTRA_OK)
        xb = cli_readfile(xname, &xlen);
    mode = ext_clioptions(job, src, slen, type, xb, xlen, xname, &x);
    if (mode < 0)
        goto out;
    if (mode)
        have = mode == 1;
    else if (xb) {
        if (!job->release_exe) {        /* as TED: the file itself */
            BPTR fh = Open((CONST_STRPTR)xname, MODE_OLDFILE);

            if (fh) {
                edstub_loadxtra(fh);
                Close(fh);
            }
            ok = 1;
            goto out;
        }
        if (xtra_load(&x, type, src, (size_t)slen, xb, (size_t)xlen, &e)) {
            cli_xtraerror(xname, &e);
            goto out;
        }
        have = 1;
    } else if (xlen < 0) {
        cli_report("cannot read the companion .xtra");
        goto out;
    }
    if (!have) {
        if (!job->release_exe) {
            ok = 1;
            goto out;
        }
        cli_freefile(xb, xlen);
        if (!(xb = saveoptions(&xlen)))
            goto out;
        if (xtra_load(&x, XTRA_T_TED, 0, 0, xb, (size_t)xlen, &e)) {
            cli_xtraerror("the compiler's options", &e);
            goto out;
        }
    }
    if (job->release_exe) {
        x.sw[XTRA_SW_RUNTIME_ERRORS] = 0;
        x.sw[XTRA_SW_DEBUGGER] = 0;
        x.sw[XTRA_SW_DEBUG_INFO] = 0;
    }
    base.xtra = xb;
    base.header = src;
    imglen = (ULONG)xtra_blitz2_size(&x);
    if (!(img = AllocMem(imglen, MEMF_PUBLIC | MEMF_CLEAR))) {
        cli_report("out of memory");
        goto out;
    }
    if (xtra_write_blitz2(&x, &base, img, imglen, &written, 0, &e)) {
        cli_xtraerror(job->source, &e);
        goto out;
    }
    ok = loadimage(img, (ULONG)written);
out:
    if (img)
        FreeMem(img, imglen);
    cli_freefile(xb, xlen);
    cli_freefile(src, slen);
    return ok;
}

/* ---------------------------------------------------------------------
 * text includes: the compiler reads an include raw and takes its
 * 0-terminated pieces as tokenised lines (readinc); a text include
 * (cliinc.c, ab3inc.c) is therefore handed to us first (job tokfile) and
 * comes back as the editor would load it - TED's readline, tokenised with
 * the program's token list - or as the mode loads it (ext_clitokfile)
 * ------------------------------------------------------------------- */
/* the lines of the file, each with its 0; *len their bytes; NULL if the
   file cannot be read (reported) */
static UBYTE *tedlines(const char *name, ULONG *len)
{
    struct rdstate rd;
    UBYTE *mem = 0, *p = 0;
    ULONG total = 0;
    UWORD n;
    int pass;

    for (pass = 0; pass < 2; pass++) {
        if (!doopen(&rd, (const UBYTE *)name, TED_MODE_OLDFILE))
            goto fail;          /* error() reported it */
        if (fillbuff(&rd) > 0)
            while (readline(&rd, &n) != RL_EOF) {
                if (pass)
                    memcpy(p + total, charbuff2, n);
                total += n;
            }
        doclose(&rd);
        if (loaderr)
            goto fail;
        if (!pass) {
            if (!(p = mem = AllocMem(total + 1, MEMF_PUBLIC))) {
                cli_report("out of memory");
                return 0;
            }
            *len = total;
            total = 0;
        }
    }
    return mem;
fail:
    if (mem)
        FreeMem(mem, *len + 1);
    return 0;
}

/* the job's tokfile (ab3job.h): the lines of a text include */
static UBYTE *tokfile(const char *name, ULONG *len, ULONG *nh)
{
    UBYTE *mem;

    curfile = name;
    loaderr = 0;
    *len = 0;
    *nh = 0;
    if (!ext_clitokfile(job, name, len, nh, &mem))
        mem = tedlines(name, len);
    curfile = job->source;
    return mem;
}

/* ---------------------------------------------------------------------
 * the job
 * ------------------------------------------------------------------- */
/* the source as the editor's lines: as the mode loads it
   (ext_cliload), else as TED loads it.  1 = loaded, 0 = error
   (reported) */
static int load_source(void)
{
    int ok;

    if (ext_cliload(job, &ok))
        return ok;
    fileopen2((UBYTE *)job->source);
    return !loaderr;
}

#define BUFFLEN (doslen + 3 * 128 + 6)  /* ted.s outside: dosbuff + charbuff1..3 */

static int run(void)
{
    UBYTE *buffers = AllocMem(BUFFLEN, MEMF_PUBLIC);
    UBYTE chars[4];
    WORD ret;
    int rc = AB3JOB_RC_FAIL;

    if (!buffers) {
        cli_report("out of memory");
        return rc;
    }
    /* TED's outside (ted.s:24): the compiler's edstruct, the buffers */
    dosbuff = buffers;
    charbuff = dosbuff + doslen;
    charbuff2 = charbuff + chcols + 2;
    charbuff3 = charbuff2 + chcols + 2;
    charbuff4 = charbuff3 + chcols + 2;
    tokens = edstub_tokens();
    edstub_chars(chars);
    colon = chars[0];
    quote = chars[1];
    label = chars[2];
    remark = chars[3];
    loadxtra = 0;                       /* fileopen2 leaves the options to us */
    savextra = 0;
    tokenise = tokens ? 1 : 0;          /* getstuff */
    donew();                            /* the empty source of TED's start */

    if (!load_source())
        goto out;
    if (!load_options())
        goto out;
    if (setuperr) {
        /* all of them warnings that are errors (the residents' clash,
           change compiler-warnings design D4): an error, not a set-up
           error */
        rc = ab3job_rc(job, setuperr, 0, 0);
        goto out;
    }
    DeleteFile((CONST_STRPTR)job->exe); /* no stale executable */
    job->errset = 0;                    /* ext_errpos places the first error */
    job->errline = 0;
    ret = call_menu(MENU_CREATE_EXECUTABLE);
    if (errpending) {
        OUT_BEGIN;

        if (job->errline) {             /* inside an include (task 3.6) */
            sbs(&L, job->errfile);
            sbc(&L, ':');
            sbn(&L, (LONG)job->errline);
        } else {
            sbs(&L, job->source);
            if (ret >= 0) {
                sbc(&L, ':');
                sbn(&L, (LONG)ret + 1);
            }
        }
        sbs(&L, ": ");
        sbs(&L, errmsg);
        OUT_END;
        rc = ab3job_rc(job, 0, 1, 0);
    } else if (exists(job->exe))
        rc = ab3job_rc(job, 0, 0, 1);   /* 5 after a warning */
    else
        cli_report("no executable written");
out:
    job->tokfile = 0;                   /* the buffers go now */
    if (!ext_clidone(job))              /* the mode's lines, else TED's */
        freeall();
    firstitem = 0;
    numlines = 0;
    FreeMem(buffers, BUFFLEN);
    return rc;
}

void edstub_main(const char *arg)
{
    (void)arg;
    if (!(job = clijob))
        return;
    job->started = 1;
    job->tokfile = tokfile;
    job->result = AB3JOB_RC_FAIL;
    if (setuperr)                       /* the compiler's set-up (printed) */
        return;
    curfile = job->source;
    job->result = (UBYTE)run();
}
