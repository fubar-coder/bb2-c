/*
 * libhdr.h - the header of a Blitz library as pure C (no AmigaOS call, no
 * asm counterpart; change acidlibs-on-demand, design D4 and D5): the walk
 * of its token table as fixlibs (asmlibs.c) does it, with bounds checks;
 * the compaction of the header without its help texts; the help text of
 * one entry in a header as in the file.  Compiled into blitz2_core and
 * into the host tests programs/blitz2/tests/host/test_libhdr.cpp.
 *
 * A library in a file (one of a BigLib group such as acidlibs, behind its
 * length long, or a userlib file) is its image: 32 bytes of hunk header
 * (HUNK_HEADER .. HUNK_CODE and the hunk's size in long words), the hunk,
 * and for a hunk with relocations HUNK_RELOC32 (count, hunk 0, the
 * offsets, 0) and HUNK_END.  The hunk is the library: struct blitzlib
 * (48 bytes, structs.h), the token table, the max-info block, the code.
 * Offsets below are offsets from the start of the hunk (the "library
 * offsets" of struct blitzlib's fields and of the relocations); the code
 * starts at the end of the max-info block (fixlibs' maxinfo).  Words and
 * longs are big-endian, at even offsets of an even-aligned buffer.
 */
#ifndef LIBHDR_H
#define LIBHDR_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LIBHDR_STRUCT    48     /* struct blitzlib in front of the token table */
#define LIBHDR_INITSUB   22     /* its fields that may point into the header */
#define LIBHDR_FINITSUB  28
#define LIBHDR_LIBFIN    26     /* the !libfin block: five longs and three
                                   words in front of the code start */
#define LIBHDR_RELOC32   0x3ec

/** @brief Where the parts of a library image lie. */
struct libhdr_file {
    uint32_t hunk;              /**< offset of the hunk in the image (32) */
    uint32_t hunklen;           /**< bytes of the hunk */
    uint32_t relocs;            /**< offset of the first relocation offset
                                     in the image; 0: no relocations */
    uint32_t nrelocs;           /**< number of relocations */
};

/** @brief The parts of the library image img of len bytes into *f.  The
 *         hunk must lie in the image; relocations are taken from a
 *         HUNK_RELOC32 block right behind it (more than 12 bytes behind
 *         the hunk, as linklibgroup takes them), which must lie in the
 *         image and whose every offset must address a long in the hunk.
 *  @return 0, or -1 for a broken image. */
int libhdr_split(const uint8_t *img, uint32_t len, struct libhdr_file *f);

/** @brief One entry of the token table. */
struct libhdr_ent {
    uint32_t start;             /**< its kind word */
    uint32_t node;              /**< its token node (next, number, name,
                                     help text); 0: a sub without one
                                     (kind & 15 == 0) */
    uint32_t help;              /**< its help text; 0 without a node */
    uint32_t end;               /**< the next entry */
    uint16_t kind;
};

/** @brief Called for every sub record (the 12 bytes error1, code,
 *         error2 behind a register list) the walk passes. */
typedef void (*libhdr_subfn)(void *ctx, uint32_t pos);

/** @brief The entry at *pos of the header h of lim bytes (the first at
 *         LIBHDR_STRUCT).
 *  @return 1: the entry into *e, *pos at the next one; 0: the end of the
 *          token table at *pos (e->start = *pos); -1: the entry runs past
 *          lim. */
int libhdr_next(const uint8_t *h, uint32_t lim, uint32_t *pos, struct libhdr_ent *e,
                libhdr_subfn sub, void *ctx);

/** @brief What the walk of a whole header found. */
struct libhdr_info {
    uint32_t codestart;         /**< the end of the max-info block */
    uint32_t endword;           /**< the end word of the token table */
    uint32_t libfin;            /**< the !libfin block; 0: none */
    uint32_t helptext;          /**< bytes of help text, without the NULs */
    uint16_t entries;           /**< entries (= the token range) */
    uint16_t tokens;            /**< entries with a token node */
};

/** @brief Walks the header h of lim bytes to the code start, as fixlibs.
 *  @return 0 and *info, or -1 when the header runs past lim. */
int libhdr_walk(const uint8_t *h, uint32_t lim, struct libhdr_info *info);

/** @brief The help text of entry n (token - first token of the library)
 *         of the header h of lim bytes as in the file.
 *  @return its offset, its length (without the NUL) into *len; 0: no
 *          such entry, an entry without a token node, or a broken
 *          header. */
uint32_t libhdr_help(const uint8_t *h, uint32_t lim, uint16_t n, uint32_t *len);

/** @brief The longs of the work area libhdr_compact needs for a header
 *         whose code starts at cs: three per entry with a token node (at
 *         least 14 bytes of the header) and one per sub record (at least
 *         14 bytes), so fewer than one per 4 bytes; and a bit per byte. */
#define LIBHDR_WORK(cs) ((cs) / 4 + (cs) / 32 + 2)

/** @brief Compacts the header of the hunk h of lim bytes in place: every
 *         help text becomes the empty string (name, 0, 0, padded to
 *         even), every header long that one of the nrel relocations at
 *         rel (big-endian longs, as in the file) marks and whose value
 *         lies below the code start is mapped to its new place.  Refused
 *         (nothing changed) when the header is broken; a relocation does
 *         not address a long in the hunk; a header relocation lies at an
 *         odd offset or in a help text that loses bytes, or its long is
 *         negative (bit 31: the compiler takes the high word of a header
 *         relocation's long as not negative, since its position in a
 *         compacted header is no longer that of the file); a relocation of
 *         a mapped long is there twice or lies outside struct blitzlib,
 *         the sub records and the max-info block (where the walk reads
 *         the table); a mapped value points into a help text that loses
 *         bytes; initsub, finitsub or a long of !libfin points into the
 *         header without a relocation; or a mapped long overlaps another
 *         relocation (the result would depend on their order).  One walk of the header and two passes over
 *         the relocations (design D13).
 *  @param apply 0: only the checks, h is not changed.
 *  @param work  a work area of nwork longs, at least LIBHDR_WORK(the code
 *         start of h as libhdr_walk gives it); refused when too small.
 *  @return the new code start (the length of the compacted header), 0
 *          when refused.  The bytes from it up to the old code start are
 *          undefined, those from the old code start on unchanged. */
uint32_t libhdr_compact(uint8_t *h, uint32_t lim, const uint8_t *rel, uint32_t nrel, int apply,
                        uint32_t *work, uint32_t nwork);

#ifdef __cplusplus
}
#endif

#endif
