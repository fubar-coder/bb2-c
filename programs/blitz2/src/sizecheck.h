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
 * The one exception: a 48.16 Select's constant Case evaluated under
 * nomemleft in the measured pass (selq48case, p5caseconst refuses then)
 * gets the longer general comparison, so that pass measures more code
 * than the next writes: then the code size may be larger than the next
 * pass's, the other three sizes must be equal.  The test program reads
 * the result after a compile (tests/corpus/amiga/tedstub.c).
 */
#ifndef SIZECHECK_H
#define SIZECHECK_H

#define SIZECHECK_NONE 0                /* no pass after alloxadj ended */
#define SIZECHECK_OK 1                  /* the sizes equal */
#define SIZECHECK_SELECT 2              /* the exception */
#define SIZECHECK_BAD 3                 /* a mismatch */

struct sizecheck {
    unsigned long want[4];              /* code, libs, data1, data2: alloxadj's */
    unsigned long got[4];               /* at the end of the next pass */
    unsigned long skew;                 /* added to the code size alloxadj gives
                                           (the test of the check) */
    unsigned short select;              /* the exception's Cases of the measured pass */
    unsigned short pass;                /* the same in the pass running */
    short state;                        /* SIZECHECK_* of the last compile */
};

extern struct sizecheck sizecheck;

/* the compile starts (compile) */
void sizecheck_start(void);

/* the pass after alloxadj ended (compile) */
void sizecheck_end(void);

#endif
