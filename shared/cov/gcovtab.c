/*
 * gcovtab.c - the table of the gcov_info objects of a program or a Blitz
 * library compiled with --coverage (gcovw.h): its head before gcc's
 * pointers (.list__0gcov_2), the NULL after them.  Not instrumented.
 *
 * Also __gcov_merge_add: the gcov data name it as the merge function of
 * their counters; __gcov_info_to_gcda only tests that it is there, the
 * merge is the host's (gcov-tool).  libgcov's own would bring its file
 * code with it.
 */
#include "gcovw.h"

static const struct gcov_info *const gcovw_end[1]
    __attribute__((used, section(".list__0gcov_3"))) = { 0 };

const struct gcovw_table gcovw_table __attribute__((used, section(".list__0gcov_1"))) = {
    { GCOVW_MAGIC0, GCOVW_MAGIC1 }, &gcovw_table, gcovw_end
};

void __gcov_merge_add(void *counters, unsigned n);

void __gcov_merge_add(void *counters, unsigned n)
{
    (void)counters;
    (void)n;
}
