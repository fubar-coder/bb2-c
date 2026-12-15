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
#include "b2api.h"
#include "edstub.h"
#include "progmain.h"
#include "stopexc.h"

/* the main entry's frame for edstub_abort */
static jmp_buf mainjmp;

/* the compiler instance of the session */
static struct b2 *b2h;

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

int edstub_session(ULONG stack, BOOL debugger, const char *file)
{
    WORD rc;

    /* blitz2.s begin up to the macro buffer; fail0-fail2: -1 */
    if (!(b2h = b2_create(stack)))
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
    b2_ready(b2h, debugger);
    /* the editor's main loop: the program's main */
    if (!setjmp(mainjmp))
        edstub_run(file);
    /* the frame is closed behind main or by an abort; a program's own
       abort (cli_fatal) leaves it open */
    edstub_close();
    rc = b2_destroy(b2h);
    b2h = 0;
    return rc;
}

/* the session of tedstub-c (progmain.c) */
int prog_session(ULONG stack, char *file)
{
    return edstub_session(stack, TRUE, file);
}

void edstub_abort(void)
{
    longjmp(mainjmp, 1);
}

void (*edstub_phase_hook)(UWORD phase);

/* the STOP window (b2host.h) is logged and counted.  A compile cannot be
   stopped; at the window of a run the gadget !PANIC! can be hit (the job
   run= of tedstub-c) */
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

static volatile WORD panicvar;

BOOL host_stopped(void)
{
    BOOL stop = FALSE;
    UWORD id;

    if (!panicvar)
        return FALSE;
    panicvar = 0;                       /* before the poll (b2host.h) */
    while (edstub_getinput2_hook && (id = edstub_getinput2_hook()))
        if (id == 1)
            stop = TRUE;
    return stop;
}

/* temporary (b2host.h): the run's window and its exception, as TED's */
void host_run(ULONG wake)
{
    if (wake) {
        openstop("***** EXECUTING *****");
        panicvar = 0;
        stopexc_on(edstub_req_port(), &panicvar, wake);
    } else {
        stopexc_off();
        closestop();
    }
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
/* the items of the COMPILER menu that ask for a file name go to the calls
   with the name, which is the answer of the program's hook (ed_ezfreq,
   with the titles of the requesters); the other items are b2_menu's */
WORD edstub_menu(UWORD item, APTR first, UWORD numlines)
{
    UWORD ret = (UWORD)-1;
    UWORD columns = (UWORD)(((UWORD)ed_window()->Width >> 3) - 7);  /* as TED */
    char *name;

    if (item == 2) {                    /* CREATE EXECUTABLE */
        name = ed_ezfreq(NULL, NULL, "Name of Executable to create");
        if (name)
            nomem(b2_writeexe(b2h, name, (struct editem *)first, numlines, columns, NULL, &ret));
    } else if (item == 4) {             /* CREATE RESIDENT */
        if (b2_hasresident(b2h)
            && (name = ed_ezfreq(NULL, NULL, "Name of Resident File to Create")))
            nomem(b2_writeresident(b2h, name));
    } else
        nomem(b2_menu(b2h, item, (struct editem *)first, numlines, columns, NULL, &ret));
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

void edstub_chars(UBYTE chars[4])
{
    memcpy(chars, b2_chars, 4);
}
