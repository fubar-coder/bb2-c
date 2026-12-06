/*
 * b2host.h - the editor services the compiler library calls, implemented
 * by the host program (design D1 of the change compiler-static-library).
 *
 * The services of the original's comdata table (ted.s comdata, the
 * offsets in the comments), their data and the editor's session as C
 * functions.  Each program links one implementation:
 *
 *   ted                  programs/ted/src/host.c and main.c: TED itself
 *   blitz2               comhost.c: the editor loaded by LoadSeg
 *                        (blitz2:ted) and called through its comdata
 *                        table
 *   blitz2-compiler,     shared/edstub (services.c, direct.c): the
 *   blitz2-ab3,          headless editor, with the program's main
 *   tedstub-c,           (edstub_main: clirun.c, the job logic of
 *   tedstub-ab3          tedstub)
 *
 * The binding is made by the linker; there is no table of functions.
 */
#ifndef BLITZ2_B2HOST_H
#define BLITZ2_B2HOST_H

#include <exec/types.h>

struct Requester;
struct Gadget;
struct Screen;
struct Window;
struct IntuitionBase;

/* ================================================ the editor's session */

/**
 * @brief Loads and initialises the editor, where blitz2.s loads
 *        blitz2:ted (b2_start, blitz2.s:1392).
 *
 * Hands the editor the compiler's token list, menu and characters
 * (b2api.h) and sets IntuitionBase.
 *
 * @return FALSE if the editor cannot be loaded or its init fails (then
 *         nothing of it is left)
 */
BOOL ed_init(void);

/** @brief Releases the editor (b2_end, blitz2.s:1460 fail3). */
void ed_exit(void);

/**
 * @brief Runs the editor's main loop until the user quits; called by the
 *        program between b2_start and b2_end, not by the library.
 * @param file  the file to edit (empty: none)
 */
void ed_main(char *file);

/* ================================================ the editor's data */

/** @brief The editor's IntuitionBase (comdata+44), which the compiler
 *         uses as its own; set by ed_init. */
extern struct IntuitionBase *IntuitionBase;

/** @brief The editor's screen (comdata+40). */
struct Screen *ed_screen(void);

/** @brief The editor's window (comdata+80). */
struct Window *ed_window(void);

/** @brief The window of the requester open now (comdata+94), whose
 *         UserPort signals the STOP gadget. */
struct Window *ed_reqwindow(void);

/* ================================================ the services */

/** @brief Closes the editor's screen (comdata-8). */
void ed_screenclose(void);

/** @brief Opens the editor's screen again (comdata-4). */
void ed_screenopen2(void);

/**
 * @brief Opens a requester of the compiler in a window of its own
 *        (comdata+0).
 * @param req  the requester's template
 * @return FALSE if its window could not be opened (the editor has shown
 *         its out of memory alert, #1008); an editor that cannot report
 *         this does not return then
 */
BOOL ed_openreq(struct Requester *req);

/** @brief Closes the requester opened last (comdata+4). */
void ed_closereq(void);

/**
 * @brief Waits for the input of the requester (comdata+8).
 * @param gadget  the GadgetID of the gadget (or the menu code)
 * @return TRUE for a gadget
 */
BOOL ed_getinput(WORD *gadget);

/**
 * @brief Polls the input of the requester (comdata+32).
 * @param gadget  the GadgetID of a gadget
 * @return 0 for no input, -1 for a gadget
 */
LONG ed_getinput2(WORD *gadget);

/** @brief Shows an error message in a modal requester and waits for its
 *         OK (comdata+12). */
void ed_error(const char *msg);

/**
 * @brief The editor's file requester (comdata+24).
 * @param path   the directory, changed by the user
 * @param name   the file name, changed by the user
 * @param title  the requester's title
 * @return the full name chosen, NULL for cancel
 */
char *ed_ezfreq(char *path, char *name, const char *title);

/** @brief Redraws n gadgets of the requester from g on (comdata+28). */
void ed_refgads(struct Gadget *g, WORD n);

/**
 * @brief Activates the string gadget g of the requester (comdata+68).
 * @return ActivateGadget's result (0: failed)
 */
ULONG ed_actgad(struct Gadget *g);

/** @brief Tokenises one line in place (comdata+56). */
void ed_tokone(UBYTE *line);

/** @brief Tokenises every line of the source (comdata+20). */
void ed_tokall(void);

/** @brief Detokenises every line of the source (comdata+16). */
void ed_detokallz(void);

/** @brief Opens the window of the program's input and output
 *         (comdata+60). */
void ed_openio(void);

/** @brief Closes the window of the program's input and output
 *         (comdata+64). */
void ed_closeio(void);

/** @brief The normal mouse pointer (comdata+72, blitz2.s:1490
 *         pointeron). */
void ed_pointeron(void);

/** @brief The busy mouse pointer (comdata+76, blitz2.s:1494 sleepon). */
void ed_sleepon(void);

/**
 * @brief A cell of the editor's progress bar of the compile changes
 *        (comdata+102, TED-C, #980); nothing with an editor without it.
 * @param bar     0 for the main source, 1-3 for the include level
 * @param column  the byte column of the cell
 */
void ed_progress(UWORD bar, UWORD column);

/** @brief Does ed_nomem show the editor's out of memory alert (TED-C,
 *         #369)?  FALSE for an editor without it (the original TED). */
BOOL ed_hasnomem(void);

/** @brief The editor's out of memory alert (comdata+114, TED-C, #369);
 *         only if ed_hasnomem. */
void ed_nomem(void);

#endif
