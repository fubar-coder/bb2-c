/*
 * host.c - TED as the host of the compiler: calls of b2host.h
 * (programs/blitz2/src), linked with the compiler library into one program.
 *
 * Those with a window are in compui/ (stopreq.c host_stopped, buffers.c
 * host_buffers), the messages and the includes in incmsg_ed.c
 * (programs/blitz2/src).  The places of the original's comdata table
 * (ted.s:6027 mydata) in the comments: docs/ted/comdata.md.  The editor's
 * session, the master of the compiler (prog_session), is in main.c.
 */
#include "ted.h"
#include "compui/compui.h"
#include "progmain.h"

/* ================================================ the events */

/* comdata+12 error: the requester of host_message (incmsg_ed.c).  Fixed
   (#1008): its window that cannot be opened is the out of memory alert, and
   the compiler goes on */
void prog_error(const char *msg)
{
    if (!errortry(msg))
        doalert();
}

/* comdata+72 pointeron, +76 sleepon; the STOP window in a pass */
void host_phase(UWORD phase)
{
    if (phase == B2PHASE_END) {
        closestop();
        pointeron();
        return;
    }
    if (phase == B2PHASE_PASS)
        openstop();
    sleepon();
}

/* comdata+102 (TED-C, #980) */
void host_progress(UWORD bar, UWORD column)
{
    progress(bar, column);
}

/* ================================================ the requests */

/* comdata+56 tokone */
void host_tokenise(UBYTE *line)
{
    tokone(line);
}
