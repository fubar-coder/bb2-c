/*
 * structs.h - fixed layouts of the Amiga side: what the compiler sees of
 * TED (the line list, the token list), the data of the original's comdata
 * table and the dispatch table entries.  Every offset that the original or
 * blitz2 uses as a number is asserted with OFFS()/SIZE() (m68k-amigaos-gcc
 * aligns WORD/LONG/pointers to 2 bytes, like Devpac's `even`).
 *
 * Only for the Amiga build (includes NDK headers).  The core layouts
 * (struct item, defblock ...) are defined in src/core/tedcore.h/state.h and
 * only asserted here.  Owner: coordinator (notes/changes.md).
 */
#ifndef TED_STRUCTS_H
#define TED_STRUCTS_H

#include <exec/types.h>
#include <intuition/intuition.h>
#include <stddef.h>
#include "tedcore.h"
#include "state.h"

#define OFFS(type, field, off) \
    static_assert(offsetof(struct type, field) == (off), #type "." #field " must be at " #off)
#define SIZE(type, size) \
    static_assert(sizeof(struct type) == (size), "sizeof " #type " must be " #size)

/* ------------------------------------------------- core layouts (asserts) */

/* ted.s:15 rsreset - blitz2 walks this list (menurout a5 = firstitem) */
OFFS(item, nextitem, 0); OFFS(item, lastitem, 4);
OFFS(item, numchars, 8); OFFS(item, chars, 9);
static_assert(lenitem == offsetof(struct item, chars), "lenitem");

/* blitz2's token list node */
OFFS(tokennode, num, 4); OFFS(tokennode, name, 6);

/* mice node (remember2: AllocMem(8)) */
OFFS(micenode, line, 4); SIZE(micenode, 8);

/* option block = l:blitzeditor.opts (50 bytes) */
OFFS(defblock, d_fonthite, 0); OFFS(defblock, d_tokenise, 6);
OFFS(defblock, d_makeicons, 8); OFFS(defblock, d_normcol, 10);
OFFS(defblock, d_hscmarg, 18); OFFS(defblock, d_tabstop, 22);
OFFS(defblock, d_palit, 24); OFFS(defblock, d_origscrows, 48);
SIZE(defblock, 50);

/* ---------------------------------------------- the data of comdata */

/* ted.s:6027 mydata / 6030 comdata: the table of services and data that
   TED handed blitz2.  DIFF: there is no table; the compiler calls the
   services as C functions (b2host.h, host.c) and reads the data through
   them.  The data fields are TED's globals (input.c). */
extern UBYTE *combitmap;                /* ted.s:6040 plane 0 of the screen */
extern struct Screen *myscreen;         /* ted.s:6041 */
extern struct Window *mywindow2;        /* ted.s:6051 the editor window */
extern UWORD bmapmul;                   /* ted.s:6054 bytes per bitplane row */
extern struct Window *req_window;       /* ted.s:6055 the requester window */

/* ------------------------------------------------- dispatch tables */

/* ted.s:6171 jumptable / 6199 menutable: 6 byte entries {code.b, flag.b,
   routine.l} in the asm, searched with cmp.b; jumptable ends with code 0,
   menutable with 255.  C: an array of this struct in the same order
   (DIFF: C function pointers instead of the packed bytes; nobody else
   reads the tables).  flag != 0: showvprop after the routine.  A handler
   that reads the event registers d7/d6 is in evroutine (routine = NULL)
   and gets the event as a parameter. */
struct jtentry {
    UBYTE code;
    UBYTE flag;
    void (*routine)(void);
    void (*evroutine)(const struct tedevent *ev);
};

#endif
