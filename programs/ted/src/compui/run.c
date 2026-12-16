/*
 * run.c - TED's part of a run of the compiled program (shared/progrun,
 * progrun.h): LOAD DEBUG MODULE (blitz2.s:1518 menu_d), the window "EXECUTING" (its run_panic: stopreq.c) or the closed
 * screen, the console.
 */
#include <proto/intuition.h>
#include "ted.h"
#include "compui.h"
#include "progmain.h"
#include "progrun.h"

/* with the busy pointer.  It goes off again also without a module before
   (fixed, #23: blitz2.s calls pointeron only after UnLoadSeg) */
static BOOL loaddbug(const char *name)
{
    BOOL ok;

    sleepon();
    ok = progrun_loaddbug(name);
    pointeron();
    return ok;
}

void needdbug(void)
{
    if (progrun_wantdbug(tedb2))
        loaddbug(NULL);
}

void debugmodule(void)
{
    static char path[7 + 192] = "Blitz2:";          /* 1511 */
    static FAR_BSS char name[192];                  /* 1514 */
    UBYTE *file = ezfreq(path, name, "Debug module to load");

    if (file && !loaddbug((const char *)file))
        prog_error("Can't LoadSeg debug module!");  /* 1546 dloaderr */
}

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
