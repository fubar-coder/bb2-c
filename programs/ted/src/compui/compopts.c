/*
 * compopts.c - the Compiler Options (blitz2.s 15456-15731 menu4 and its
 * layout, options.src): the COMPILER menu's COMPILER OPTIONS.
 *
 * The dialog edits a copy of the options (compui.h).  The gadgets are filled
 * from it before the window opens and read back when it has closed:
 *   optreqga1..6 bufsize                optreqga15 smallest
 *   optreqga9    icon, its low byte     optreqga16 debuginfo
 *   optreqga10   runerrors (hit and on: the runtime options, runopts.c)
 * The string gadgets of the residents (27, 28) write into the copy
 * themselves; the library maximums (7, 8) are set in the compiler at once
 * and stay after CANCEL.
 * DIFF: in the asm the gadgets' Flags and LongInts are the options.
 */
#include <string.h>
#include <proto/exec.h>
#include "ted.h"
#include "compui.h"

/* ------------------------------------------------ the arrow images */

/* uparrow / downarrow: 2 planes of 16x8 each, contiguous (arrowf) */
static const UWORD uparrow[32] = {
    0xffff, 0x8000, 0x8180, 0x83c0, 0x87e0, 0x8ff0, 0x8000, 0x8000,
    0x0000, 0x0001, 0x0181, 0x03c1, 0x07e1, 0x0ff1, 0x0001, 0xffff,
    /* downarrow */
    0xffff, 0x8000, 0x8ff0, 0x87e0, 0x83c0, 0x8180, 0x8000, 0x8000,
    0x0000, 0x0001, 0x0ff1, 0x07e1, 0x03c1, 0x0181, 0x0001, 0x7fff,
};
#define downarrow (&uparrow[16])
#define arrowsize sizeof(uparrow)       /* arrowf-uparrow = 64 */

static struct Image upimage   = {0, 0, 16, 8, 2, NULL, 3, 0, NULL};
static struct Image downimage = {0, 0, 16, 8, 2, NULL, 3, 0, NULL};
#define uimageloc (upimage.ImageData)
#define dimageloc (downimage.ImageData)

/* options.src optreqprep - chip mem copy of the arrow images.
   Fixed (#8): FALSE if the AllocMem fails (options.src copies to the
   unchecked result, address 0) */
BOOL optreqprep(void)
{
    UBYTE *m = AllocMem(arrowsize, MEMF_CHIP);
    uimageloc = (UWORD *)m;
    if (!m)
        return FALSE;
    dimageloc = (UWORD *)(m + arrowsize / 2);
    CopyMem((APTR)uparrow, m, arrowsize);
    return TRUE;
}

/* options.src optreqdone (Fixed (#8): nothing to free after a failed
   optreqprep) */
void optreqdone(void)
{
    if (uimageloc)
        FreeMem(uimageloc, arrowsize);
}

/* ------------------------------------------------ the layout (options.src)
 * Generated 1:1 from the asm data:
 * xxxboN/xxxlaN Border pairs + XY lists, xxxinN IntuiTexts, xxxgaN
 * Gadgets (Flags $80 SELECTED, $100 DISABLED; Activation 4 = ENDGADGET:
 * getinput closes the dialog), xxxsgN StringInfos.  Not here: what
 * the dialog does not show - the hidden gadgets optreqga11-14, in the asm
 * the storage of their options, and the texts the asm does not use either
 * (optreqin4-7, 36, 37). */

/* forward declarations */
static struct Requester optreq;
static struct Border optreqbo1;
static WORD optreqla1[6];
static struct Border optreqla2;
static WORD optreqla3[6];
static struct Border optreqbo2;
static WORD optreqla4[6];
static struct Border optreqla5;
static WORD optreqla6[6];
static struct Border optreqbo3;
static WORD optreqla7[6];
static struct Border optreqla8;
static WORD optreqla9[6];
static struct Border optreqbo4;
static WORD optreqla10[6];
static struct Border optreqla11;
static WORD optreqla12[6];
static struct Border optreqbo5;
static WORD optreqla13[6];
static struct Border optreqla14;
static WORD optreqla15[6];
static struct Border optreqbo6;
static WORD optreqla16[6];
static struct Border optreqla17;
static WORD optreqla18[6];
static struct Border optreqbo7;
static WORD optreqla19[6];
static struct Border optreqla20;
static WORD optreqla21[6];
static struct Border optreqbo8;
static WORD optreqla22[6];
static struct Border optreqla23;
static WORD optreqla24[6];
static struct Border optreqbo9;
static WORD optreqla25[6];
static struct Border optreqla26;
static WORD optreqla27[6];
static struct Border optreqbo10;
static WORD optreqla28[6];
static struct Border optreqla29;
static WORD optreqla30[6];
static struct Border optreqbo11;
static WORD optreqla56[6];
static struct Border optreqla57;
static WORD optreqla58[6];
static struct Border optreqbo12;
static WORD optreqla60[6];
static struct Border optreqla61;
static WORD optreqla62[6];
static struct Border optreqbo17;
static WORD optreqla80[6];
static struct Border optreqla81;
static WORD optreqla82[6];
static struct Border optreqbo18;
static WORD optreqla84[6];
static struct Border optreqla85;
static WORD optreqla86[6];
static struct Border optreqbo19;
static WORD optreqla88[6];
static struct Border optreqla89;
static WORD optreqla90[6];
static struct Border optreqbo20;
static WORD optreqla92[6];
static struct Border optreqla93;
static WORD optreqla94[6];
static struct Border optreqbo21;
static WORD optreqla96[6];
static struct Border optreqla97;
static WORD optreqla98[6];
static struct Border optreqbo22;
static WORD optreqla100[6];
static struct Border optreqla101;
static WORD optreqla102[6];
static struct IntuiText optreqin1;
static UBYTE optreqla31[31];
static struct IntuiText optreqin2;
static UBYTE optreqla32[35];
static struct IntuiText optreqin3;
static UBYTE optreqla33[26];
static struct IntuiText optreqin8;
static UBYTE optreqla38[20];
static struct IntuiText optreqin9;
static UBYTE optreqla39[40];
static struct IntuiText optreqin10;
static UBYTE optreqla40[15];
static struct IntuiText optreqin11;
static UBYTE optreqla41[13];
static struct IntuiText optreqin12;
static UBYTE optreqla42[15];
static struct IntuiText optreqin13;
static UBYTE optreqla43[13];
static struct IntuiText optreqin14;
static UBYTE optreqla44[14];
static struct IntuiText optreqin15;
static UBYTE optreqla45[15];
static struct IntuiText optreqin16;
static UBYTE optreqla46[16];
static struct IntuiText optreqin17;
static UBYTE optreqla47[9];
static struct IntuiText optreqin18;
static UBYTE optreqla59[3];
static struct IntuiText optreqin19;
static UBYTE optreqla63[3];
static struct IntuiText optreqin24;
static UBYTE optreqla83[3];
static struct IntuiText optreqin25;
static UBYTE optreqla87[3];
static struct IntuiText optreqin26;
static UBYTE optreqla91[5];
static struct IntuiText optreqin27;
static UBYTE optreqla95[14];
static struct IntuiText optreqin28;
static UBYTE optreqla99[20];
static struct IntuiText optreqin29;
static UBYTE optreqla103[9];
static struct IntuiText optreqin34;
static UBYTE optreqla108[15];
static struct IntuiText optreqin35;
static UBYTE optreqla109[15];
static struct Gadget optreqga1;
static struct StringInfo optreqsg1;
static UBYTE optreqla48[12];
static struct Gadget optreqga2;
static struct StringInfo optreqsg2;
static UBYTE optreqla49[12];
static struct Gadget optreqga3;
static struct StringInfo optreqsg3;
static UBYTE optreqla50[12];
static struct Gadget optreqga4;
static struct StringInfo optreqsg4;
static UBYTE optreqla51[12];
static struct Gadget optreqga5;
static struct StringInfo optreqsg5;
static UBYTE optreqla52[12];
static struct Gadget optreqga6;
static struct StringInfo optreqsg6;
static UBYTE optreqla53[12];
static struct Gadget optreqga7;
static struct StringInfo optreqsg7;
static UBYTE optreqla54[12];
static struct Gadget optreqga8;
static struct StringInfo optreqsg8;
static UBYTE optreqla55[12];
static struct Gadget optreqga9;
static struct Gadget optreqga10;
static struct Gadget optreqga15;
static struct Gadget optreqga16;
static struct Gadget optreqga17;
static struct Gadget optreqga18;
static struct Gadget optreqga19;
static struct Gadget optreqga20;
static struct Gadget optreqga21;
static struct Gadget optreqga22;
static struct Gadget optreqga23;
static struct Gadget optreqga24;
static struct Gadget optreqga25;
static struct Gadget optreqga26;
static struct Gadget optreqga27;
static struct StringInfo optreqsgz;
static struct Gadget optreqga28;
static struct StringInfo optreqsgy;

static struct Requester optreq = {NULL, 44, 2, 424, 172, 0, 0, (struct Gadget *)&optreqga1, (struct Border *)&optreqbo1, (struct IntuiText *)&optreqin1};
static struct Border optreqbo1 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla1, (struct Border *)&optreqla2};
static WORD optreqla1[6] = {199, 76, 136, 76, 136, 87};
static struct Border optreqla2 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla3, (struct Border *)&optreqbo2};
static WORD optreqla3[6] = {199, 77, 199, 87, 137, 87};
static struct Border optreqbo2 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla4, (struct Border *)&optreqla5};
static WORD optreqla4[6] = {407, 76, 344, 76, 344, 87};
static struct Border optreqla5 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla6, (struct Border *)&optreqbo3};
static WORD optreqla6[6] = {407, 77, 407, 87, 345, 87};
static struct Border optreqbo3 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla7, (struct Border *)&optreqla8};
static WORD optreqla7[6] = {199, 88, 136, 88, 136, 99};
static struct Border optreqla8 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla9, (struct Border *)&optreqbo4};
static WORD optreqla9[6] = {199, 89, 199, 99, 137, 99};
static struct Border optreqbo4 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla10, (struct Border *)&optreqla11};
static WORD optreqla10[6] = {407, 88, 344, 88, 344, 99};
static struct Border optreqla11 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla12, (struct Border *)&optreqbo5};
static WORD optreqla12[6] = {407, 89, 407, 99, 345, 99};
static struct Border optreqbo5 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla13, (struct Border *)&optreqla14};
static WORD optreqla13[6] = {199, 100, 136, 100, 136, 111};
static struct Border optreqla14 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla15, (struct Border *)&optreqbo6};
static WORD optreqla15[6] = {199, 101, 199, 111, 137, 111};
static struct Border optreqbo6 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla16, (struct Border *)&optreqla17};
static WORD optreqla16[6] = {407, 100, 344, 100, 344, 111};
static struct Border optreqla17 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla18, (struct Border *)&optreqbo7};
static WORD optreqla18[6] = {407, 101, 407, 111, 345, 111};
static struct Border optreqbo7 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla19, (struct Border *)&optreqla20};
static WORD optreqla19[6] = {199, 128, 16, 128, 16, 147};
static struct Border optreqla20 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla21, (struct Border *)&optreqbo8};
static WORD optreqla21[6] = {199, 129, 199, 147, 17, 147};
static struct Border optreqbo8 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla22, (struct Border *)&optreqla23};
static WORD optreqla22[6] = {407, 128, 216, 128, 216, 147};
static struct Border optreqla23 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla24, (struct Border *)&optreqbo9};
static WORD optreqla24[6] = {407, 129, 407, 147, 217, 147};
static struct Border optreqbo9 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla25, (struct Border *)&optreqla26};
static WORD optreqla25[6] = {415, 20, 8, 20, 8, 151};
static struct Border optreqla26 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla27, (struct Border *)&optreqbo10};
static WORD optreqla27[6] = {415, 21, 415, 151, 9, 151};
static struct Border optreqbo10 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla28, (struct Border *)&optreqla29};
static WORD optreqla28[6] = {423, 0, 0, 0, 0, 171};
static struct Border optreqla29 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla30, NULL};
static WORD optreqla30[6] = {423, 1, 423, 171, 1, 171};
static struct Border optreqbo11 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla56, (struct Border *)&optreqla57};
static WORD optreqla56[6] = {23, 0, 0, 0, 0, 11};
static struct Border optreqla57 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla58, NULL};
static WORD optreqla58[6] = {23, 1, 23, 11, 1, 11};
static struct Border optreqbo12 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla60, (struct Border *)&optreqla61};
static WORD optreqla60[6] = {23, 0, 0, 0, 0, 11};
static struct Border optreqla61 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla62, NULL};
static WORD optreqla62[6] = {23, 1, 23, 11, 1, 11};
static struct Border optreqbo17 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla80, (struct Border *)&optreqla81};
static WORD optreqla80[6] = {23, 0, 0, 0, 0, 11};
static struct Border optreqla81 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla82, NULL};
static WORD optreqla82[6] = {23, 1, 23, 11, 1, 11};
static struct Border optreqbo18 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla84, (struct Border *)&optreqla85};
static WORD optreqla84[6] = {23, 0, 0, 0, 0, 11};
static struct Border optreqla85 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla86, NULL};
static WORD optreqla86[6] = {23, 1, 23, 11, 1, 11};
static struct Border optreqbo19 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla88, (struct Border *)&optreqla89};
static WORD optreqla88[6] = {39, 0, 0, 0, 0, 11};
static struct Border optreqla89 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla90, NULL};
static WORD optreqla90[6] = {39, 1, 39, 11, 1, 11};
static struct Border optreqbo20 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla92, (struct Border *)&optreqla93};
static WORD optreqla92[6] = {111, 0, 0, 0, 0, 11};
static struct Border optreqla93 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla94, NULL};
static WORD optreqla94[6] = {111, 1, 111, 11, 1, 11};
static struct Border optreqbo21 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla96, (struct Border *)&optreqla97};
static WORD optreqla96[6] = {159, 0, 0, 0, 0, 11};
static struct Border optreqla97 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla98, NULL};
static WORD optreqla98[6] = {159, 1, 159, 11, 1, 11};
static struct Border optreqbo22 = {0, 0, 1, 2, 1, 3, (WORD *)optreqla100, (struct Border *)&optreqla101};
static WORD optreqla100[6] = {71, 0, 0, 0, 0, 11};
static struct Border optreqla101 = {0, 0, 2, 1, 1, 3, (WORD *)optreqla102, NULL};
static WORD optreqla102[6] = {71, 1, 71, 11, 1, 11};
static struct IntuiText optreqin1 = {1, 0, 1, 84, 6, NULL, (UBYTE *)optreqla31, (struct IntuiText *)&optreqin2};
static UBYTE optreqla31[31] = "BLITZ BASIC 2 COMPILER OPTIONS";
static struct IntuiText optreqin2 = {1, 0, 1, 20, 26, NULL, (UBYTE *)optreqla32, (struct IntuiText *)&optreqin3};
static UBYTE optreqla32[35] = "Create Icons for Executable Files:";
static struct IntuiText optreqin3 = {1, 0, 1, 20, 38, NULL, (UBYTE *)optreqla33, (struct IntuiText *)&optreqin8};
static UBYTE optreqla33[26] = "Runtime Error Debugger...";
static struct IntuiText optreqin8 = {1, 0, 1, 20, 50, NULL, (UBYTE *)optreqla38, (struct IntuiText *)&optreqin9};
static UBYTE optreqla38[20] = "Make Smallest Code:";
static struct IntuiText optreqin9 = {1, 0, 1, 20, 62, NULL, (UBYTE *)optreqla39, (struct IntuiText *)&optreqin10};
static UBYTE optreqla39[40] = "Create Debug Info for Executable Files:";
static struct IntuiText optreqin10 = {1, 0, 1, 20, 78, NULL, (UBYTE *)optreqla40, (struct IntuiText *)&optreqin11};
static UBYTE optreqla40[15] = "Object Buffer:";
static struct IntuiText optreqin11 = {1, 0, 1, 212, 78, NULL, (UBYTE *)optreqla41, (struct IntuiText *)&optreqin12};
static UBYTE optreqla41[13] = "Libs Buffer:";
static struct IntuiText optreqin12 = {1, 0, 1, 20, 90, NULL, (UBYTE *)optreqla42, (struct IntuiText *)&optreqin13};
static UBYTE optreqla42[15] = "System Buffer:";
static struct IntuiText optreqin13 = {1, 0, 1, 212, 90, NULL, (UBYTE *)optreqla43, (struct IntuiText *)&optreqin14};
static UBYTE optreqla43[13] = "Data Buffer:";
static struct IntuiText optreqin14 = {1, 0, 1, 20, 102, NULL, (UBYTE *)optreqla44, (struct IntuiText *)&optreqin15};
static UBYTE optreqla44[14] = "Macro Buffer:";
static struct IntuiText optreqin15 = {1, 0, 1, 212, 102, NULL, (UBYTE *)optreqla45, (struct IntuiText *)&optreqin16};
static UBYTE optreqla45[15] = "String Buffer:";
static struct IntuiText optreqin16 = {1, 0, 1, 76-24, 118, NULL, (UBYTE *)optreqla46, (struct IntuiText *)&optreqin17};
static UBYTE optreqla46[16] = "Object Maximums";
static struct IntuiText optreqin17 = {1, 0, 1, 268, 118, NULL, (UBYTE *)optreqla47, NULL};
static UBYTE optreqla47[9] = "Resident";
static struct IntuiText optreqin18 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreqla59, NULL};
static UBYTE optreqla59[3] = "  ";
static struct IntuiText optreqin19 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreqla63, NULL};
static UBYTE optreqla63[3] = "  ";
static struct IntuiText optreqin24 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreqla83, NULL};
static UBYTE optreqla83[3] = "  ";
static struct IntuiText optreqin25 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreqla87, NULL};
static UBYTE optreqla87[3] = "  ";
static struct IntuiText optreqin26 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreqla91, NULL};
static UBYTE optreqla91[5] = " OK ";
static struct IntuiText optreqin27 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreqla95, NULL};
static UBYTE optreqla95[14] = " COMPILE/RUN ";
static struct IntuiText optreqin28 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreqla99, NULL};
static UBYTE optreqla99[20] = " CREATE EXECUTABLE ";
static struct IntuiText optreqin29 = {1, 0, 1, 4, 2, NULL, (UBYTE *)optreqla103, NULL};
static UBYTE optreqla103[9] = " CANCEL ";
static struct IntuiText optreqin34 = {1, 0, 1, 0, 0, NULL, (UBYTE *)optreqla108, NULL};
static UBYTE optreqla108[15] = "              ";
static struct IntuiText optreqin35 = {1, 0, 1, 0, 0, NULL, (UBYTE *)optreqla109, NULL};
static UBYTE optreqla109[15] = "              ";
static struct Gadget optreqga1 = {(struct Gadget *)&optreqga2, 140, 78, 56, 8, 0, 2050, 4, NULL, NULL, NULL, 0, (APTR)&optreqsg1, 1, NULL};
static struct StringInfo optreqsg1 = {(UBYTE *)optreqla48, (UBYTE *)undobuffer, 0, 12, 0, 0, 0, 0, 0, 0, NULL, 16384, NULL};
static UBYTE optreqla48[12] = "16384";
static struct Gadget optreqga2 = {(struct Gadget *)&optreqga3, 348, 78, 56, 8, 0, 2050, 4, NULL, NULL, NULL, 0, (APTR)&optreqsg2, 2, NULL};
static struct StringInfo optreqsg2 = {(UBYTE *)optreqla49, (UBYTE *)undobuffer, 0, 12, 0, 0, 0, 0, 0, 0, NULL, 32768, NULL};
static UBYTE optreqla49[12] = "16384";
static struct Gadget optreqga3 = {(struct Gadget *)&optreqga4, 140, 90, 56, 8, 0, 2050, 4, NULL, NULL, NULL, 0, (APTR)&optreqsg3, 3, NULL};
static struct StringInfo optreqsg3 = {(UBYTE *)optreqla50, (UBYTE *)undobuffer, 0, 12, 0, 0, 0, 0, 0, 0, NULL, 4096, NULL};
static UBYTE optreqla50[12] = "4096";
static struct Gadget optreqga4 = {(struct Gadget *)&optreqga5, 348, 90, 56, 8, 0, 2050, 4, NULL, NULL, NULL, 0, (APTR)&optreqsg4, 4, NULL};
static struct StringInfo optreqsg4 = {(UBYTE *)optreqla51, (UBYTE *)undobuffer, 0, 12, 0, 0, 0, 0, 0, 0, NULL, 4096, NULL};
static UBYTE optreqla51[12] = "4096";
static struct Gadget optreqga5 = {(struct Gadget *)&optreqga6, 140, 102, 56, 8, 0, 2050, 4, NULL, NULL, NULL, 0, (APTR)&optreqsg5, 5, NULL};
static struct StringInfo optreqsg5 = {(UBYTE *)optreqla52, (UBYTE *)undobuffer, 0, 12, 0, 0, 0, 0, 0, 0, NULL, 8192, NULL};
static UBYTE optreqla52[12] = "8192";
static struct Gadget optreqga6 = {(struct Gadget *)&optreqga7, 348, 102, 56, 8, 0, 2050, 4, NULL, NULL, NULL, 0, (APTR)&optreqsg6, 6, NULL};
static struct StringInfo optreqsg6 = {(UBYTE *)optreqla53, (UBYTE *)undobuffer, 0, 12, 0, 0, 0, 0, 0, 0, NULL, 10240, NULL};
static UBYTE optreqla53[12] = "10240";
static struct Gadget optreqga7 = {(struct Gadget *)&optreqga8, 132, 130, 40, 8, 0, 2051, 4, NULL, NULL, NULL, 0, (APTR)&optreqsg7, 7, NULL};
static struct StringInfo optreqsg7 = {(UBYTE *)optreqla54, (UBYTE *)undobuffer, 0, 12, 0, 0, 0, 0, 0, 0, NULL, 100, NULL};
static UBYTE optreqla54[12] = "100";
static struct Gadget optreqga8 = {(struct Gadget *)&optreqga9, 132, 138, 40, 8, 0, 2051, 4, NULL, NULL, NULL, 0, (APTR)&optreqsg8, 8, NULL};
static struct StringInfo optreqsg8 = {(UBYTE *)optreqla55, (UBYTE *)undobuffer, 0, 12, 0, 0, 0, 0, 0, 0, NULL, 20, NULL};
static UBYTE optreqla55[12] = "20";
static struct Gadget optreqga9 = {(struct Gadget *)&optreqga10, 384, 24, 24, 12, 128, 257, 1, (APTR)&optreqbo11, NULL, (struct IntuiText *)&optreqin18, 0, NULL, 9, NULL};
static struct Gadget optreqga10 = {(struct Gadget *)&optreqga15, 384, 36, 24, 12, 128, 257, 1, (APTR)&optreqbo12, NULL, (struct IntuiText *)&optreqin19, 0, NULL, 10, NULL};
static struct Gadget optreqga15 = {(struct Gadget *)&optreqga16, 384, 48, 24, 12, 0, 257, 1, (APTR)&optreqbo17, NULL, (struct IntuiText *)&optreqin24, 0, NULL, 15, NULL};
static struct Gadget optreqga16 = {(struct Gadget *)&optreqga17, 384, 60, 24, 12, 0, 257, 1, (APTR)&optreqbo18, NULL, (struct IntuiText *)&optreqin25, 0, NULL, 16, NULL};
static struct Gadget optreqga17 = {(struct Gadget *)&optreqga18, 8, 156, 40, 12, 0, 5, 1, (APTR)&optreqbo19, NULL, (struct IntuiText *)&optreqin26, 0, NULL, 17, NULL};
static struct Gadget optreqga18 = {(struct Gadget *)&optreqga19, 56, 156, 112, 12, 0, 5, 1, (APTR)&optreqbo20, NULL, (struct IntuiText *)&optreqin27, 0, NULL, 18, NULL};
static struct Gadget optreqga19 = {(struct Gadget *)&optreqga20, 176, 156, 160, 12, 0, 5, 1, (APTR)&optreqbo21, NULL, (struct IntuiText *)&optreqin28, 0, NULL, 19, NULL};
static struct Gadget optreqga20 = {(struct Gadget *)&optreqga21, 344, 156, 72, 12, 0, 5, 1, (APTR)&optreqbo22, NULL, (struct IntuiText *)&optreqin29, 0, NULL, 20, NULL};
static struct Gadget optreqga21 = {(struct Gadget *)&optreqga22, 180, 130, 16, 8, 4, 1, 1, (APTR)&upimage, NULL, NULL, 0, NULL, 21, NULL};
static struct Gadget optreqga22 = {(struct Gadget *)&optreqga23, 180, 138, 16, 8, 4, 1, 1, (APTR)&downimage, NULL, NULL, 0, NULL, 22, NULL};
static struct Gadget optreqga23 = {(struct Gadget *)&optreqga24, 388, 130, 16, 8, 4, 1, 1, (APTR)&upimage, NULL, NULL, 0, NULL, 23, NULL};
static struct Gadget optreqga24 = {(struct Gadget *)&optreqga25, 388, 138, 16, 8, 4, 1, 1, (APTR)&downimage, NULL, NULL, 0, NULL, 24, NULL};
static struct Gadget optreqga25 = {(struct Gadget *)&optreqga26, 20, 130, 112, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&optreqin34, 0, NULL, 25, NULL};
static struct Gadget optreqga26 = {(struct Gadget *)&optreqga27, 20, 138, 112, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&optreqin35, 0, NULL, 26, NULL};
static struct Gadget optreqga27 = {(struct Gadget *)&optreqga28, 220, 130, 168, 8, 0, 3, 4, NULL, NULL, NULL, 0, (APTR)&optreqsgz, 27, NULL};
static struct StringInfo optreqsgz = {NULL, (UBYTE *)undobuffer, 0, 64, 0, 0, 0, 0, 0, 0, NULL, 0, NULL};
static struct Gadget optreqga28 = {NULL, 220, 138, 168, 8, 0, 3, 4, NULL, NULL, NULL, 0, (APTR)&optreqsgy, 28, NULL};
static struct StringInfo optreqsgy = {NULL, (UBYTE *)undobuffer, 0, 64, 0, 0, 0, 0, 0, 0, NULL, 0, NULL};

/* ------------------------------------------------ the dialog */

/* the StringInfos of the buffer sizes' gadgets */
static struct StringInfo *const bufsg[B2BUF_COUNT] = {
    &optreqsg1, &optreqsg2, &optreqsg3, &optreqsg4, &optreqsg5, &optreqsg6,
};

/* resat=top gad: the index of the top visible resident; stays for the next
   time the dialog opens */
static WORD resat;                      /* 14681 */

/* the options to the gadgets, before the requester opens */
static void optstogads(const struct b2options *o)
{
    int i;

    optreqga9.Flags = (optreqga9.Flags & 0xff00) | o->icon;
    optreqga10.Flags = o->runerrors;
    optreqga15.Flags = o->smallest;
    optreqga16.Flags = o->debuginfo;
    /* MAKE INT GADS! */
    for (i = 0; i < B2BUF_COUNT; i++) {
        bufsg[i]->LongInt = o->bufsize[i];
        uinumber(bufsg[i]->Buffer, o->bufsize[i]);
    }
}

/* the gadgets to the options, when the requester has closed */
static void optsfromgads(struct b2options *o)
{
    int i;

    o->icon = (UBYTE)optreqga9.Flags;
    o->runerrors = optreqga10.Flags;
    o->smallest = optreqga15.Flags;
    o->debuginfo = optreqga16.Flags;
    for (i = 0; i < B2BUF_COUNT; i++)
        o->bufsize[i] = bufsg[i]->LongInt;
}

/* blitz2.s:15713 maxit - which-th lib with a maximum: object name + 's'
   (no NUL) to text, maximum to num */
static void maxit(WORD which, UBYTE *text, UBYTE *num)
{
    UWORD max;
    const char *name = b2_libmax(tedb2, which, &max);

    if (!name)
        return;         /* DIFF: asm walks on through address 0 (cannot
                           happen, makemax checks b2_libmaxs) */
    while ((*text++ = *name++) != 0)
        ;
    text[-1] = 's';
    uinumber(num, max);
}

/* blitz2.s:15662 makemax - put from maxat into gadgets..... */
static void makemax(WORD maxat)
{
    WORD num;

    memset(optreqla54, ' ', 12);
    memset(optreqla55, ' ', 12);
    memset(optreqla108, ' ', 14);
    memset(optreqla109, ' ', 14);
    optreqga7.Flags |= GFLG_DISABLED;
    optreqga25.Flags |= GFLG_DISABLED;
    optreqga21.Flags &= ~GFLG_DISABLED;         /* up! */
    optreqga22.Flags &= ~GFLG_DISABLED;         /* down! */
    num = maxat;
    if (num == 0)
        optreqga21.Flags |= GFLG_DISABLED;      /* no up arrow */
    if ((UWORD)num >= (UWORD)b2_libmaxs(tedb2))
        goto nsec;
    optreqga7.Flags &= ~GFLG_DISABLED;          /* .doit */
    optreqga25.Flags &= ~GFLG_DISABLED;
    maxit(maxat, optreqla108, optreqla54);
    num = maxat + 1;
    if (num == b2_libmaxs(tedb2))
        goto nsec;
    optreqga8.Flags &= ~GFLG_DISABLED;
    optreqga26.Flags &= ~GFLG_DISABLED;
    maxit(maxat + 1, optreqla109, optreqla55);
    num = maxat + 2;
    if ((UWORD)num >= (UWORD)b2_libmaxs(tedb2))
        goto ndown;
    return;
nsec:
    optreqga8.Flags |= GFLG_DISABLED;
    optreqga26.Flags |= GFLG_DISABLED;
ndown:
    optreqga22.Flags |= GFLG_DISABLED;          /* no down */
}

/* blitz2.s:15637 makeres - convert resident list to string gads;
   resat=top gad. */
static void makeres(struct b2options *o)
{
    struct b2resident *res = &o->residents[resat];

    optreqsgz.BufferPos = 0;
    optreqsgz.DispPos = 0;
    optreqsgy.BufferPos = 0;
    optreqsgy.DispPos = 0;
    optreqga23.Flags &= ~GFLG_DISABLED;
    optreqga24.Flags &= ~GFLG_DISABLED;
    optreqsgz.Buffer = (UBYTE *)res->name;
    if (resat == 0)
        optreqga23.Flags |= GFLG_DISABLED;
    optreqsgy.Buffer = (UBYTE *)res[1].name;
    if (resat + 1 == MOSTRES - 1)
        optreqga24.Flags |= GFLG_DISABLED;
}

/* blitz2.s:15627 newres */
static void newres(struct b2options *o)
{
    makeres(o);
    refgads(&optreqga23, 2);
    refgads(&optreqga27, 2);
}

/* blitz2.s:15456 menu4 - options requester, 15483 menu4c */
B2STATUS compopts(WORD *next)
{
    WORD gadget, maxnum;
    WORD reschg = 0;                    /* 14680: resident change */
    WORD allchg = 0;                    /* 15341: alloc change */
    WORD maxat = 0;                     /* 14867: top row of the maximums */
    BOOL gad;
    struct StringInfo *sinfo;
    struct b2options o = *b2_options(tedb2);
    B2STATUS st;

    *next = -1;
    optstogads(&o);
    makemax(maxat);
    makeres(&o);
    if (!uiopen(&optreq))               /* fixed (#1008) */
        return B2_OK;
    for (;;) {
        gad = uiinput(&gadget);
igot:
        if (!gad)
            continue;
        if ((UWORD)gadget >= 1 && (UWORD)gadget <= 6) {
            allchg = gadget;
            continue;
        }
        if (gadget == 21 || gadget == 22) {
            if (gadget == 21)
                maxat--;
            else
                maxat++;
            makemax(maxat);                             /* .newmax */
            refgads(&optreqga7, 2);
            refgads(&optreqga21, 2);
            refgads(&optreqga25, 2);
            continue;
        }
        if (gadget == 7 || gadget == 8) {
            maxnum = maxat;
            sinfo = &optreqsg7;
            if (gadget == 8) {
                maxnum++;
                sinfo = &optreqsg8;
            }
            /* .ugw: next input first (ungadget etc), then store the value
               (low word of LongInt, asm optreqla54-6) and handle that input */
            gad = uiinput(&gadget);
            b2_setlibmax(tedb2, maxnum, (UWORD)sinfo->LongInt);
            goto igot;
        }
        if (gadget == 10) {
            if (optreqga10.Flags & GFLG_SELECTED)
                runerropts(&o);
            continue;
        }
        if (gadget == 23 || gadget == 24) {
            if (gadget == 23)
                resat--;                /* sub.l #68,resat */
            else
                resat++;
            newres(&o);
            continue;
        }
        if (gadget == 27 || gadget == 28) {
            reschg = -1;
            newres(&o);
            continue;
        }
        if ((UWORD)gadget < 17 || (UWORD)gadget > 20)
            continue;
        break;
    }
    if (gadget == 20)
        return B2_OK;                   /* 15612 menu4canc - cancel */
    optsfromgads(&o);
    /* 15592 optsdone */
    st = b2_setoptions(tedb2, &o, (allchg ? B2SET_BUFFERS : 0)
                                  | (reschg ? B2SET_RESIDENTS : 0));
    if (gadget == 18)
        *next = 0;                      /* jmp menu0 */
    else if (gadget == 19)
        *next = 2;                      /* jmp menu1 */
    return st;
}
