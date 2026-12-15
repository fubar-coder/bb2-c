/*
 * compui.c - what the dialogs of the compiler share (compui.h): window,
 * input, numbers and the copy of the options they edit.
 */
#include "ted.h"
#include "compui.h"

/* Fixed (#1008): a window that cannot be opened is the out of memory alert
   and FALSE (the original jumped to outmem, before TED's main loop with
   a7 = 0) */
BOOL uiopen(struct Requester *rq)
{
    if (openreqtry(rq))
        return TRUE;
    doalert();
    return FALSE;
}

/* getinput: asm d7 = -1 for a gadget, d6 its id */
BOOL uiinput(WORD *id)
{
    UWORD got = 0;
    LONG kind = getinput(&got);

    *id = (WORD)got;
    return (WORD)kind == -1;
}

/* blitz2.s:4074 makelong */
void uinumber(UBYTE *buf, ULONG v)
{
    static const ULONG divisors[10] = {1, 10, 100, 1000, 10000, 100000, 1000000,
                                       10000000, 100000000, 1000000000};
    BOOL started = FALSE;                       /* a digit is written */
    WORD digit;
    UBYTE ch;

    for (digit = 9; digit >= 0; digit--) {
        ch = '0';
        while (v >= divisors[digit]) {
            v -= divisors[digit];
            ch++;
        }
        if (ch != '0' || started || digit == 0) {
            *buf++ = ch;
            started = TRUE;
        }
    }
    *buf = 0;
}

/* ------------------------------------------------ the options */

FAR_BSS struct b2options optsedit;

void optsget(void)
{
    optsedit = *b2_options(tedb2);
}

B2STATUS optsset(UWORD what)
{
    return b2_setoptions(tedb2, &optsedit, what);
}
