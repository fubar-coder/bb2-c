/*
 * libcode.h - the original bytes of a library's code after uselib3a has
 * copied and relocated it into the program's library area, as pure C (no
 * AmigaOS call, no asm counterpart; change acidlibs-on-demand, design
 * D3 (a) and D4).  Compiled into blitz2_core and into the host test
 * programs/blitz2/tests/host/test_libcode.cpp.
 *
 * Offsets are library offsets (from the start of the library's hunk, as
 * in libhdr.h and the relocations).  uselib3a copies the code from codeoff
 * (the code start in the file) on to outaddr; it adds outaddr - codeoff to
 * the long of every relocation it applies.  The bytes it did not copy
 * (the error check area without runtime error checking, those past the
 * end of a full library area) and those in front of the code start come
 * from the fallback reader.
 */
#ifndef LIBCODE_H
#define LIBCODE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Reads the bytes [off, off + len) of the library as in its file
 *         into buf.  @return 0, or not 0 when they cannot be read. */
typedef int (*libcode_reader)(void *ctx, uint32_t off, uint8_t *buf, uint32_t len);

/** @brief A library's copy in the library area. */
struct libcode {
    const uint8_t *copy;        /**< the copy: the byte of offset codeoff */
    uint32_t outaddr;           /**< its address as the relocation used it */
    uint32_t codeoff;           /**< the code start in the file */
    uint32_t copyend;           /**< the offset behind the last copied byte */
    const uint32_t *relocs;     /**< the relocations uselib3a applied:
                                     offsets of their longs, each in the
                                     copied range */
    uint32_t nrelocs;
    libcode_reader read;        /**< the fallback for the bytes not copied */
    void *ctx;
};

/** @brief The bytes [off, off + len) of the library as in its file into
 *         buf: from the copy with the applied relocations undone, the rest
 *         through the fallback reader.
 *  @return 0, or -1 when the fallback fails. */
int libcode_read(const struct libcode *c, uint32_t off, uint8_t *buf, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif
