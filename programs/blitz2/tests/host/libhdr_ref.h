/*
 * libhdr_ref.h - the compaction of src/libhdr.c before task 6.6 (quadratic
 * in the relocations), the reference of test_libhdr (libhdr_ref.c).
 */
#ifndef LIBHDR_REF_H
#define LIBHDR_REF_H

#include "libhdr.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief libhdr_compact as before task 6.6: the same arguments without
 *         the work area, the same result. */
uint32_t libhdr_compact_ref(uint8_t *h, uint32_t lim, const uint8_t *rel, uint32_t nrel, int apply);

#ifdef __cplusplus
}
#endif

#endif
