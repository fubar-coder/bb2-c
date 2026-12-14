/*
 * gcovlibs.c - the gcov data of the loaded libraries (gcovlibs.h), only
 * in the coverage configuration.
 */
#include "gcovlibs.h"

#include <exec/types.h>
#include "gcovw.h"

#define MAXLOADED 64

static struct { const UBYTE *code; ULONG size; } loaded[MAXLOADED];
static int nloaded;

void bl_gcov_add(const void *code, unsigned long size)
{
    if (nloaded < MAXLOADED) {
        loaded[nloaded].code = code;
        loaded[nloaded].size = size;
        nloaded++;
    }
}

void bl_gcov_flush(void)
{
    int i;

    for (i = 0; i < nloaded; i++)
        gcovw_scan("libs", loaded[i].code, loaded[i].code + loaded[i].size);
    nloaded = 0;
}
