/*
 * lumake.h - the unit table of a Blitz library built from C (blitzlib
 * units; change compilerlib-routine-linking, design D4): the units and
 * the references between them from the library's objects as the
 * toolchain's objdump prints them (sections, symbols, relocations), the
 * places of the sections from the link map, and the checks against the
 * library file.  The table's format and its placement: shared/libunits.
 *
 * A unit is an input section of the link with contents, other than the
 * header (.blitzlib.head): its range in the code hunk from its place to
 * its place plus its size.  The target unit of a relocation is the
 * section the relocation names (exact also for a pointer to the end of an
 * object, which the long's value alone would put into the next unit), or
 * the section of the symbol it names.
 *
 * lumake_build refuses (and writes no table), naming the unit and the
 * offending reference:
 *   1  the units do not cover the code from the end of the header to the
 *      end of the library, or a byte between them is not 0;
 *   2  a unit crosses the start of the error check area;
 *   3  a token entry (error1, code, error2) does not lie in a unit;
 *   4  a reference between two sections is not an absolute long (a
 *      PC-relative one would not survive placing the units apart);
 *   5  the relocations of the units, placed by the map, are not exactly
 *      the library file's relocations behind the header, or a relocated
 *      long does not point into its target section;
 *   6  a relocation targets the header (the token table, blitz_tok, a
 *      token call ALibJsr/BLibJsr included) or a symbol no object of the
 *      library defines;
 *   7  the library has init, finit, a !libfin block (max block, object
 *      handlers) or an inline ($A000) or Blitz/Amiga ($A001) entry;
 *   8  a unit of the normal code references a unit of the error check
 *      area.
 * It cannot see a unit that falls through into the next one without a
 * relocation (BL_ASM_FUNC_ requires every block to end with its own
 * return; tools/blitzlib/README.md).
 */
#ifndef LUMAKE_H
#define LUMAKE_H

#include <stdint.h>
#include <stdio.h>
#include "libunits.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LUMAKE_HEAD ".blitzlib.head"   /* the header section: no unit */
#define LUMAKE_NONE 0xFFFFFFFFUL

/** @brief A section of an object (objdump -h), placed by the map. */
struct lumake_section {
    char *object;               /* the object: archive member or file name */
    char *name;
    uint32_t size;
    int known;                  /* from objdump (else only in the map) */
    int placed;                 /* in the map */
    uint32_t addr;              /* its place in the code hunk */
};

/** @brief A relocation of a section (objdump -r). */
struct lumake_reloc {
    uint32_t section;           /* the section it is in (index) */
    uint32_t offset;            /* in that section */
    char *type;                 /* objdump's type, RELOC32 for an absolute long */
    char *value;                /* the section or symbol it names */
};

/** @brief A symbol of an object (objdump -t). */
struct lumake_symbol {
    char *object;
    char *name;
    uint32_t section;           /* its section (index), LUMAKE_NONE undefined */
};

/** @brief The objects of a library and their places. */
struct lumake_objects {
    struct lumake_section *sections;
    uint32_t nsections;
    struct lumake_reloc *relocs;
    uint32_t nrelocs;
    struct lumake_symbol *symbols;
    uint32_t nsymbols;
};

/**
 * @brief Add the objects that objdump -h -r -t prints for an archive or
 *        objects (its text).
 * @return 0 = ok, -1 = a line it does not understand (err)
 */
int lumake_parse_objdump(struct lumake_objects *o, const char *text, char *err, size_t errlen);

/**
 * @brief Place the sections by a GNU ld link map (-Map): every input
 *        section of the memory map; one that no objdump named is added as
 *        not known.
 * @return 0 = ok, -1 = no memory map or a line it does not understand
 */
int lumake_parse_map(struct lumake_objects *o, const char *text, char *err, size_t errlen);

/** @brief Free the objects. */
void lumake_free(struct lumake_objects *o);

/** @brief A token entry of the library: its !subs (error1, code, error2;
    the values of the longs, 0 = none) - one per form, one of a nullsub. */
struct lumake_entry {
    uint32_t token;             /* its token number */
    unsigned nsubs;
    const uint32_t (*subs)[3];
};

/** @brief What the library file gives (lumake_lib_read). */
struct lumake_lib {
    const uint8_t *code;        /* the code hunk */
    uint32_t size;
    uint16_t libnum;
    uint32_t codestart;         /* behind the token table (the header's end) */
    uint32_t error;             /* start of the error check area, 0 none */
    uint32_t init, finit;       /* header +$16, +$1C */
    uint32_t libfin;            /* a !libfin block (its offset), 0 none */
    const uint32_t *relocs;     /* the file's relocations (offsets) */
    uint32_t nrelocs;
    struct lumake_entry *entries;
    uint32_t nentries;
    uint32_t (*subsbuf)[3];     /* owned (lumake_lib_free) */
};

struct hunk;
struct blitzlib;

/**
 * @brief The library from its code hunk as read by blitzlib_read.
 * @return 0 = ok, -1 = out of memory
 */
int lumake_lib_read(const struct hunk *h, const struct blitzlib *b, struct lumake_lib *lib);

/** @brief Free what lumake_lib_read allocated. */
void lumake_lib_free(struct lumake_lib *lib);

/** @brief The CRC-32 (IEEE 802.3, as zlib's crc32) of len bytes. */
uint32_t lumake_crc32(const uint8_t *p, uint32_t len);

/**
 * @brief Make the unit table of a library.
 * @param o      its objects, placed
 * @param lib    its file
 * @param table  out: the table (malloc'd; NULL on a refusal)
 * @param size   out: its size
 * @param err    the findings, one line each, prefixed with name
 * @param name   the prefix of the messages
 * @return 0 = ok; else the number of the first refusal (1 to 8, above);
 *         -1 = out of memory
 */
int lumake_build(const struct lumake_objects *o, const struct lumake_lib *lib, uint8_t **table,
                 uint32_t *size, FILE *err, const char *name);

/**
 * @brief Write per token entry its closure: the units the compiler links
 *        for it (its code; its error checks apart), their bytes and names.
 * @param t    the table (of lib)
 * @param o    the objects (the names of the units), may be NULL
 * @param lib  the library
 * @param out  the report
 * @return 0 = ok, -1 = out of memory
 */
int lumake_report(const struct libunits *t, const struct lumake_objects *o,
                  const struct lumake_lib *lib, FILE *out);

/**
 * @brief Does a table belong to a library (number, code length, CRC-32)?
 *        Each mismatch named on err.
 * @return 1 = it does, 0 = it does not
 */
int lumake_match(const struct libunits *t, const struct lumake_lib *lib, FILE *err,
                 const char *name);

#ifdef __cplusplus
}
#endif

#endif
