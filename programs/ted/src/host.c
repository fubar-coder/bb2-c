/*
 * host.c - TED's services for the compiler: the implementation of
 * b2host.h (programs/blitz2/src) in the editor, linked with the compiler
 * library into one program (design D1 of the change compiler-static-library).
 *
 * The services of the original's comdata table (ted.s:6027 mydata, the
 * offsets in the comments) as C calls of TED's routines; their results
 * are what the register entries returned to blitz2 (docs/ted/comdata.md).
 * The editor's session (ed_init, ed_main, ed_exit) is in main.c.
 */
#include "ted.h"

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
   takes the failure (the original jumped to outmem, before TED's main
   loop with a7 = 0) */
BOOL ed_openreq(struct Requester *rq)
{
    if (openreqtry(rq))
        return TRUE;
    doalert();
    return FALSE;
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
    UWORD id = 0;
    LONG kind = getinput(&id);

    *gadget = (WORD)id;
    return (WORD)kind == -1;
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

/* comdata+12 error.  Fixed (#1008): its window that cannot be opened is
   the out of memory alert, and the compiler goes on */
void ed_error(const char *msg)
{
    if (!errortry(msg))
        doalert();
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

/* comdata+72 pointeron */
void ed_pointeron(void)
{
    pointeron();
}

/* comdata+76 sleepon */
void ed_sleepon(void)
{
    sleepon();
}

/* comdata+102 (TED-C, #980): a cell of the progress bar */
void ed_progress(UWORD bar, UWORD column)
{
    progress(bar, column);
}

/* comdata+114 (TED-C, #369): TED shows out of memory with its alert */
BOOL ed_hasnomem(void)
{
    return TRUE;
}

/* comdata+114 (TED-C, #369): the out of memory alert */
void ed_nomem(void)
{
    doalert();
}
