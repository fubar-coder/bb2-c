/*
 * compmenu.c - the COMPILER menu in TED: its texts (blitz2.s:724 menus) and
 * its dispatch (blitz2.s:741 menuadds, 1498 menu).  The items without a
 * dialog call the compiler (b2api.h) and the program's runner
 * (shared/progrun) here, the others are the dialogs of compui.h.
 */
#include "ted.h"
#include "compui.h"
#include "progrun.h"

/* in the order of the items of compmenu (the original has an eleventh,
   PRINT TOKENS, only when it is assembled without `final`) */
const char compmenus[] =
    "COMPILER" "\0"
    "COMPILE AND RUN        " "\0" "X"
    "RUN                    " "\0" "M"
    "CREATE EXECUTABLE      " "\0" "E"
    "COMPILER OPTIONS       " "\0" "O"
    "CREATE RESIDENT        " "\0" ";"
    "VIEW NEWTYPES          " "\0" "-"
    "CLI ARGUMENT           " "\0" "="
    "CALCULATOR             " "\0" "H"
    "RELOAD ALL LIBS        " "\0" "\\"
    "LOAD DEBUG MODULE      " "\0" "."
    ;   /* + the implicit terminating 0 = asm `dc.b 0` */

/* blitz2.s:1595 menu0: the compile, then the run (nothing after an error) */
static B2STATUS compilerun(UWORD *ret)
{
    B2STATUS st;

    needdbug();
    st = b2_compile(tedb2, (struct editem *)firstitem, numlines, progresscols(),
                    &stopvar, &progrun_dbug, ret);
    progrun_run(tedb2);
    return st;
}

B2STATUS compmenu(WORD item, UWORD *ret)
{
    B2STATUS optst = B2_OK, st = B2_OK;

    *ret = (UWORD)-1;
    if (item == 3)                      /* COMPILER OPTIONS: goes on with 0 or 2 */
        optst = compopts(&item);
    switch (item) {
    case 0:
        st = compilerun(ret);
        break;
    case 1:                             /* RUN: no compile */
        progrun_run(tedb2);
        break;
    case 2:
        st = createexe(ret);
        break;
    case 4:
        st = createres();
        break;
    case 5:
        newtypes();
        break;
    case 6:
        st = cliarg();
        break;
    case 7:
        st = calc();
        break;
    case 8:
        st = b2_reloadlibs(tedb2);
        break;
    case 9:
        debugmodule();
        break;
    }
    return optst == B2_NOMEM ? B2_NOMEM : st;
}
