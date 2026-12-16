/*
 * run.c - TED's part of a run of the compiled program (shared/progrun,
 * progrun.h): the window "EXECUTING" (its run_panic: stopreq.c) or the closed
 * screen, the console.
 */
#include <proto/intuition.h>
#include "ted.h"
#include "compui.h"
#include "progrun.h"

/* blitz2.s:1607-1617 */
struct MsgPort *run_show(BOOL closeed)
{
    if (!closeed)
        return openstopwin(TRUE);
    screenclose();
    return NULL;
}

/* blitz2.s:1650-1667 */
void run_hide(BOOL closeed)
{
    if (closeed)
        screenopen2();
    else
        closestop();
    ActivateWindow(mywindow2);
}

/* comdata+60, +64 */
void run_openio(void)
{
    openio();
}

void run_closeio(void)
{
    closeio();
}
