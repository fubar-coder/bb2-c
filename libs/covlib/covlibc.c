/*
 * covlibc.c - the C library functions that libgcov's stream code
 * (__gcov_info_to_gcda) calls, for covlib (no C library in a Blitz
 * library).  Compiled with -mregparm=0 like libgcov (libs/covlib).
 */
__SIZE_TYPE__ strlen(const char *s);
void abort(void) __attribute__((noreturn));

__SIZE_TYPE__ strlen(const char *s)
{
    const char *p = s;

    while (*p)
        p++;
    return (__SIZE_TYPE__)(p - s);
}

/* only for a gcov_info of another compiler version: not reached */
void abort(void)
{
    for (;;)
        ;
}
