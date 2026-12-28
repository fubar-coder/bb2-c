/*
 * gcovw.h - the gcov data of m68k code compiled with --coverage in the
 * coverage configuration (preset amiga-cov; openspec change
 * coverage-ted-libs, D1-D3): TED, the Blitz libraries.
 *
 * The objects are compiled with -fprofile-info-section=.list__0gcov_2
 * (GCOVW_CFLAGS in cov.cmake): gcc puts a pointer to the gcov_info
 * object of each source into that section instead of a constructor.
 * gcovtab.c, linked with them and not instrumented, puts a table head
 * (struct gcovw_table) into .list__0gcov_1 and a NULL into
 * .list__0gcov_3; the linker sorts the three sections by name, so the
 * pointers follow the head and end at the NULL (TED: the toolchain's
 * SORT_BY_NAME(.list_*); a Blitz library: libs/blitzlib.ld).  The names
 * sort before libnix's lists (.list___CTOR_LIST__ ...), which end at the
 * one .end_of_lists.
 *
 * The head is found by its magic and its own address (self): in TED from
 * the linker's symbol, in a library by a scan of the memory it is in (a
 * library loaded by LoadSeg or copied into a compiled program, where every
 * pointer of the gcov data is relocated with it).
 *
 * gcovw_write writes the data as one stream (gcc's __gcov_info_to_gcda
 * and __gcov_filename_to_gcfn, libgcov) to TEST:cov/NAME-N.gcs, N the
 * first number without such a file: each run its own file, merged on the
 * host (gcov-tool merge-stream, cmake/coverage-map.cmake).  Without
 * TEST:cov nothing is written and no requester shows.  Only exec and dos
 * calls of Kickstart 1.3, no C library but strlen (libgcov); the bases are
 * the module's own (exec at address 4, dos opened and closed here), so it
 * is the same code in a program and in a Blitz library.
 */
#ifndef SHARED_COV_GCOVW_H
#define SHARED_COV_GCOVW_H

#include <exec/types.h>

struct gcov_info;

#define GCOVW_MAGIC0 0x47434f56UL   /* "GCOV" */
#define GCOVW_MAGIC1 0x6c697374UL   /* "list" */

struct gcovw_table {
    ULONG magic[2];                 /* GCOVW_MAGIC0, GCOVW_MAGIC1 */
    const struct gcovw_table *self; /* the head's address, relocated */
    const struct gcov_info *const *end; /* the NULL after the pointers */
    /* the pointers to the gcov_info objects follow */
};

/* The calls of this module take their arguments on the stack (stkparm),
   also from a Blitz library compiled with -mregparm=2: there the module is
   compiled with -mregparm=0 (libs/covlib), as libgcov's stream code it
   calls and that calls back into it */
#define GCOVW_CALL __attribute__((stkparm))

/* the head of the program's or library's table (gcovtab.c) */
extern const struct gcovw_table gcovw_table;

/* a valid head at p (magic, self, an end after it) */
BOOL GCOVW_CALL gcovw_table_ok(const struct gcovw_table *p);

/* the gcov data of the table t as TEST:cov/NAME-N.gcs */
void GCOVW_CALL gcovw_write(const char *name, const struct gcovw_table *t);

/* every table in [from, to) (on even addresses) into one file as
   gcovw_write (none if there is no table); the number of tables */
ULONG GCOVW_CALL gcovw_scan(const char *name, const UBYTE *from, const UBYTE *to);

#endif
