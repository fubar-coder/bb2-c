/*
 * direct.c - the direct binding of the headless editor (edstub.h): the
 * services (services.c) linked with the compiler library into one
 * program.  The headless editor is the master of the compiler (design
 * D1a and D4 of the change compiler-static-library): edstub_session
 * creates it, opens, initialises, runs and closes the editor and ends
 * it; the compiler's calls go to b2api.h with the instance, and out of
 * memory, a status of the calls (D-040), is reported as the error
 * nomemtext through edstub_error.
 * Compiled with the compiler's options and linked with libnix
 * (tedstub-c, blitz2-compiler).
 */
#include <setjmp.h>
#include <string.h>
#include <exec/types.h>
#include <intuition/intuition.h>
#include <proto/dos.h>
#include "b2api.h"
#include "edstub.h"
#include "progmain.h"

/* the main entry's frame for edstub_abort */
static jmp_buf mainjmp;

/* the compiler instance of the session and its runner, NULL: none */
static struct b2 *b2h;
static const struct edstub_runner *runner;

/* the compiler's error text of out of memory (parse.c nomemtext) */
static const char nomemtext[] = "Out of Memory";

/* out of memory: the error of the compiler, during a menu item kept by
   the program's error hook with the line of menuret, else a set-up
   error (the start, loadxtra) */
static void nomem(B2STATUS st)
{
    if (st == B2_NOMEM)
        edstub_error(nomemtext);
}

int edstub_session(ULONG stack, const struct edstub_runner *run, const char *file)
{
    WORD rc;

    runner = run;
    /* blitz2.s begin up to the macro buffer; fail0-fail2: -1 */
    if (!(b2h = b2_create()))
        return -1;
    /* where blitz2.s loads blitz2:ted: the frame, then the program's
       set-up */
    if (!edstub_open()) {
        rc = b2_destroy(b2h);
        b2h = 0;
        return rc;
    }
    edstub_arg = file;
    edstub_init();
    edstub_arg = NULL;
    if (edstub_keephelp)
        b2_keephelp(b2h, TRUE);         /* the test option (edstub.h) */
    nomem(b2_load(b2h));                /* no version requester */
    edstub_busy = 0;
    if (runner)
        runner->open(stack);
    /* the editor's main loop: the program's main */
    if (!setjmp(mainjmp))
        edstub_run(file);
    /* the frame is closed behind main or by an abort; a program's own
       abort (cli_fatal) leaves it open */
    edstub_close();
    if (runner)
        runner->close();
    rc = b2_destroy(b2h);
    b2h = 0;
    return rc;
}

void edstub_abort(void)
{
    longjmp(mainjmp, 1);
}

void (*edstub_phase_hook)(UWORD phase);

/* the STOP window (b2host.h) is logged and counted; a compile cannot be
   stopped */
static int stopopen;

static void openstop(const char *text)
{
    edstub_openreq(text);
    stopopen = 1;
}

static void closestop(void)
{
    if (stopopen)
        edstub_closereq();
    stopopen = 0;
}

/* not asked: the compiles get no stop variable */
BOOL host_stopped(void)
{
    return FALSE;
}

/* the pointer and the STOP window of a pass (b2host.h) */
void host_phase(UWORD phase)
{
    if (phase == B2PHASE_PASS)
        openstop("***** COMPILING *****");
    else if (phase == B2PHASE_END)
        closestop();
    edstub_busy = phase != B2PHASE_END;
    if (edstub_phase_hook)
        edstub_phase_hook(phase);
}

/* the messages of tedstub-c (progmain.h) */
void prog_error(const char *msg)
{
    edstub_error(msg);
}

/* the buffers are too small (b2host.h): the answer without a requester, in
   the log as that of the original compilers */
UWORD host_buffers(void)
{
    static const char text[] = "Not Enough Object Memory Available!";
    const char *why;
    UWORD answer = edstub_buffers(&why);

    edstub_openreq(text);
    edstub_answered(text, answer, answer == B2BUFFERS_ENLARGE
                    ? "INCREASE 150% - RECOMPILE" : "CANCEL COMPILE", why);
    edstub_closereq();
    return answer;
}

/* no announcement: the compiler always calls host_progress */
void edstub_set_progress(int on)
{
    (void)on;
}

/* the compiler does not use the bitmap: host_progress draws into it */
void edstub_bind_bitmap(UBYTE *bitmap, UWORD bmapmul)
{
    (void)bitmap;
    (void)bmapmul;
}

/* ---------------------------------------------------------------------
 * the compiler's calls
 * ------------------------------------------------------------------- */
/* the width of the progress bar, as TED computes it */
static UWORD columns(void)
{
    return (UWORD)(((UWORD)ed_window()->Width >> 3) - 7);
}

WORD edstub_writeexe(char *name, APTR first, UWORD numlines)
{
    UWORD ret;

    nomem(b2_writeexe(b2h, name, (struct editem *)first, numlines, columns(), NULL, &ret));
    return (WORD)ret;
}

/* the items of TED's COMPILER menu (compmenu.c) without its dialogs: the
   file names are the answers of the program's hook (ed_ezfreq, with the
   titles of the requesters); the run and the debug module are the
   runner's.  Nothing for the items that are only a dialog (3, 5, 6, 7) */
WORD edstub_menu(UWORD item, APTR first, UWORD numlines)
{
    UWORD ret = (UWORD)-1;
    char *name;
    B2STATUS st;
    BOOL ok;

    switch (item) {
    case 0:                             /* COMPILE AND RUN */
        if (runner->wantdbug(b2h))
            runner->loaddbug(NULL);
        st = b2_compile(b2h, (struct editem *)first, numlines, columns(), NULL,
                        runner->dbug, &ret);
        runner->run(b2h);               /* nothing after an error */
        nomem(st);
        break;
    case 1:                             /* RUN */
        runner->run(b2h);
        break;
    case 2:                             /* CREATE EXECUTABLE */
        name = ed_ezfreq(NULL, NULL, "Name of Executable to create");
        if (name)
            return edstub_writeexe(name, first, numlines);
        break;
    case 4:                             /* CREATE RESIDENT */
        if (b2_hasresident(b2h)
            && (name = ed_ezfreq(NULL, NULL, "Name of Resident File to Create")))
            nomem(b2_writeresident(b2h, name));
        break;
    case 8:                             /* RELOAD ALL LIBS */
        nomem(b2_reloadlibs(b2h));
        break;
    case 9:                             /* LOAD DEBUG MODULE */
        if (!(name = ed_ezfreq(NULL, NULL, "Debug module to load")))
            break;
        host_phase(B2PHASE_LOADING);    /* the pointer, as TED's */
        ok = runner->loaddbug(name);
        host_phase(B2PHASE_END);
        if (!ok)
            edstub_error("Can't LoadSeg debug module!");
        break;
    }
    return (WORD)ret;
}

void edstub_loadxtra(BPTR fh)
{
    nomem(b2_loadxtra(b2h, fh));
}

void edstub_savextra(BPTR fh)
{
    b2_savextra(b2h, fh);
}

APTR edstub_tokens(void)
{
    return b2_toklist(b2h);
}

ULONG edstub_helptext(UWORD token, char *buf, ULONG size)
{
    return b2_helptext(b2h, token, buf, size);
}

static int exists(const char *name)
{
    BPTR l = Lock((CONST_STRPTR)name, ACCESS_READ);

    if (l)
        UnLock(l);
    return l != 0;
}

/* static, not on the stack: see edstub.h */
const char *edstub_refused(UWORD n, const char **result)
{
    static const char *const status[] = { "ok", "nomem", "error", "busy" };
    static char exe[40] = "RAM:refused.exe";    /* with room for .info */
    static const char res[] = "RAM:refused.res";
    static struct b2options before, opts;
    static UWORD max;
    static LONG value;
    static struct b2program prog;
    UWORD now, ret = 0;
    const char *name;
    B2STATUS st;
    BPTR fh;

    switch (n) {
    case 0:
        before = *b2_options(b2h);
        b2_libmax(b2h, 0, &max);
        value = 77;
        name = "compile and run";
        st = b2_compile(b2h, NULL, 0, 70, NULL, NULL, &ret);
        break;
    case 1:
        name = "run";                   /* what RUN asks the compiler first */
        st = b2_directbegin(b2h) ? B2_OK : B2_BUSY;
        break;
    case 2:
        name = "reload the libraries";
        st = b2_reloadlibs(b2h);
        break;
    case 3:
        name = "b2_writeexe";
        st = b2_writeexe(b2h, exe, NULL, 0, 70, NULL, &ret);
        break;
    case 4:
        name = "b2_writeresident";
        st = b2_writeresident(b2h, res);
        break;
    case 5:
        opts = before;
        opts.bufsize[B2BUF_OBJECT] += 4096;
        opts.smallest ^= B2OPT_ON;
        name = "b2_setoptions";
        st = b2_setoptions(b2h, &opts, B2SET_BUFFERS | B2SET_RESIDENTS);
        break;
    case 6:
        name = "b2_setlibmax";
        st = b2_setlibmax(b2h, 0, max + 1);
        break;
    case 7:
        name = "b2_loadxtra";
        fh = Open((CONST_STRPTR)"NIL:", MODE_OLDFILE);
        st = b2_loadxtra(b2h, fh);
        Close(fh);
        break;
    case 8:
        name = "b2_eval";
        st = b2_eval(b2h, (const UBYTE *)"1+1", &value);
        break;
    case 9:
        name = "b2_directbegin";
        st = b2_directbegin(b2h) ? B2_OK : B2_BUSY;
        break;
    case 10:
        name = "b2_program";            /* allowed: it only reads */
        st = b2_program(b2h, &prog) && prog.start && prog.entry == prog.start
             && prog.length && !prog.closeed && !prog.nocli ? B2_OK : B2_ERROR;
        break;
    case 11:
        b2_libmax(b2h, 0, &now);
        *result = now == max && value == 77
                  && !memcmp(b2_options(b2h), &before, sizeof before)
                  && !exists(exe) && !exists(res) ? "same" : "changed";
        return "state";
    default:
        return NULL;
    }
    *result = status[st];
    return name;
}

APTR edstub_direct(UBYTE *line, const char **error)
{
    struct b2direct d = { 0 };

    d.line = line;
    b2_direct(b2h, &d);
    *error = d.error;
    return d.code;
}

void edstub_chars(UBYTE chars[4])
{
    memcpy(chars, b2_chars, 4);
}
