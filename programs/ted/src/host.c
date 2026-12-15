/*
 * host.c - TED's services for the compiler: the implementation of
 * b2host.h (programs/blitz2/src) in the editor, linked with the compiler
 * library into one program (design D1 of the change compiler-static-library).
 *
 * The services of the original's comdata table (ted.s:6027 mydata, the
 * offsets in the comments) as C calls of TED's routines; their results
 * are what the register entries returned to blitz2 (docs/ted/comdata.md).
 * The editor's session, the master of the compiler (prog_session), is in
 * main.c; out of memory is no service (b2api.h B2_NOMEM, D-040).
 */
#include "ted.h"
#include "compui/compui.h"
#include "progmain.h"

/* ================================================ the editor's data */

/* comdata+40 myscreen */
struct Screen *ed_screen(void)
{
    return myscreen;
}

/* comdata+80 mywindow2 */
struct Window *ed_window(void)
{
    return mywindow2;
}

/* comdata+94 req_window: its UserPort signals the STOP gadget */
struct Window *ed_reqwindow(void)
{
    return req_window;
}

/* ================================================ the events */

/* comdata+12 error: the requester of host_message (incmsg_ed.c).  Fixed
   (#1008): its window that cannot be opened is the out of memory alert, and
   the compiler goes on */
void prog_error(const char *msg)
{
    if (!errortry(msg))
        doalert();
}

/* comdata+72 pointeron, +76 sleepon */
void host_phase(UWORD phase)
{
    if (phase == B2PHASE_END)
        pointeron();
    else
        sleepon();
}

/* comdata+102 (TED-C, #980) */
void host_progress(UWORD bar, UWORD column)
{
    progress(bar, column);
}

/* ================================================ the services */

/* comdata-8 screenclose */
void ed_screenclose(void)
{
    screenclose();
}

/* comdata-4 screenopen2 */
void ed_screenopen2(void)
{
    screenopen2();
}

/* comdata+0 openreq.  Fixed (#1008): a requester window that cannot be
   opened is the out of memory alert and FALSE to the compiler, which
   takes the failure (uiopen) */
BOOL ed_openreq(struct Requester *rq)
{
    return uiopen(rq);
}

/* comdata+4 closereq */
void ed_closereq(void)
{
    closereq();
}

/* comdata+8 getinput: waits; TRUE for a gadget (asm d7 = -1), its
   GadgetID (d6) in *gadget */
BOOL ed_getinput(WORD *gadget)
{
    return uiinput(gadget);
}

/* comdata+32 getinput2: polls; 0 for nothing (asm d7), the GadgetID (d6)
   in *gadget */
LONG ed_getinput2(WORD *gadget)
{
    UWORD id = 0;
    LONG kind = getinput2(&id);

    *gadget = (WORD)id;
    return kind;
}

/* comdata+24 ezfreq: the full name, NULL for cancel */
char *ed_ezfreq(char *path, char *name, const char *title)
{
    return (char *)ezfreq(path, name, title);
}

/* comdata+28 refgads */
void ed_refgads(struct Gadget *g, WORD n)
{
    refgads(g, (LONG)n);
}

/* comdata+68 actgad */
ULONG ed_actgad(struct Gadget *g)
{
    return actgad(g);
}

/* comdata+56 tokone */
void ed_tokone(UBYTE *line)
{
    tokone(line);
}

/* comdata+20 tokall */
void ed_tokall(void)
{
    tokall();
}

/* comdata+16 detokallz */
void ed_detokallz(void)
{
    detokallz();
}

/* comdata+60 openio */
void ed_openio(void)
{
    openio();
}

/* comdata+64 closeio */
void ed_closeio(void)
{
    closeio();
}
