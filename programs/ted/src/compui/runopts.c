/*
 * runopts.c - the runtime error options (blitz2.s:4577 runerropts, layout
 * options2.src.new): opened by RUNTIME ERRORS of the Compiler Options.
 *
 * The gadgets: optreq2ga1 autorun, ga2 intcheck, ga3 asmcheck, ga4
 * ovfcheck, ga5 the button of warnings.
 * The warnings setting (change compiler-warnings, design D5) is the word at
 * .xtra +24, where the Flags of the original's hidden optreq2ga5 are saved.
 * It is kept as loaded until the user changes it (then one of the three
 * WARNOPT_* values), so an untouched .xtra is saved byte-identical.
 */
#include <string.h>
#include "ted.h"
#include "compui.h"

/* ------------------------------------------------ the layout
 * Generated 1:1 from the asm data:
 * xxxboN/xxxlaN Border pairs + XY lists, xxxinN IntuiTexts, xxxgaN
 * Gadgets (Flags $80 SELECTED, $100 DISABLED; Activation 4 = ENDGADGET:
 * getinput closes the dialog), xxxsgN StringInfos.  Not here: the
 * hidden gadgets optreq2ga6-7, in the asm the storage of their options. */

/* forward declarations */
static struct Requester optreq2;
static struct Border optreq2bo1;
static WORD optreq2la1[6];
static struct Border optreq2la2;
static WORD optreq2la3[6];
static struct Border optreq2bo2;
static WORD optreq2la4[6];
static struct Border optreq2la5;
static WORD optreq2la6[6];
static struct Border optreq2bo3;
static WORD optreq2la15[6];
static struct Border optreq2la16;
static WORD optreq2la17[6];
static struct Border optreq2bo4;
static WORD optreq2la19[6];
static struct Border optreq2la20;
static WORD optreq2la21[6];
static struct Border optreq2bo5;
static WORD optreq2la23[6];
static struct Border optreq2la24;
static WORD optreq2la25[6];
static struct Border optreq2bo6;
static WORD optreq2la27[6];
static struct Border optreq2la28;
static WORD optreq2la29[6];
static struct Border optreq2bo7;
static WORD optreq2la31[6];
static struct Border optreq2la32;
static WORD optreq2la33[6];
static struct Border optreq2bo10;
static WORD optreq2la43[6];
static struct Border optreq2la44;
static WORD optreq2la45[6];
static struct Border optreq2bo11;
static WORD optreq2la47[6];
static struct Border optreq2la48;
static WORD optreq2la49[6];
static struct IntuiText optreq2in1;
static UBYTE optreq2la7[22];
static struct IntuiText optreq2in2;
static UBYTE optreq2la8[10];
static struct IntuiText optreq2in3;
static UBYTE optreq2la9[19];
static struct IntuiText optreq2in4;
static UBYTE optreq2la10[20];
static struct IntuiText optreq2in5;
static UBYTE optreq2la11[19];
static struct IntuiText optreq2in6;
static UBYTE optreq2la12[10];
static struct IntuiText optreq2in9;
static UBYTE optreq2la18[3];
static struct IntuiText optreq2in10;
static UBYTE optreq2la22[3];
static struct IntuiText optreq2in11;
static UBYTE optreq2la26[3];
static struct IntuiText optreq2in12;
static UBYTE optreq2la30[3];
static struct IntuiText optreq2in13;
static UBYTE optreq2la34[7];
static struct IntuiText optreq2in16;
static UBYTE optreq2la46[5];
static struct IntuiText optreq2in17;
static UBYTE optreq2la50[9];
static struct Gadget optreq2ga1;
static struct Gadget optreq2ga2;
static struct Gadget optreq2ga3;
static struct Gadget optreq2ga4;
static struct Gadget optreq2ga5;
static struct Gadget optreq2ga8;
static struct Gadget optreq2ga9;

static struct Requester optreq2 = {NULL, 276, 10, 240, 132, 0, 0, (struct Gadget *)&optreq2ga1, (struct Border *)&optreq2bo1, (struct IntuiText *)&optreq2in1};
static struct Border optreq2bo1 = {0, 0, 1, 2, 1, 3, (WORD *)optreq2la1, (struct Border *)&optreq2la2};
static WORD optreq2la1[6] = {231, 20, 8, 20, 8, 111};
static struct Border optreq2la2 = {0, 0, 2, 1, 1, 3, (WORD *)optreq2la3, (struct Border *)&optreq2bo2};
static WORD optreq2la3[6] = {231, 21, 231, 111, 9, 111};
static struct Border optreq2bo2 = {0, 0, 1, 2, 1, 3, (WORD *)optreq2la4, (struct Border *)&optreq2la5};
static WORD optreq2la4[6] = {239, 0, 0, 0, 0, 131};
static struct Border optreq2la5 = {0, 0, 2, 1, 1, 3, (WORD *)optreq2la6, NULL};
static WORD optreq2la6[6] = {239, 1, 239, 131, 1, 131};
static struct Border optreq2bo3 = {0, 0, 1, 2, 1, 3, (WORD *)optreq2la15, (struct Border *)&optreq2la16};
static WORD optreq2la15[6] = {23, 0, 0, 0, 0, 11};
static struct Border optreq2la16 = {0, 0, 2, 1, 1, 3, (WORD *)optreq2la17, NULL};
static WORD optreq2la17[6] = {23, 1, 23, 11, 1, 11};
static struct Border optreq2bo4 = {0, 0, 1, 2, 1, 3, (WORD *)optreq2la19, (struct Border *)&optreq2la20};
static WORD optreq2la19[6] = {23, 0, 0, 0, 0, 11};
static struct Border optreq2la20 = {0, 0, 2, 1, 1, 3, (WORD *)optreq2la21, NULL};
static WORD optreq2la21[6] = {23, 1, 23, 11, 1, 11};
static struct Border optreq2bo5 = {0, 0, 1, 2, 1, 3, (WORD *)optreq2la23, (struct Border *)&optreq2la24};
static WORD optreq2la23[6] = {23, 0, 0, 0, 0, 11};
static struct Border optreq2la24 = {0, 0, 2, 1, 1, 3, (WORD *)optreq2la25, NULL};
static WORD optreq2la25[6] = {23, 1, 23, 11, 1, 11};
static struct Border optreq2bo6 = {0, 0, 1, 2, 1, 3, (WORD *)optreq2la27, (struct Border *)&optreq2la28};
static WORD optreq2la27[6] = {23, 0, 0, 0, 0, 11};
static struct Border optreq2la28 = {0, 0, 2, 1, 1, 3, (WORD *)optreq2la29, NULL};
static WORD optreq2la29[6] = {23, 1, 23, 11, 1, 11};
static struct Border optreq2bo7 = {0, 0, 1, 2, 1, 3, (WORD *)optreq2la31, (struct Border *)&optreq2la32};
static WORD optreq2la31[6] = {55, 0, 0, 0, 0, 11};      /* the warnings button: 56 wide */
static struct Border optreq2la32 = {0, 0, 2, 1, 1, 3, (WORD *)optreq2la33, NULL};
static WORD optreq2la33[6] = {55, 1, 55, 11, 1, 11};
static struct Border optreq2bo10 = {0, 0, 1, 2, 1, 3, (WORD *)optreq2la43, (struct Border *)&optreq2la44};
static WORD optreq2la43[6] = {39, 0, 0, 0, 0, 11};
static struct Border optreq2la44 = {0, 0, 2, 1, 1, 3, (WORD *)optreq2la45, NULL};
static WORD optreq2la45[6] = {39, 1, 39, 11, 1, 11};
static struct Border optreq2bo11 = {0, 0, 1, 2, 1, 3, (WORD *)optreq2la47, (struct Border *)&optreq2la48};
static WORD optreq2la47[6] = {71, 0, 0, 0, 0, 11};
static struct Border optreq2la48 = {0, 0, 2, 1, 1, 3, (WORD *)optreq2la49, NULL};
static WORD optreq2la49[6] = {71, 1, 71, 11, 1, 11};
static struct IntuiText optreq2in1 = {1, 0, 1, 12, 6, NULL, (UBYTE *)optreq2la7, (struct IntuiText *)&optreq2in2};
static UBYTE optreq2la7[22] = "Runtime Error Options";
static struct IntuiText optreq2in2 = {1, 0, 1, 20, 26, NULL, (UBYTE *)optreq2la8, (struct IntuiText *)&optreq2in3};
static UBYTE optreq2la8[10] = "AUTO RUN:";
static struct IntuiText optreq2in3 = {1, 0, 1, 20, 38, NULL, (UBYTE *)optreq2la9, (struct IntuiText *)&optreq2in4};
static UBYTE optreq2la9[19] = "INTERUPT CHECKING:";
static struct IntuiText optreq2in4 = {1, 0, 1, 20, 50, NULL, (UBYTE *)optreq2la10, (struct IntuiText *)&optreq2in5};
static UBYTE optreq2la10[20] = "ASSEMBLER CHECKING:";
static struct IntuiText optreq2in5 = {1, 0, 1, 20, 62, NULL, (UBYTE *)optreq2la11, (struct IntuiText *)&optreq2in6};
static UBYTE optreq2la11[19] = "OVERFLOW CHECKING:";
static struct IntuiText optreq2in6 = {1, 0, 1, 20, 74, NULL, (UBYTE *)optreq2la12, NULL};
static UBYTE optreq2la12[10] = "WARNINGS:";
static struct IntuiText optreq2in9 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreq2la18, NULL};
static UBYTE optreq2la18[3] = "  ";
static struct IntuiText optreq2in10 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreq2la22, NULL};
static UBYTE optreq2la22[3] = "  ";
static struct IntuiText optreq2in11 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreq2la26, NULL};
static UBYTE optreq2la26[3] = "  ";
static struct IntuiText optreq2in12 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreq2la30, NULL};
static UBYTE optreq2la30[3] = "  ";
static struct IntuiText optreq2in13 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreq2la34, NULL};
static UBYTE optreq2la34[7] = "  ON  ";    /* warnopt_text */
static struct IntuiText optreq2in16 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreq2la46, NULL};
static UBYTE optreq2la46[5] = " OK ";
static struct IntuiText optreq2in17 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreq2la50, NULL};
static UBYTE optreq2la50[9] = " CANCEL ";
static struct Gadget optreq2ga1 = {(struct Gadget *)&optreq2ga2, 200, 24, 24, 12, 128, 257, 1, (APTR)&optreq2bo3, NULL, (struct IntuiText *)&optreq2in9, 0, NULL, 1, NULL};
static struct Gadget optreq2ga2 = {(struct Gadget *)&optreq2ga3, 200, 36, 24, 12, 128, 257, 1, (APTR)&optreq2bo4, NULL, (struct IntuiText *)&optreq2in10, 0, NULL, 2, NULL};
static struct Gadget optreq2ga3 = {(struct Gadget *)&optreq2ga4, 200, 48, 24, 12, 0, 257, 1, (APTR)&optreq2bo5, NULL, (struct IntuiText *)&optreq2in11, 0, NULL, 3, NULL};
static struct Gadget optreq2ga4 = {(struct Gadget *)&optreq2ga5, 200, 60, 24, 12, 0, 257, 1, (APTR)&optreq2bo6, NULL, (struct IntuiText *)&optreq2in12, 0, NULL, 4, NULL};
/* the warnings button (design D5 of the change compiler-warnings): a
   RELVERIFY button, no toggle, its setting b2options.warnings; the original's
   hidden toggle had Next ga6, 200, 24 wide, Flags 128, Activation 257 */
static struct Gadget optreq2ga5 = {(struct Gadget *)&optreq2ga8, 168, 72, 56, 12, 0, 1, 1, (APTR)&optreq2bo7, NULL, (struct IntuiText *)&optreq2in13, 0, NULL, 5, NULL};
static struct Gadget optreq2ga8 = {(struct Gadget *)&optreq2ga9, 8, 116, 40, 12, 0, 5, 1, (APTR)&optreq2bo10, NULL, (struct IntuiText *)&optreq2in16, 0, NULL, 8, NULL};
static struct Gadget optreq2ga9 = {NULL, 160, 116, 72, 12, 0, 5, 1, (APTR)&optreq2bo11, NULL, (struct IntuiText *)&optreq2in17, 0, NULL, 9, NULL};

/* ------------------------------------------------ the dialog */

/* the button's text for a setting */
static void warnopt_text(UWORD warnings)
{
    const char *t = !(warnings & WARNOPT_ON) ? "  OFF "
                    : (warnings & WARNOPT_ERRORS) == WARNOPT_ERRORS ? "ERRORS" : "  ON  ";

    memcpy(optreq2la34, t, sizeof optreq2la34);
}

/* the button was hit, off -> on -> errors -> off: sets the text and returns
   the new setting */
static UWORD warnopt_step(UWORD warnings)
{
    if (!(warnings & WARNOPT_ON))
        warnings = WARNOPT_ON;
    else if ((warnings & WARNOPT_ERRORS) == WARNOPT_ERRORS)
        warnings = WARNOPT_OFF;
    else
        warnings = WARNOPT_ERRORS;
    warnopt_text(warnings);
    return warnings;
}

/* blitz2.s:4577 runerropts - o: the copy of the options that the
   Compiler Options edit */
void runerropts(struct b2options *o)
{
    UWORD warnings = o->warnings;
    WORD id;

    optreq2ga1.Flags = o->autorun;
    optreq2ga2.Flags = o->intcheck;
    optreq2ga3.Flags = o->asmcheck;
    optreq2ga4.Flags = o->ovfcheck;
    warnopt_text(warnings);
    if (!uiopen(&optreq2))              /* Fixed (#1008) */
        return;
    for (;;) {
        if (!uiinput(&id))
            continue;
        if (id == 5) {                  /* the warnings button: step it */
            warnings = warnopt_step(warnings);
            refgads(&optreq2ga5, 1);
            continue;
        }
        if ((UWORD)id < 8)
            continue;
        break;
    }
    if (id != 8)
        return;                         /* cancel: the options stay */
    o->autorun = optreq2ga1.Flags;
    o->intcheck = optreq2ga2.Flags;
    o->asmcheck = optreq2ga3.Flags;
    o->ovfcheck = optreq2ga4.Flags;
    o->warnings = warnings;
}
