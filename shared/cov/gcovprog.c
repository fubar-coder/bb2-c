/*
 * gcovprog.c - the gcov data of a program on libnix at its end
 * (gcov_link in cov.cmake, gcovw.h): TEST:cov/GCOVW_PROGRAM-N.gcs.
 */
#include "gcovw.h"

#include <stabs.h>

#ifndef GCOVW_PROGRAM
#error "GCOVW_PROGRAM (the name of the stream file) is not defined"
#endif

void gcovprog_write(void);

void gcovprog_write(void)
{
    gcovw_write(GCOVW_PROGRAM, &gcovw_table);
}

/* libnix runs its destructor list when main returns and on exit() */
ADD2EXIT(gcovprog_write, 0);
