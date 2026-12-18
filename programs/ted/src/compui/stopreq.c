/*
 * stopreq.c - the STOP window (blitz2.s:2394 stopreq): "COMPILING" with
 * " STOP! " in every pass of a compile, "EXECUTING" with "!PANIC!" while the
 * program runs, "QUITTING!" while !PANIC! waits for the program's end.
 *
 * A message at the window is an exec exception (shared/progrun/stopexc.h)
 * that sets a variable: of a compile stopvar, which the compiler tests before
 * every statement to ask host_stopped then whether it was the gadget; of a run
 * the variable of the program's runner, which asks run_panic (below).
 */
#include <string.h>
#include <proto/intuition.h>
#include "ted.h"
#include "compui.h"
#include "b2host.h"
#include "progrun.h"
#include "stopexc.h"

/* ---- blitz2.s:2394-2447 (Intuition structures) */

static WORD stopreqla1[6]  = { 199, 4, 8, 4, 8, 23 };      /* 2407 */
static WORD stopreqla3[6]  = { 199, 5, 199, 23, 9, 23 };   /* 2411 */
static WORD stopreqla4[6]  = { 207, 0, 0, 0, 0, 43 };      /* 2415 */
static WORD stopreqla6[6]  = { 207, 1, 207, 43, 1, 43 };   /* 2419 */
static WORD stopreqla8[6]  = { 63, 0, 0, 0, 0, 11 };       /* 2423 */
static WORD stopreqla10[6] = { 63, 1, 63, 11, 1, 11 };     /* 2427 */

static struct Border stopreqla5 = { 0, 0, 2, 1, 1, 3, stopreqla6, NULL };          /* 2416 */
static struct Border stopreqbo2 = { 0, 0, 1, 2, 1, 3, stopreqla4, &stopreqla5 };   /* 2412 */
static struct Border stopreqla2 = { 0, 0, 2, 1, 1, 3, stopreqla3, &stopreqbo2 };   /* 2408 */
static struct Border stopreqbo1 = { 0, 0, 1, 2, 1, 3, stopreqla1, &stopreqla2 };   /* 2404 */
static struct Border stopreqla9 = { 0, 0, 2, 1, 1, 3, stopreqla10, NULL };         /* 2424 */
static struct Border stopreqbo3 = { 0, 0, 1, 2, 1, 3, stopreqla8, &stopreqla9 };   /* 2420 */

/* 2433 stopreqla7 '***** ' / 2434 reqmessage 'COMPILING *****',0 */
static char stopreqla7[] = "***** COMPILING *****";
/* 2440 ' STOP! ',0 */
static char stopreqla11[] = " STOP! ";

static struct IntuiText stopreqin1 = {                 /* blitz2.s:2429 */
    1, 0, 1, 20, 10, NULL, (UBYTE *)stopreqla7, NULL
};
static struct IntuiText stopreqin2 = {                 /* blitz2.s:2436 */
    1, 0, 1, 4, 2, NULL, (UBYTE *)stopreqla11, NULL
};

static struct Gadget stopreqga1 = {                    /* blitz2.s:2443 */
    NULL, 72, 28, 64, 12,
    0,                  /* Flags */
    1,                  /* Activation: RELVERIFY */
    1,                  /* GadgetType: BOOLGADGET */
    &stopreqbo3, NULL, &stopreqin2, 0, NULL,
    1,                  /* GadgetID */
    NULL
};

static struct Requester stopreq = {                    /* blitz2.s:2394 */
    .OlderRequest = NULL,
    .LeftEdge = 172, .TopEdge = 38, .Width = 208, .Height = 44,
    .RelLeft = 0, .RelTop = 0,
    .ReqGadget = &stopreqga1,
    .ReqBorder = &stopreqbo1,
    .ReqText = &stopreqin1,
    .Flags = 0, .BackFill = 0,
};

volatile WORD stopvar;                  /* 2450 stopit */
static BOOL stopopen;                   /* 2451 clrreq: the window is open */

/* blitz2.s:2526 openstopreq, up to the exception */
struct MsgPort *openstopwin(BOOL run)
{
    memcpy(stopreqla7 + 6, run ? "EXECUTING" : "COMPILING", 9);     /* 2520, 2523 */
    memcpy(stopreqla11, run ? "!PANIC!" : " STOP! ", 7);
    /* Fixed (#1008): the window that cannot be opened (the alert was shown):
       no STOP, no exception, closestop has nothing to close */
    stopopen = uiopen(&stopreq);
    return stopopen ? req_window->UserPort : NULL;
}

void openstop(void)
{
    struct MsgPort *port = openstopwin(FALSE);

    stopvar = 0;
    if (port)
        stopexc_on(port, &stopvar, 0);
}

/* progrun.h: "QUITTING!" in place of "EXECUTING" (the same length: the
   window's layout stays) */
void run_waiting(void)
{
    memcpy(stopreqla7 + 6, "QUITTING!", 9);
    PrintIText(req_window->RPort, &stopreqin1, 6, 12);
}

/* blitz2.s:2469 endstop.  DIFF: the exception goes before the window, whose
   port and signal it uses; stopvar is cleared behind it, so that a message
   behind the last statement of a pass does not have host_stopped look at a
   window that is closed */
void closestop(void)
{
    if (!stopopen)
        return;
    stopexc_off();
    closereq();
    stopopen = FALSE;
    stopvar = 0;
}

/* blitz2.s:2828 chkrealstop.  DIFF: a click must not be lost: stopit is
   cleared before the poll, not set from its result behind it, and the poll
   goes on until the port is empty, not until getinput2 gives 0, which it
   does for a message it ignores too (a key going up in front of the click) */
BOOL host_stopped(void)
{
    if (!stopvar)
        return FALSE;
    stopvar = 0;
    return run_panic();
}

/* progrun.h: the messages of the window, "EXECUTING" or "COMPILING" */
BOOL run_panic(void)
{
    BOOL stop = FALSE;
    struct MsgPort *port = req_window->UserPort;
    UWORD id;

    while (port->mp_MsgList.lh_Head->ln_Succ)   /* not empty */
        if ((WORD)getinput2(&id) == -1 && id == 1)
            stop = TRUE;
    return stop;
}
