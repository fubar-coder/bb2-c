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
#include "b2api.h"

/**
 * @brief Once, behind b2_load (blitz2.s:1425 ff.): takes the signal for the
 *        end of a program and for !PANIC!.
 * @param stack  the stack size of the programs
 */
void progrun_open(ULONG stack);

/** @brief Gives it back (blitz2.s:1448 ff.), before b2_destroy, by the same
 *         task. */
void progrun_close(void);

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
 * @return TRUE: !PANIC! was hit, the program is removed
 */
BOOL run_panic(void);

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
