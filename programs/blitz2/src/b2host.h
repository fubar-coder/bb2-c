/*
 * b2host.h - the editor services the compiler library calls, implemented
 * by the host program (design D1 of the change compiler-static-library).
 *
 * The services of the original's comdata table (ted.s comdata, the
 * offsets in the comments) and their data as C functions.  The editor's
 * session (init, main loop, teardown) is not here: the host is the
 * master and runs it itself around the calls of b2api.h (design D1a,
 * D4).  Out of memory is no service: the compiler returns it as a status
 * (b2api.h B2_NOMEM, D-040).  Each program links one implementation:
 *
 *   ted                  programs/ted/src/host.c: TED itself
 *   blitz2-compiler,     shared/edstub (services.c, direct.c): the
 *   tedstub-c            headless editor, with the program's run
 *                        (edstub_main: clirun.c, the job logic of
 *                        tedstub)
 *
 * The binding is made by the linker; there is no table of functions.
 *
 * Three kinds of calls: the events (host_...) tell the host what happens,
 * the requests (host_... with a result) ask it for a decision, the services (ed_...) are the ones of the comdata table the compiler
 * still needs (change compiler-ui-to-ted, design D4, replaces them step by
 * step).
 */
#ifndef BLITZ2_B2HOST_H
#define BLITZ2_B2HOST_H

#include <exec/types.h>

struct Gadget;
struct Screen;
struct Window;
struct IntuitionBase;

/* ================================================ the editor's data */

/** @brief The editor's IntuitionBase (comdata+44), which the compiler
 *         uses as its own; set by the editor's init, before b2_load. */
extern struct IntuitionBase *IntuitionBase;

/** @brief The editor's screen (comdata+40). */
struct Screen *ed_screen(void);

/** @brief The editor's window (comdata+80). */
struct Window *ed_window(void);

/* ================================================ the events */

/** @brief The kinds of host_message (B2MSG_KIND of its kind); the low byte
 *         of a warning's kind is its number (parse.h W_*, cmdline.h
 *         CMDLINE_W_*, which names it). */
enum {
    B2MSG_ERROR = 0x0000,               /**< an error: the compile, the
                                             evaluation or the load of the one
                                             file ends at it */
    B2MSG_WARNING = 0x0100,             /**< a warning: the call goes on */
    B2MSG_WARNERROR = 0x0200,           /**< a warning that is an error */
    B2MSG_KIND = 0xff00,                /**< the mask of the kind */
    B2MSG_NUMBER = 0x00ff               /**< the mask of the warning's number */
};

/**
 * @brief Event: an error or an enabled warning, when it occurs (blitz2.s:7641
 *        err: comdata+12).
 *
 * The compiler shows nothing itself.  An error comes behind its
 * B2PHASE_END, at which the host has closed its STOP window; a compile has at most one
 * and returns the same line in its menuret.  Warnings come only with the
 * setting of the source or of msg_warnsets (parse.h).  Out of memory is no
 * message but the status B2_NOMEM, and in direct mode the debugger shows
 * the text.
 *
 * @param kind    B2MSG_ERROR, B2MSG_WARNING or B2MSG_WARNERROR, the warning's
 *                number in the low byte of the last two
 * @param text    the message; of a warning without "Warning"
 * @param detail  more about a warning, for a host that has room for it, or
 *                NULL
 * @param line    the line of the source, from 0, -1: none (a warning or an
 *                error of loading the residents or an .xtra).  Inside an
 *                include the line of the INCLUDE, as in blitz2.s
 */
void host_message(UWORD kind, const char *text, const char *detail, WORD line);

/** @brief The phases of host_phase. */
enum {
    /** The compiler works with files: the libraries at the start or when
        they are reloaded, the debug module, the executable or the resident
        it writes. */
    B2PHASE_LOADING,
    /** A pass of a compile begins. */
    B2PHASE_PASS,
    /** The work is over: a pass has ended at its end, with STOP or with an
        error (host_message follows), or the work with files.  A
        compile of two passes ends twice.  At an error the includes are
        still open (libcall.h inc_done).  Also without a phase before it:
        every error ends whatever was going on, an error of b2_eval or of
        loading the residents too.  After the libraries of b2_load it does
        not come: the host ends the start itself. */
    B2PHASE_END
};

/**
 * @brief Event: what the compiler does from now on, for the mouse pointer
 *        (busy in the first two phases; blitz2.s:1490 pointeron, 1494
 *        sleepon).
 *
 * A host with a STOP window opens it at B2PHASE_PASS and closes it at
 * B2PHASE_END if it is open (blitz2.s openstopreq, endstop); it also clears
 * its stop variable at B2PHASE_PASS when a STOP behind the last statement of
 * the pass before is to count for that pass only.
 *
 * @param phase  B2PHASE_*
 */
void host_phase(UWORD phase);

/**
 * @brief Event: a cell of the progress bar of the compile changes (#980).
 * @param bar     0 for the main source, 1-3 for the include level
 * @param column  the cell, below the columns the host gave with the compile
 *                (b2api.h b2_menu) for an include; the bar of the main
 *                source grows over as many columns in all its lines
 */
void host_progress(UWORD bar, UWORD column);

/* ================================================ the requests */

/** @brief The answers of host_buffers. */
enum {
    B2BUFFERS_ENLARGE = 1,              /**< 150 % of the sizes, compile again */
    B2BUFFERS_FIT,                      /**< the sizes the pass measured,
                                             compile again */
    B2BUFFERS_GIVEUP                    /**< the compile ends, the sizes stay */
};

/**
 * @brief Request: the program does not fit the object buffers (blitz2.s:1972
 *        ff., the requester "Not Enough Object Memory Available!").
 *
 * In the middle of the compile, behind the B2PHASE_END of the pass that
 * measured the sizes; B2PHASE_PASS follows when it goes on.  It comes again
 * when the enlarged buffers are too small as well: a host without a user
 * answers B2BUFFERS_GIVEUP at some point.
 *
 * @return B2BUFFERS_*
 */
UWORD host_buffers(void);

/**
 * @brief Request: was it really a STOP (blitz2.s:2828 chkrealstop)?
 *
 * The compiler asks before a statement when it finds the stop variable of
 * the compile (b2api.h b2_menu) set: a host that sets it at every message of
 * its STOP window looks here whether it was the gadget.  At a false alarm
 * it clears the variable, before it looks, so that a STOP which comes
 * meanwhile sets it again.
 *
 * @return TRUE: the compile ends (B2PHASE_END follows); FALSE: it goes on
 */
BOOL host_stopped(void);

/**
 * @brief TEMPORARY, until the host runs the program itself (change
 *        compiler-ui-to-ted, group 8): the compiler runs the compiled program
 *        (RUN), not with CloseEd.
 *
 * The host shows its window "EXECUTING" with the gadget !PANIC!.  A message
 * there gives the calling task the signals wake, for which the compiler
 * waits; it asks host_stopped then whether to remove the program.
 *
 * @param wake  the signals; 0: the program has ended or is removed, the
 *              window closes (nothing if it could not be opened)
 */
void host_run(ULONG wake);

/* ================================================ the services */

/** @brief Closes the editor's screen (comdata-8). */
void ed_screenclose(void);

/** @brief Opens the editor's screen again (comdata-4). */
void ed_screenopen2(void);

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

#endif
