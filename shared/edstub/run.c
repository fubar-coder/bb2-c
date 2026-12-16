/*
 * run.c - running the compiled program on the direct binding (edstub.h):
 * the host's part of shared/progrun (progrun.h) and the session of
 * tedstub-c.  blitz2-compiler runs no program and does not link it.
 */
#include <proto/exec.h>
#include "edstub.h"
#include "progmain.h"
#include "progrun.h"

static const struct edstub_runner runner = {
    progrun_open, progrun_close, progrun_run, progrun_wantdbug, progrun_loaddbug, &progrun_dbug
};

/* the session of tedstub-c (progmain.c) */
int prog_session(ULONG stack, char *file)
{
    return edstub_session(stack, &runner, file);
}

/* the window is logged and counted; a message at its port comes from the
   program's hook (edstub_getinput2_hook: the job run= with PANIC) */
struct MsgPort *run_show(BOOL closeed)
{
    if (closeed) {
        ed_screenclose();
        return NULL;
    }
    edstub_openreq("***** EXECUTING *****");
    return edstub_req_port();
}

BOOL run_panic(void)
{
    BOOL hit = FALSE;
    UWORD id;

    while (edstub_getinput2_hook && (id = edstub_getinput2_hook()))
        if (id == 1)
            hit = TRUE;
    return hit;
}

void run_hide(BOOL closeed)
{
    if (closeed)
        ed_screenopen2();
    else
        edstub_closereq();
}

void run_openio(void)
{
    ed_openio();
}

void run_closeio(void)
{
    ed_closeio();
}
