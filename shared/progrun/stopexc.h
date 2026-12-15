/*
 * stopexc.h - the STOP and !PANIC! gadget as an exec exception (blitz2.s:2453
 * stopcode): a host of the compiler (TED, the headless editor) learns of a
 * message at the gadget's window while a compile runs or while it waits for
 * the program.
 */
#ifndef PROGRUN_STOPEXC_H
#define PROGRUN_STOPEXC_H

#include <exec/types.h>
#include <exec/ports.h>

/**
 * @brief From now on a message at the port sets the stop variable to -1.
 *
 * The exception runs in the calling task, between any two of its
 * instructions; it writes *stop (if that is 0), signals the task and calls
 * nothing else.  One port at a time; a task has no other exception.
 *
 * @param port  the port, with a signal of the calling task
 * @param stop  the variable, a static of the host; the host clears it
 * @param wake  signals for the calling task besides, which end its Wait; 0:
 *              none
 */
void stopexc_on(struct MsgPort *port, volatile WORD *stop, ULONG wake);

/** @brief No exception any more.  By the same task, before the port and its
 *         signal go away. */
void stopexc_off(void);

#endif
