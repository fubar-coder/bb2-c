/*
 * calc.c - the calculator (blitz2.s 15735-15893 menu7 and its layout
 * calcreq): the COMPILER menu's CALCULATOR.  The compiler evaluates the
 * expression (b2_eval), the number bases are the dialog's.
 */
#include "ted.h"
#include "compui.h"

/* ------------------------------------------------ the layout
 * Generated 1:1 from the asm data:
 * xxxboN/xxxlaN Border pairs + XY lists, xxxinN IntuiTexts, xxxgaN
 * Gadgets (Flags $80 SELECTED, $100 DISABLED; Activation 4 = ENDGADGET:
 * getinput closes the dialog), xxxsgN StringInfos. */

/* forward declarations */
static struct Requester calcreq;
static struct Border calcreqbo1;
static WORD calcreqla1[6];
static struct Border calcreqla2;
static WORD calcreqla3[6];
static struct Border calcreqbo2;
static WORD calcreqla4[6];
static struct Border calcreqla5;
static WORD calcreqla6[6];
static struct Border calcreqbo3;
static WORD calcreqla7[6];
static struct Border calcreqla8;
static WORD calcreqla9[6];
static struct Border calcreqbo4;
static WORD calcreqla10[6];
static struct Border calcreqla11;
static WORD calcreqla12[6];
static struct Border calcreqbo5;
static WORD calcreqla16[6];
static struct Border calcreqla17;
static WORD calcreqla18[6];
static struct Border calcreqbo6;
static WORD calcreqla20[6];
static struct Border calcreqla21;
static WORD calcreqla22[6];
static struct Border calcreqbo7;
static WORD calcreqla24[6];
static struct Border calcreqla25;
static WORD calcreqla26[6];
static struct Border calcreqbo8;
static WORD calcreqla28[6];
static struct Border calcreqla29;
static WORD calcreqla30[6];
static struct IntuiText calcreqin1;
static UBYTE calcreqla13[12];
static struct IntuiText calcreqin2;
static UBYTE calcreqla14[11];
static struct IntuiText calcreqin3;
static UBYTE calcreqla19[6];
static struct IntuiText calcreqin4;
static UBYTE calcreqla23[6];
static struct IntuiText calcreqin5;
static UBYTE calcreqla27[6];
static struct IntuiText calcreqin6;
static UBYTE calcreqla31[10];
static struct Gadget calcreqga1;
static struct StringInfo calcreqsg1;
static UBYTE calcreqla15[128];
static struct Gadget calcreqga2;
static struct Gadget calcreqga3;
static struct Gadget calcreqga4;
static struct Gadget calcreqga5;

static struct Requester calcreq = {NULL, 100, 34, 376, 84, 0, 0, (struct Gadget *)&calcreqga1, (struct Border *)&calcreqbo1, (struct IntuiText *)&calcreqin1};
static struct Border calcreqbo1 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla1, (struct Border *)&calcreqla2};
static WORD calcreqla1[6] = {351, 28, 120, 28, 120, 39};
static struct Border calcreqla2 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla3, (struct Border *)&calcreqbo2};
static WORD calcreqla3[6] = {351, 29, 351, 39, 121, 39};
static struct Border calcreqbo2 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla4, (struct Border *)&calcreqla5};
static WORD calcreqla4[6] = {359, 24, 16, 24, 16, 43};
static struct Border calcreqla5 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla6, (struct Border *)&calcreqbo3};
static WORD calcreqla6[6] = {359, 25, 359, 43, 17, 43};
static struct Border calcreqbo3 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla7, (struct Border *)&calcreqla8};
static WORD calcreqla7[6] = {367, 20, 8, 20, 8, 63};
static struct Border calcreqla8 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla9, (struct Border *)&calcreqbo4};
static WORD calcreqla9[6] = {367, 21, 367, 63, 9, 63};
static struct Border calcreqbo4 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla10, (struct Border *)&calcreqla11};
static WORD calcreqla10[6] = {375, 0, 0, 0, 0, 83};
static struct Border calcreqla11 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla12, NULL};
static WORD calcreqla12[6] = {375, 1, 375, 83, 1, 83};
static struct Border calcreqbo5 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla16, (struct Border *)&calcreqla17};
static WORD calcreqla16[6] = {47, 0, 0, 0, 0, 11};
static struct Border calcreqla17 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla18, NULL};
static WORD calcreqla18[6] = {47, 1, 47, 11, 1, 11};
static struct Border calcreqbo6 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla20, (struct Border *)&calcreqla21};
static WORD calcreqla20[6] = {47, 0, 0, 0, 0, 11};
static struct Border calcreqla21 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla22, NULL};
static WORD calcreqla22[6] = {47, 1, 47, 11, 1, 11};
static struct Border calcreqbo7 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla24, (struct Border *)&calcreqla25};
static WORD calcreqla24[6] = {47, 0, 0, 0, 0, 11};
static struct Border calcreqla25 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla26, NULL};
static WORD calcreqla26[6] = {47, 1, 47, 11, 1, 11};
static struct Border calcreqbo8 = {0, 0, 1, 2, 1, 3, (WORD *)calcreqla28, (struct Border *)&calcreqla29};
static WORD calcreqla28[6] = {79, 0, 0, 0, 0, 11};
static struct Border calcreqla29 = {0, 0, 2, 1, 1, 3, (WORD *)calcreqla30, NULL};
static WORD calcreqla30[6] = {79, 1, 79, 11, 1, 11};
static struct IntuiText calcreqin1 = {1, 0, 1, 28, 30, NULL, (UBYTE *)calcreqla13, (struct IntuiText *)&calcreqin2};
static UBYTE calcreqla13[12] = "EXPRESSION:";
static struct IntuiText calcreqin2 = {1, 0, 1, 12, 6, NULL, (UBYTE *)calcreqla14, NULL};
static UBYTE calcreqla14[11] = "Calculator";
static struct IntuiText calcreqin3 = {1, 0, 1, 4, 2, NULL, (UBYTE *)calcreqla19, NULL};
static UBYTE calcreqla19[6] = " DEC ";
static struct IntuiText calcreqin4 = {1, 0, 1, 4, 2, NULL, (UBYTE *)calcreqla23, NULL};
static UBYTE calcreqla23[6] = " BIN ";
static struct IntuiText calcreqin5 = {1, 0, 1, 4, 2, NULL, (UBYTE *)calcreqla27, NULL};
static UBYTE calcreqla27[6] = " HEX ";
static struct IntuiText calcreqin6 = {1, 0, 1, 4, 2, NULL, (UBYTE *)calcreqla31, NULL};
static UBYTE calcreqla31[10] = " BYE BYE ";
static struct Gadget calcreqga1 = {(struct Gadget *)&calcreqga2, 124, 30, 224, 8, 0, 1, 0x1004, NULL, NULL, NULL, 0, (APTR)&calcreqsg1, 1, NULL};
static struct StringInfo calcreqsg1 = {(UBYTE *)calcreqla15, (UBYTE *)undobuffer, 0, 128, 0, 0, 0, 0, 0, 0, NULL, 0, NULL};
static UBYTE calcreqla15[128] = "";
static struct Gadget calcreqga2 = {(struct Gadget *)&calcreqga3, 16, 48, 48, 12, 128, 257, 1, (APTR)&calcreqbo5, NULL, (struct IntuiText *)&calcreqin3, 0, NULL, 2, NULL};
static struct Gadget calcreqga3 = {(struct Gadget *)&calcreqga4, 312, 48, 48, 12, 0, 257, 1, (APTR)&calcreqbo6, NULL, (struct IntuiText *)&calcreqin4, 0, NULL, 3, NULL};
static struct Gadget calcreqga4 = {(struct Gadget *)&calcreqga5, 168, 48, 48, 12, 0, 257, 1, (APTR)&calcreqbo7, NULL, (struct IntuiText *)&calcreqin5, 0, NULL, 4, NULL};
static struct Gadget calcreqga5 = {NULL, 152, 68, 80, 12, 0, 5, 1, (APTR)&calcreqbo8, NULL, (struct IntuiText *)&calcreqin6, 0, NULL, 5, NULL};

/* ------------------------------------------------ the dialog */

/* v in binary behind a '%', or in hexadecimal behind a '$', to dst */
static void basenumber(UBYTE *dst, ULONG v, BOOL binary)
{
    BOOL started = FALSE;
    WORD count;

    if (binary) {
        *dst++ = '%';
        for (count = 31; count >= 0; count--) {
            ULONG bit = v & 0x80000000UL;

            v <<= 1;
            if (bit) {
                *dst++ = '1';
                started = TRUE;
            } else if (started)
                *dst++ = '0';
        }
    } else {
        *dst++ = '$';
        for (count = 7; count >= 0; count--) {
            UWORD digit = (UWORD)(v >> 28) + '0';

            if (digit >= 58)
                digit += 7;
            if (digit != '0' || started) {
                *dst++ = (UBYTE)digit;
                started = TRUE;
            }
            v <<= 4;
        }
    }
    if (!started)
        *dst++ = '0';
    *dst = 0;
}

/* the expression in the string gadget's buffer: its value takes its place
   in the base chosen; nothing after an error, which the compiler has
   shown (15891 .calcerr) */
static B2STATUS calculate(void)
{
    UBYTE *dst = calcreqla15;
    LONG value;
    ULONG v;
    B2STATUS st;

    tokone(calcreqla15);                        /* tokenise line..... */
    st = b2_eval(tedb2, calcreqla15, &value);
    if (st != B2_OK) {
        calcreqla15[0] = 0;
        return st;
    }
    v = (ULONG)value;
    if (value < 0) {
        *dst++ = '-';
        v = -v;         /* review: neg.l; unsigned so $80000000 stays defined */
    }
    if (calcreqga2.Flags == 128)
        uinumber(dst, v);                       /* .dec: to long... */
    else
        basenumber(dst, v, calcreqga3.Flags == 128);
    return B2_OK;
}

/* blitz2.s:15739 menu7 - calculator */
B2STATUS calc(void)
{
    static struct Gadget *const basegads[3] = {&calcreqga2, &calcreqga3, &calcreqga4};
    B2STATUS st = B2_OK;
    WORD gadget, i;

    calcreqla15[0] = 0;
    if (!uiopen(&calcreq))              /* fixed (#1008) */
        return B2_OK;
    refgads(&calcreqga2, 3);
    for (;;) {
        while (!actgad(&calcreqga1))
            ;
        if (!uiinput(&gadget))
            continue;
        if (gadget == 1) {
            if (calculate() == B2_NOMEM)
                st = B2_NOMEM;
            calcreqsg1.BufferPos = 0;           /* .pc */
            calcreqsg1.DispPos = 0;
            refgads(&calcreqga1, 1);
        } else if (gadget >= 2 && gadget <= 4) {
            /* new number base selected */
            for (i = 0; i < 3; i++)
                basegads[i]->Flags = i == gadget - 2 ? 128 : 0;
            refgads(&calcreqga2, 3);
        } else if (gadget == 5)
            return st;                          /* BYE BYE */
    }
}
