/*
 * gcovlibs.h - the gcov data of the libraries the test programs load, in
 * the coverage configuration (BL_GCOV; openspec change coverage-ted-libs,
 * D2): each loader names the memory of a library it loaded
 * (bl_gcov_add), and before that memory goes, or after a test program,
 * bl_gcov_flush writes the gcov tables found in it (shared/cov/gcovw.h)
 * to TEST:cov/libs-N.gcs, one file per call, and forgets them.  The
 * original libraries have no table.  Without BL_GCOV both do nothing.
 */
#ifndef GCOVLIBS_H
#define GCOVLIBS_H

#ifdef __cplusplus
extern "C" {
#endif

#ifdef BL_GCOV
void bl_gcov_add(const void *code, unsigned long size);
void bl_gcov_flush(void);
#else
static inline void bl_gcov_add(const void *code, unsigned long size)
{
    (void)code;
    (void)size;
}
static inline void bl_gcov_flush(void)
{
}
#endif

#ifdef __cplusplus
}
#endif

#endif
