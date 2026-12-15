/*
 * stopexc.c - see stopexc.h.  Not compiled with link-time optimisation: the
 * handler is named by the assembler only.
 */
#include <exec/tasks.h>
#include <proto/exec.h>
#include "stopexc.h"

/* Built with -fbaserel, C code addresses its globals relative to a4; the
   task is interrupted anywhere, also in the operating system */
#ifdef __baserel__
#define LOAD_A4 "   lea     ___a4_init,a4\n"
#else
#define LOAD_A4 ""
#endif

static volatile WORD *stopvar;
static ULONG stopsig, wakesigs;         /* the port's signal, the task's */

/* tc_ExceptCode: d0 = the signals; returns them in d0 (they raise the
   exception again), every other register unchanged */
extern void stopexc_stub(void);
__asm__(
"   .text\n"
"   .even\n"
"_stopexc_stub:\n"
"   movem.l d0-d7/a0-a6,-(sp)\n"
LOAD_A4
"   move.l  d0,-(sp)\n"
"   jsr     _stopexc\n"
"   addq.l  #4,sp\n"
"   movem.l (sp)+,d0-d7/a0-a6\n"
"   rts\n"
);

/* blitz2.s:2453 stopcode */
__attribute__((used)) void stopexc(ULONG sigs)
{
    if (!(sigs & stopsig) || *stopvar)
        return;
    *stopvar = -1;
    if (wakesigs)
        Signal(FindTask(NULL), wakesigs);
}

/* blitz2.s:2537-2548 (openstopreq), 2473-2475 (endstop): the fields are
   written directly (no SetExcept).  volatile: in this order */
void stopexc_on(struct MsgPort *port, volatile WORD *stop, ULONG wake)
{
    volatile struct Task *me = FindTask(NULL);

    stopvar = stop;
    stopsig = 1UL << (port->mp_SigBit & 31);
    wakesigs = wake;
    me->tc_ExceptCode = (APTR)stopexc_stub;
    me->tc_SigExcept = stopsig;
}

void stopexc_off(void)
{
    volatile struct Task *me = FindTask(NULL);

    me->tc_SigExcept = 0;
    me->tc_ExceptCode = NULL;
}
