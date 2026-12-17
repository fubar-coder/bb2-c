/*
 * runglue.h - the assembler parts of shared/progrun.  Compiled without
 * link-time optimisation and without coverage (CMakeLists.txt).
 */
#ifndef PROGRUN_RUNGLUE_H
#define PROGRUN_RUNGLUE_H

#include <exec/types.h>

/* Built with -fbaserel, C code addresses its globals relative to a4: an entry
   from outside the C code (exec, a trap) loads it */
#ifdef __baserel__
#define RUN_LOAD_A4 "   lea     ___a4_init,a4\n"
#else
#define RUN_LOAD_A4 ""
#endif

/** @brief The TRAP #15 vector while a program runs (directtrap.c). */
extern void directtrap(void);

/** @brief The compiler of its lines, set before the run. */
extern struct b2 *directb2;

/**
 * @brief Runs the compiled program on this stack (blitz2.s:1713 ff.): d2 = the
 *        stack size, d7 = 'bLtZ' (a start from the CLI), a0 = the CLI
 *        argument, a1 = the entry, a6 = exec, the other registers 0.
 */
void run_enter(APTR entry, ULONG stack, const UBYTE *cliarg);

/**
 * @brief Calls a routine without arguments that may change every register
 *        (a handler of the debugger module).
 */
void run_call(APTR routine);

/** @brief The vector base register; 68010 and later only. */
ULONG run_getvbr(void);

#endif
