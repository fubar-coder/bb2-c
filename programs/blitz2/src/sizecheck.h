/*
 * sizecheck.h - the size check of "make smallest code" (no asm
 * counterpart; change acidlibs-on-demand, design D15), compiled in only
 * with the define BLITZ2_SIZECHECK, which the build sets for the compiler
 * of the test runs (the CMake option BLITZ2_SIZECHECK: tedstub-c on a
 * core of its own), never for ted and blitz2-compiler.
 *
 * The pass after alloxadj (smallpass 1 and on) must end with exactly the
 * sizes alloxadj gave the object buffers from the pass before it (word
 * rounded, as makeallox takes them; the 1,024 bytes of !makeexec in both).
 * The test program reads the result after a compile
 * (tests/corpus/amiga/tedstub.c).
 *
 * The define also builds the check of the blocks, SetErr, Defer and Goto the
 * passes meet (errscope.h, struct errscopecheck).
 */
#ifndef SIZECHECK_H
#define SIZECHECK_H

#define SIZECHECK_NONE 0                /* no pass after alloxadj ended */
#define SIZECHECK_OK 1                  /* the sizes equal */
#define SIZECHECK_BAD 2                 /* a mismatch */

struct sizecheck {
    unsigned long want[4];              /* code, libs, data1, data2: alloxadj's */
    unsigned long got[4];               /* at the end of the next pass */
    unsigned long skew;                 /* added to the code size alloxadj gives
                                           (the test of the check) */
    short state;                        /* SIZECHECK_* of the last compile */
};

extern struct sizecheck sizecheck;

/* the compile starts (compile) */
void sizecheck_start(void);

/* the pass after alloxadj ended (compile) */
void sizecheck_end(void);

#endif
