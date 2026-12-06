/*
 * glue.h - the parts of TED that cannot be plain C: the 68000 instruction
 * divu.w and the VBlank interrupt server.  All inline assembler lives in
 * glue.c.
 */
#ifndef TED_GLUE_H
#define TED_GLUE_H

#include <exec/types.h>
#include "tedtypes.h"

/* Built with -fbaserel, C code addresses its globals relative to a4.  An
   asm entry point reached from outside the C code (the exec interrupt)
   loads the program's a4 before calling C; the caller's a4 is restored. */
#ifdef __baserel__
#define GLUE_LOAD_A4 "   lea     ___a4_init,a4\n"
#else
#define GLUE_LOAD_A4 ""
#endif

/* `divu.w src,d0` (glue.c) with d0 = dividend, src = divisor: (remainder
   << 16) | quotient, dividend unchanged on overflow, zero divide trap on
   divisor = 0 - the real instruction.  Also declared in core/fileio.h (the
   host build defines it there in C). */
ULONG divu_w(ULONG dividend, UWORD divisor);

/* -------------------------------------------- VBlank server (glue.c) */

/* ted.s:306 myint.is_Code: stub saves a4, loads the program's a4, calls
   myroutine() (main.c), returns d0 = 0 / Z=1 (server chain continues). */
extern void myint_stub(void);

#endif
