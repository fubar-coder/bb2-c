/*
 * progrun.h - running the compiled program from the editor (blitz2.s:1605
 * menu10): what the hosts of the compiler that do so share (TED, the
 * headless editor of the tests; blitz2-compiler never runs a program).
 *
 * The program runs in a process of its own in the compiler's object buffer,
 * with the trap of direct mode (directtrap.c) and the gadget !PANIC!
 * (stopexc.h).  The compiler describes the program (b2api.h b2_program) and
 * compiles the lines of direct mode (b2_directbegin ... b2_directend).
 * Window, screen and console are the host's: the calls run_... below, which
 * each host implements (bound by the linker).
 */
#ifndef PROGRUN_PROGRUN_H
#define PROGRUN_PROGRUN_H

#include <exec/types.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include "b2api.h"

/**
 * @brief Once, behind b2_load (blitz2.s:1425 ff.): takes the signal for the
 *        end of a program and for !PANIC!.
 * @param stack  the stack size of the programs
 */
void progrun_open(ULONG stack);

/** @brief Gives it back and unloads the debug module (blitz2.s:1448 ff.),
 *         before b2_destroy, by the same task. */
void progrun_close(void);

/** @brief The debug module, the user interface of the debugger (blitz2.s
 *         dseg), 0: none; the variable whose address goes to the compile
 *         (b2api.h b2_compile). */
extern BPTR progrun_dbug;

/**
 * @brief Before every compile for running: whether it needs the debug module
 *        and there is none.  The host loads it then, before the compile, with
 *        progrun_loaddbug(NULL).
 *
 * So blitz2:defaultdbug is loaded when it is needed first, not at the start
 * as blitz2.s does (change acidlibs-on-demand, design D11), and kept from
 * then on.  If it cannot be loaded there is no message (as in blitz2.s); the
 * program runs without the debugger, and the next compile tries again.
 *
 * @param h  the compiler, whose options say whether the debugger is on
 */
BOOL progrun_wantdbug(struct b2 *h);

/**
 * @brief Loads a debug module in place of the one there is (LOAD DEBUG
 *        MODULE, blitz2.s:1528 loaddmod).  Not while a program runs.
 * @param name  its file; NULL: blitz2:defaultdbug
 * @return FALSE: it cannot be loaded, the one before stays.  With a name
 *         progrun_run does nothing then until the next compile (blitz2.s: its
 *         error counts as one of a compile)
 */
BOOL progrun_loaddbug(const char *name);

/**
 * @brief Runs the program of the last compile and waits for its end or for
 *        !PANIC! (RUN; COMPILE AND RUN behind its compile).
 *
 * Nothing happens without a valid program.  The program gets the CLI argument
 * of the options and the current directory of this task.
 *
 * @param h  the compiler
 */
void progrun_run(struct b2 *h);

/* ================================================ the host's part */

/**
 * @brief The program is about to start: the window "EXECUTING" with the
 *        gadget !PANIC! opens, with CloseEd the editor's screen closes
 *        instead.
 * @param closeed  CloseEd
 * @return the port of the window, whose messages wake the caller; NULL: no
 *         window (CloseEd, or it could not be opened), no !PANIC!
 */
struct MsgPort *run_show(BOOL closeed);

/**
 * @brief A message came to the window: takes all that are there.
 * @return TRUE: !PANIC! was hit: the program is asked to end or removed
 *         (progrun_run)
 */
BOOL run_panic(void);

/**
 * @brief !PANIC! has asked the program to end (a program with the debugger):
 *        the window shows that the editor waits for its end, for at most
 *        about two seconds or until it has ended.  Only while the window of
 *        run_show is open.
 */
void run_waiting(void);

/**
 * @brief The program has ended, could not be started or was removed: the
 *        window closes if it is open, with CloseEd the screen opens again;
 *        the editor's window becomes the active one.
 * @param closeed  as for run_show
 */
void run_hide(BOOL closeed);

/** @brief In the program's process, before the program and not with NoCli:
 *         its input and output (ted.s openio). */
void run_openio(void);

/** @brief In the program's process, behind the program and not with NoCli
 *         (ted.s closeio). */
void run_closeio(void);

#endif
