/*
 * libent.h - the entry table of a library as pure C (no AmigaOS call, no
 * asm counterpart; change acidlibs-on-demand, design D14): the words of
 * its code that the compiler reads at the start of a routine outside the
 * library's copy in the library area, taken at load from the library's
 * image and kept with its header, so that no read of 2 or 4 bytes goes to
 * the library file; and its tokejsr table (design D15, below).  Compiled
 * into blitz2_core and into the host test
 * programs/blitz2/tests/host/test_libent.cpp.
 *
 * The routines are those of the sub records of the header (libhdr.h): the
 * error check before, the routine and the error check after, bit 0
 * cleared (a flag).  At a routine the readers (tokecode, doajsr2, ajsruse)
 * read its first word; a word $A0xx is a prefix: $A001 is followed by the
 * long offset of the Blitz mode variant (read; the Blitz mode goes on
 * there, the Amiga mode behind the long), any other $A0xx by the length
 * of the inline code (read) and the next word; behind the last prefix the
 * inline code of the length of the last $A000 prefix on the way is read
 * word by word (at least one word).  The table holds every word of those
 * reads on every way, in the order of their offsets.
 *
 * Its form (big-endian, at an even address): a word, the number of words
 * n; then n items, each a byte d and the word: the word's offset is the
 * one of the item before (for the first: the code start) + 2 * d; d = 0:
 * the offset follows as a word in front of the word.  Offsets are library
 * offsets (from the start of the hunk, as in the file), even and below
 * $10000.
 */
#ifndef LIBENT_H
#define LIBENT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The longs of the work area libent_build needs for a header of
 *         hdrlen bytes: the three routines of each sub record (at least
 *         14 bytes of the header), then the offsets of the table's words
 *         (more than that only for long inline code or many prefixes:
 *         then no table). */
#define LIBENT_WORK(hdrlen) ((hdrlen) / 4 + 16)

/** @brief The offsets of the words of the table of the hunk h of lim
 *         bytes, whose header of hdrlen bytes (as in the file or
 *         compacted by libhdr_compact) is followed by its code at the file
 *         offsets from cs on (h + cs is the code start), into work (nwork
 *         longs, at least LIBENT_WORK(hdrlen)), in the order of their
 *         offsets.  A way is followed while it stays in the code, at even
 *         offsets below $10000, and for at most 16 prefixes (the words
 *         behind are read from the file).
 *  @return the number of offsets; *size the bytes of the table (0: no
 *          table: no routine, more than $FFFF words, the work area too
 *          small or a broken header). */
uint32_t libent_build(const uint8_t *h, uint32_t lim, uint32_t hdrlen, uint32_t cs, uint32_t *work,
                      uint32_t nwork, uint32_t *size);

/** @brief Writes the table of the n offsets libent_build left in work,
 *         with the words of h, to out (the size libent_build gave, an even
 *         address). */
void libent_write(const uint8_t *h, uint32_t cs, const uint32_t *work, uint32_t n, uint8_t *out);

/** @brief The bytes [off, off + len) of the code from the table tab of a
 *         library whose code starts at cs into buf.
 *  @return 1, or 0 when the table does not hold every word of them (off
 *          or len odd, len 0, a word missing). */
int libent_get(const uint8_t *tab, uint32_t cs, uint32_t off, uint8_t *buf, uint32_t len);

/*
 * The tokejsr table of a library (design D15): the token calls of its
 * code, which uselib3a hands to handlejsrs in the measuring pass of "make
 * smallest code" without reading the code.  A relocation of the code
 * whose word is negative (bit 15) is a tokejsr: that word is the form
 * (bit 14: Blitz mode), the next the token.  Its form (big-endian, at an
 * even address): a word, the number of entries n; then n entries of two
 * words, the form with bit 15 set when every relocation of the entry lies
 * in the error check area (from the header's errchkoff on), and the
 * token.  One entry per distinct form, token and error check flag, in the
 * order of the first relocation of each.  n = LIBTOK_NONE: no table (a
 * relocation in a header libhdr_compact did not compact, whose word the
 * compiler reads from the header in memory).
 */
#define LIBTOK_NONE 0xffffu

/** @brief The tokejsr table of the hunk h of lim bytes, whose header of
 *         hdrlen bytes (compacted by libhdr_compact, or as in the file:
 *         hdrlen == cs) is followed by its code at the file offsets from cs
 *         on, with the nrel relocations rel (big-endian longs, each
 *         addressing a long of the hunk), written to out (an even
 *         address) unless out is NULL.
 *  @return the table's bytes (at least 2) */
uint32_t libtok_build(const uint8_t *h, uint32_t lim, uint32_t hdrlen, uint32_t cs, const uint8_t *rel,
                      uint32_t nrel, uint8_t *out);

/** @brief The entries of the tokejsr table tab; LIBTOK_NONE: none. */
uint32_t libtok_count(const uint8_t *tab);

/** @brief The bytes of the tokejsr table tab. */
uint32_t libtok_size(const uint8_t *tab);

#ifdef __cplusplus
}
#endif

#endif
