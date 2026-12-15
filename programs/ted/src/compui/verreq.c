/*
 * verreq.c - the version requester of the start (blitz2.s:839 verreq).
 *
 * It is open while the compiler loads its libraries; "OKEE DOKEE" ends it.
 */
#include <string.h>
#include "ted.h"
#include "compui.h"

static WORD verreqla1[] = { 279,0,0,0,0,59 };
static WORD verreqla3[] = { 279,1,279,59,1,59 };
static WORD verreqla7[] = { 103,0,0,0,0,11 };
static WORD verreqla9[] = { 103,1,103,11,1,11 };
static struct Border verreqla2 = { 0,0, 2,1,1,3, verreqla3, NULL };
static struct Border verreqbo1 = { 0,0, 1,2,1,3, verreqla1, &verreqla2 };
static struct Border verreqla8 = { 0,0, 2,1,1,3, verreqla9, NULL };
static struct Border verreqbo2 = { 0,0, 1,2,1,3, verreqla7, &verreqla8 };
/* 870 verreqla4: b2_version goes behind the text (the asm computes the
   digits when it is assembled) */
#define VERTEXT "Blitz Basic 2 Version "
static char verreqla4[sizeof(VERTEXT) + 4] = VERTEXT;
static struct IntuiText verreqin3 = { 1,0,1, 64+16,30, NULL,
    (UBYTE *)"Release Version", NULL };
static struct IntuiText verreqin2 = { 1,0,1, 12,18, NULL,
    (UBYTE *)"(C)opyright 1995 - Acid Software", &verreqin3 };
static struct IntuiText verreqin1 = { 1,0,1, 36,6, NULL,
    (UBYTE *)verreqla4, &verreqin2 };
static struct IntuiText verreqin4 = { 1,0,1, 4,2, NULL,
    (UBYTE *)" OKEE DOKEE ", NULL };
static struct Gadget verreqga1 = { NULL, 92,44,104,12, 0,5,1,
    &verreqbo2, NULL, &verreqin4, 0, NULL, 1, NULL };
static struct Requester verreq = { NULL, 108,58,280,60, 0,0,
    &verreqga1, &verreqbo1, &verreqin1, 0, 0 };

static BOOL veropen;                    /* its window is open (#1008) */

void veropenreq(void)
{
    memcpy(verreqla4 + sizeof(VERTEXT) - 1, b2_version, 4);
    veropen = uiopen(&verreq);
}

void verwait(void)
{
    WORD gadget;

    while (veropen && (!uiinput(&gadget) || gadget != 1))
        ;
}
