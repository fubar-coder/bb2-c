/*
 * libunits.h - the unit table of a Blitz library (NAME.lunits; change
 * compilerlib-routine-linking, design D3 and D5; docs/formats.md, "Unit
 * table"): the ranges of a library's code that can be linked on their own
 * (units), the references between them, and the placement of a unit with
 * the units it references (its closure) into a program's library area.
 *
 * Shared like shared/xtra: every user compiles libunits.c itself with its
 * own options - blitz2 (programs/blitz2, the core), the host tool
 * blitzlib units and the host tests (tools/lib/libunits).  C99, no libc.
 *
 * The format (big-endian; written by blitzlib units from a C build, by
 * blitz2 for a library it assembles from BB2 source later, #1372; it holds
 * only what any assembler of the library can give: ranges, flags and the
 * places of the longs that reference another unit):
 *
 *   header, LIBUNITS_HEADSIZE bytes
 *     +0  magic LIBUNITS_MAGIC ("LUNT")
 *     +4  version (word) LIBUNITS_VERSION
 *     +6  library number (word)
 *     +8  the length of the library's code: from the end of its header
 *         (behind the token table) to the end of the code hunk, in bytes
 *     +12 the CRC-32 (IEEE 802.3) of those bytes as in the file, before
 *         any relocation
 *     +16 the number of units
 *     +20 the number of relocations
 *   per unit, LIBUNITS_UNITSIZE bytes, sorted by start, not overlapping
 *     +0  start: its first byte, an offset in the code hunk (as the
 *         offsets of the token table)
 *     +4  end: the offset behind its last byte
 *     +8  the index of its first relocation (the relocations of a unit
 *         run up to the first of the next unit, or to the end)
 *     +12 flags: LIBUNITS_ERRCHK, the unit lies in the error check area
 *   per relocation, LIBUNITS_RELOCSIZE bytes, sorted by site per unit
 *     +0  site: the offset of the long in the code hunk; the long holds
 *         the offset of its target in the code hunk, as in the file
 *     +4  the index of the target unit
 *
 * A table belongs to the library whose number, code length and CRC-32 it
 * names (libunits_match); a loader ignores one that does not match and
 * links the library whole.  blitz2 compares number and length only; the
 * CRC is computed in the build (blitzlib units), never at run time.
 */
#ifndef LIBUNITS_H
#define LIBUNITS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LIBUNITS_MAGIC     0x4C554E54UL    /* "LUNT" */
#define LIBUNITS_VERSION   1
#define LIBUNITS_HEADSIZE  24
#define LIBUNITS_UNITSIZE  16
#define LIBUNITS_RELOCSIZE 8
#define LIBUNITS_ERRCHK    1UL             /* unit flag: in the error check area */
#define LIBUNITS_NONE      0xFFFFFFFFUL    /* no unit */

/** @brief A unit table read by libunits_read: its fields, the units and
    relocations left in the table's bytes (read with the accessors). */
struct libunits {
    const unsigned char *data;  /* the table */
    uint32_t size;              /* its size in bytes */
    uint16_t libnum;
    uint32_t codelen;
    uint32_t crc;
    uint32_t nunits;
    uint32_t nrelocs;
};

/**
 * @brief Read a unit table and check its form: magic and version, the
 *        counts within the size, every unit not empty, the units sorted
 *        and not overlapping, the relocation indices rising and within
 *        the count, every relocation's long inside its unit and its
 *        target a unit.
 * @param t     out: the table (it points into data, which must stay)
 * @param data  the table's bytes
 * @param size  their number
 * @return 0 = ok, -1 = no valid table (t then unusable)
 */
int libunits_read(struct libunits *t, const void *data, uint32_t size);

/**
 * @brief Does the table belong to the library?
 * @param t        the table
 * @param libnum   the library's number
 * @param codelen  the length of its code (end of the header to the end
 *                 of the code hunk)
 * @param crc      the CRC-32 of that code, or NULL: not compared (blitz2,
 *                 which never computes it)
 * @return 1 = it matches, 0 = it does not
 */
int libunits_match(const struct libunits *t, uint16_t libnum, uint32_t codelen,
                   const uint32_t *crc);

/** @brief The start of unit u. */
uint32_t libunits_start(const struct libunits *t, uint32_t u);
/** @brief The end of unit u (behind its last byte). */
uint32_t libunits_end(const struct libunits *t, uint32_t u);
/** @brief The flags of unit u (LIBUNITS_ERRCHK). */
uint32_t libunits_flags(const struct libunits *t, uint32_t u);
/** @brief The index of the first relocation of unit u. */
uint32_t libunits_relfirst(const struct libunits *t, uint32_t u);
/** @brief The index behind the last relocation of unit u. */
uint32_t libunits_relend(const struct libunits *t, uint32_t u);
/** @brief The site of relocation r: the offset of its long. */
uint32_t libunits_relsite(const struct libunits *t, uint32_t r);
/** @brief The target unit of relocation r. */
uint32_t libunits_reltarget(const struct libunits *t, uint32_t r);

/**
 * @brief The unit that holds the offset off (a binary search).
 * @return its index, LIBUNITS_NONE if no unit holds off
 */
uint32_t libunits_find(const struct libunits *t, uint32_t off);

/** @brief What libunits_place does with the program: the caller's
    library area, its copy rule and its relocation list. */
struct libunits_ops {
    void *ctx;
    /** copy the len bytes of the library at offset off to the program
        address dest (beyond its buffer the caller copies nothing: blitz2's
        data1at/nomemleft rule) */
    void (*copy)(void *ctx, uint32_t off, uint32_t len, uint32_t dest);
    /** the long of the library at offset off as in the file */
    uint32_t (*readl)(void *ctx, uint32_t off);
    /** write the relocated long value at the program address dest (the
        caller writes nothing where it copied nothing) */
    void (*writel)(void *ctx, uint32_t dest, uint32_t value);
    /** a program relocation at the program address dest (also where
        nothing was copied: the sizes and the list still count) */
    void (*reloc)(void *ctx, uint32_t dest);
};

/**
 * @brief Place unit u and its closure into the library area.
 *
 * A unit that has an address keeps it (placing twice does nothing).
 * Otherwise it gets the address *lib (word-aligned), *lib advances by its
 * length rounded up to a word, and its bytes are copied (ops->copy).  Then
 * the units placed and not yet done are taken in the order of their
 * addresses (a work list, no recursion): for each relocation of such a
 * unit its target V is placed the same way (address first, so that a
 * cycle ends), the long is rewritten to addr(V) + (value - start(V))
 * (ops->writel) and a program relocation is added (ops->reloc).  The order
 * of placement depends only on u and the table, so two passes that place
 * the same units in the same order give the same addresses.
 *
 * @param t     the table
 * @param addr  per unit its program address, 0 = not placed (the
 *              caller's, cleared at the start of a pass); bit 0 is set
 *              while a placed unit's relocations are not done
 * @param u     the unit (< t->nunits)
 * @param lib   the next free address of the library area, advanced
 * @param ops   copy, long and relocation
 * @return the program address of unit u
 */
uint32_t libunits_place(const struct libunits *t, uint32_t *addr, uint32_t u, uint32_t *lib,
                        const struct libunits_ops *ops);

#ifdef __cplusplus
}
#endif

#endif
