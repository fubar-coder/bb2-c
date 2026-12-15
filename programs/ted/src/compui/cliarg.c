/*
 * cliarg.c - the CLI argument of the program (blitz2.s 15895-16015 menu9
 * and its layout argreq): the COMPILER menu's CLI ARGUMENT.
 */
#include "ted.h"
#include "compui.h"

/* ------------------------------------------------ the layout
 * Generated 1:1 from the asm data:
 * xxxboN/xxxlaN Border pairs + XY lists, xxxinN IntuiTexts, xxxgaN
 * Gadgets (Flags $80 SELECTED, $100 DISABLED; Activation 4 = ENDGADGET:
 * getinput closes the dialog), xxxsgN StringInfos. */

/* forward declarations */
static struct Requester argreq;
static struct Border argreqbo1;
static WORD argreqla1[6];
static struct Border argreqla2;
static WORD argreqla3[6];
static struct Border argreqbo2;
static WORD argreqla4[6];
static struct Border argreqla5;
static WORD argreqla6[6];
static struct Border argreqbo3;
static WORD argreqla9[6];
static struct Border argreqla10;
static WORD argreqla11[6];
static struct Border argreqbo4;
static WORD argreqla13[6];
static struct Border argreqla14;
static WORD argreqla15[6];
static struct IntuiText argreqin1;
static UBYTE argreqla7[15];
static struct IntuiText argreqin2;
static UBYTE argreqla12[5];
static struct IntuiText argreqin3;
static UBYTE argreqla16[9];
static struct Gadget argreqga1;
static struct StringInfo argreqsg1;
static struct Gadget argreqga2;
static struct Gadget argreqga3;

static struct Requester argreq = {NULL, 52, 42, 408, 56, 0, 0, (struct Gadget *)&argreqga1, (struct Border *)&argreqbo1, (struct IntuiText *)&argreqin1};
static struct Border argreqbo1 = {0, 0, 2, 1, 1, 3, (WORD *)argreqla1, (struct Border *)&argreqla2};
static WORD argreqla1[6] = {399, 20, 8, 20, 8, 31};
static struct Border argreqla2 = {0, 0, 1, 2, 1, 3, (WORD *)argreqla3, (struct Border *)&argreqbo2};
static WORD argreqla3[6] = {399, 21, 399, 31, 9, 31};
static struct Border argreqbo2 = {0, 0, 1, 2, 1, 3, (WORD *)argreqla4, (struct Border *)&argreqla5};
static WORD argreqla4[6] = {407, 0, 0, 0, 0, 55};
static struct Border argreqla5 = {0, 0, 2, 1, 1, 3, (WORD *)argreqla6, NULL};
static WORD argreqla6[6] = {407, 1, 407, 55, 1, 55};
static struct Border argreqbo3 = {0, 0, 1, 2, 1, 3, (WORD *)argreqla9, (struct Border *)&argreqla10};
static WORD argreqla9[6] = {39, 0, 0, 0, 0, 11};
static struct Border argreqla10 = {0, 0, 2, 1, 1, 3, (WORD *)argreqla11, NULL};
static WORD argreqla11[6] = {39, 1, 39, 11, 1, 11};
static struct Border argreqbo4 = {0, 0, 1, 2, 1, 3, (WORD *)argreqla13, (struct Border *)&argreqla14};
static WORD argreqla13[6] = {71, 0, 0, 0, 0, 11};
static struct Border argreqla14 = {0, 0, 2, 1, 1, 3, (WORD *)argreqla15, NULL};
static WORD argreqla15[6] = {71, 1, 71, 11, 1, 11};
static struct IntuiText argreqin1 = {1, 0, 1, 12, 6, NULL, (UBYTE *)argreqla7, NULL};
static UBYTE argreqla7[15] = "CLI Arguement:";
static struct IntuiText argreqin2 = {1, 0, 1, 4, 2, NULL, (UBYTE *)argreqla12, NULL};
static UBYTE argreqla12[5] = " OK ";
static struct IntuiText argreqin3 = {1, 0, 1, 4, 2, NULL, (UBYTE *)argreqla16, NULL};
static UBYTE argreqla16[9] = " CANCEL ";
static struct Gadget argreqga1 = {(struct Gadget *)&argreqga2, 12, 22, 384, 8, 0, 5, 4, NULL, NULL, NULL, 0, (APTR)&argreqsg1, 1, NULL};
static struct StringInfo argreqsg1 = {NULL, (UBYTE *)undobuffer, 0, 128, 0, 0, 0, 0, 0, 0, NULL, 0, NULL};
static struct Gadget argreqga2 = {(struct Gadget *)&argreqga3, 8, 40, 40, 12, 0, 5, 1, (APTR)&argreqbo3, NULL, (struct IntuiText *)&argreqin2, 0, NULL, 2, NULL};
static struct Gadget argreqga3 = {NULL, 328, 40, 72, 12, 0, 5, 1, (APTR)&argreqbo4, NULL, (struct IntuiText *)&argreqin3, 0, NULL, 3, NULL};

/* ------------------------------------------------ the dialog */

/* blitz2.s:15979 menu9 - CLI ARGUEMENT; its string gadget writes into the
   copy of the options */
B2STATUS cliarg(void)
{
    struct b2options o = *b2_options(tedb2);
    WORD gadget;

    argreqsg1.Buffer = o.cliarg;
    if (!uiopen(&argreq))               /* fixed (#1008) */
        return B2_OK;
    actgad(&argreqga1);
    for (;;) {
        if (!uiinput(&gadget))
            continue;
        if (gadget == 1 || gadget == 2)
            return b2_setoptions(tedb2, &o, 0);
        if (gadget == 3)
            return B2_OK;               /* cancel */
    }
}
