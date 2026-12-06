/*
 * progmain.h - the session of a program on progmain.c (ted, tedstub-c,
 * tedstub-ab3): the host program is the master of the compiler (design
 * D1a and D4 of the change compiler-static-library; decision "Compiler
 * instances: handle API and TED as master now, context later",
 * rounds/first-release/decisions.md).
 */
#ifndef BLITZ2_PROGMAIN_H
#define BLITZ2_PROGMAIN_H

#include <exec/types.h>

/**
 * @brief The host's session, called by progmain.c's main on the
 *        compiler's stack (b2_runonstack) with what blitz2main took from
 *        the CLI or the Workbench.
 *
 * Runs, in the original order of blitz2.s begin (design D4): b2_create,
 * the editor's init, b2_load, b2_ready, the editor's main loop and its
 * teardown, b2_destroy (b2api.h).  Implemented by the host: TED
 * (programs/ted/src/main.c), the headless editor (shared/edstub/direct.c).
 *
 * @param stack  the stack size of the compiled programs (asm stackfuck)
 * @param file   the file to edit (empty: none)
 * @return the program's return code: the editor's failure code when the
 *         editor fails, else the compiler's (b2_destroy), sign-extended
 */
int prog_session(ULONG stack, char *file);

#endif
