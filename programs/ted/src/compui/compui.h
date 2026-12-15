/*
 * compui.h - the dialogs of the compiler in TED: one file per dialog with
 * its layout (blitz2.s and its includes, unchanged) and its loop.
 *
 * They know the compiler by the calls and data of b2api.h only.  A dialog
 * is a requester template that TED shows as a window (reqs.h openreq), as
 * it did for the original compiler through comdata.
 */
#ifndef TED_COMPUI_H
#define TED_COMPUI_H

#include <exec/types.h>
#include <intuition/intuition.h>
#include "b2api.h"
#include "far.h"

/* --------------------------------------------- common (compui.c) */

/** @brief Opens a dialog in a window of its own.
 *  @param rq  its template
 *  @return FALSE if its window could not be opened; the out of memory
 *          alert was shown (#1008) */
BOOL uiopen(struct Requester *rq);

/** @brief Waits for an input of the dialog open now; a gadget that ends
 *         the dialog closes its window.
 *  @param id  the GadgetID of the gadget (or the menu code)
 *  @return TRUE for a gadget */
BOOL uiinput(WORD *id);

/** @brief Writes v in decimal, NUL terminated, to buf (blitz2.s:4074
 *         makelong). */
void uinumber(UBYTE *buf, ULONG v);

/** @brief The copy of the compiler's options that the dialogs edit: the
 *         string gadgets of the residents and the CLI argument write into
 *         it.  CANCEL drops it (asm: the options themselves, copied back
 *         from optssave, blitz2.s:15339). */
extern FAR_BSS struct b2options optsedit;

/** @brief Takes the copy from the compiler, before a dialog opens. */
void optsget(void);

/** @brief Hands the copy over, when a dialog has ended and not with CANCEL.
 *  @param what  B2SET_* for what has changed
 *  @return the status of b2_setoptions */
B2STATUS optsset(UWORD what);

/* --------------------------------------------- the dialogs */

/** @brief Copies the arrow images of the Compiler Options into chip
 *         memory, before b2_create (options.src optreqprep).
 *  @return FALSE without the memory: the program gives up (#8) */
BOOL optreqprep(void);

/** @brief Frees the arrow images (options.src optreqdone). */
void optreqdone(void);

/** @brief Opens the version requester, before b2_load (blitz2.s:839 verreq,
 *         @1407); without memory for its window the start goes on (#1008). */
void veropenreq(void);

/** @brief Waits for the OK of the version requester, if it is open. */
void verwait(void);

/** @brief COMPILER OPTIONS (blitz2.s:15456 menu4).
 *  @param next  what is to be done after it: the item of the COMPILER menu
 *               (0 COMPILE AND RUN, 2 CREATE EXECUTABLE), -1 for nothing
 *  @return B2_NOMEM if a buffer or a resident could not be allocated */
B2STATUS compopts(WORD *next);

/** @brief The runtime error options, from the Compiler Options
 *         (blitz2.s:4577 runerropts).
 *  @param o  the options they change (not after CANCEL) */
void runerropts(struct b2options *o);

/** @brief CLI ARGUMENT (blitz2.s:15979 menu9).
 *  @return the status of b2_setoptions */
B2STATUS cliarg(void);

/** @brief CREATE EXECUTABLE (blitz2.s:1556 menu1): asks for the name, an
 *         option of the compiler, then compiles and writes the executable.
 *  @param ret  -1, or the line of an error (b2_writeexe)
 *  @return the status of b2_writeexe, B2_OK after a cancel */
B2STATUS createexe(UWORD *ret);

/** @brief CREATE RESIDENT (blitz2.s:4105 menu5): asks for the name if there
 *         is something to write, then writes the resident.
 *  @return the status of b2_writeresident, B2_OK after a cancel */
B2STATUS createres(void);

/** @brief VIEW NEWTYPES (blitz2.s:15165 menu6). */
void newtypes(void);

/** @brief CALCULATOR (blitz2.s:15739 menu7).
 *  @return B2_NOMEM if memory ran out in an expression */
B2STATUS calc(void);

#endif
