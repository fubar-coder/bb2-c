/*
 * buffers.c - "Not Enough Object Memory Available!" (blitz2.s:753 nomemreq):
 * a compile does not fit the object buffers; it waits for the answer
 * (b2host.h host_buffers).
 */
#include "ted.h"
#include "compui.h"
#include "b2host.h"

static WORD nomemreqla1[] = { 303,0,0,0,0,67 };
static WORD nomemreqla3[] = { 303,1,303,67,1,67 };
static WORD nomemreqla5[] = { 207,0,0,0,0,11 };
static WORD nomemreqla7[] = { 207,1,207,11,1,11 };
static WORD nomemreqla9[] = { 207,0,0,0,0,11 };
static WORD nomemreqla11[] = { 207,1,207,11,1,11 };
static WORD nomemreqla13[] = { 119,0,0,0,0,11 };
static WORD nomemreqla15[] = { 119,1,119,11,1,11 };
static struct Border nomemreqla2 = { 0,0, 2,1,1,3, nomemreqla3, NULL };
static struct Border nomemreqbo1 = { 0,0, 1,2,1,3, nomemreqla1, &nomemreqla2 };
static struct Border nomemreqla6 = { 0,0, 2,1,1,3, nomemreqla7, NULL };
static struct Border nomemreqbo2 = { 0,0, 1,2,1,3, nomemreqla5, &nomemreqla6 };
static struct Border nomemreqla10 = { 0,0, 2,1,1,3, nomemreqla11, NULL };
static struct Border nomemreqbo3 = { 0,0, 1,2,1,3, nomemreqla9, &nomemreqla10 };
static struct Border nomemreqla14 = { 0,0, 2,1,1,3, nomemreqla15, NULL };
static struct Border nomemreqbo4 = { 0,0, 1,2,1,3, nomemreqla13, &nomemreqla14 };
static struct IntuiText nomemreqin1 = { 1,0,1, 12,6, NULL,
    (UBYTE *)"Not Enough Object Memory Available!", NULL };
static struct IntuiText nomemreqin2 = { 1,0,1, 4,2, NULL,
    (UBYTE *)"INCREASE 150% - RECOMPILE", NULL };
static struct IntuiText nomemreqin3 = { 1,0,1, 4,2, NULL,
    (UBYTE *)"MAKE SMALLEST - RECOMPILE", NULL };
static struct IntuiText nomemreqin4 = { 1,0,1, 4,2, NULL,
    (UBYTE *)"CANCEL COMPILE", NULL };
static struct Gadget nomemreqga3 = { NULL, 96,52,120,12, 0,5,1,
    &nomemreqbo4, NULL, &nomemreqin4, 0, NULL, 3, NULL };
static struct Gadget nomemreqga2 = { &nomemreqga3, 48,36,208,12, 0,5,1,
    &nomemreqbo3, NULL, &nomemreqin3, 0, NULL, 2, NULL };
static struct Gadget nomemreqga1 = { &nomemreqga2, 48,20,208,12, 0,5,1,
    &nomemreqbo2, NULL, &nomemreqin2, 0, NULL, 1, NULL };
static struct Requester nomemreq = { NULL, 116,58,304,68, 0,0,
    &nomemreqga1, &nomemreqbo1, &nomemreqin1, 0, 0 };

/* blitz2.s:1972 ff. (compile): the gadgets' ids are the answers */
UWORD host_buffers(void)
{
    WORD gadget;

    if (!uiopen(&nomemreq))
        return B2BUFFERS_GIVEUP;        /* fixed (#1008): the alert was shown */
    while (!uiinput(&gadget) || gadget < B2BUFFERS_ENLARGE || gadget > B2BUFFERS_GIVEUP)
        ;
    return (UWORD)gadget;
}
