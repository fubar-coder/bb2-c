/*
 * blitzlib.h - Blitz Basic 2 library files: reading the header and the
 * token table (layout: blitz2.s fixlibs), and the
 * checks of a library file built from C (the former mkblitzlib.py of bb2).
 */
#ifndef BLITZLIB_H
#define BLITZLIB_H

#include <stdio.h>
#include "hunk.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A form of a statement, function or command (`!args`,
    `!repargs`): the arguments it takes. */
struct blitzlib_form {
    uint16_t head;              /* first<<12 | num<<8 | count: count arguments,
                                   of them num from index first repeated
                                   (`!repargs`; 0 = no repetition) */
    const uint8_t *types;       /* the count argument types, inside the code
                                   (blitzlib.h of the libraries: BL_WORD ...
                                   with the flags BL_VARPTR ...) */
};

/** @brief An entry of the token table. */
struct blitzlib_entry {
    uint32_t offset;            /* of the entry in the code */
    uint16_t kind;              /* 8 dumtoke, &4 AmigaOS call, &$F 0 nullsub,
                                   else statement/function/command (low 2 bits
                                   1/2/3, +8 typed by the suffix, the high
                                   byte the result type) */
    const char *name;           /* inside the code (0-terminated); NULL for nullsubs */
    const char *help;
    unsigned form;              /* statement/function/command: the first of
                                   its forms in blitzlib.forms */
    unsigned nforms;            /*   and their number */
    uint16_t oslib;             /* AmigaOS call: the library whose init result is the base */
    int16_t lvo;                /*   the offset of the call */
    const uint8_t *regs;        /*   the argument registers (bit 4 address
                                     register, bits 0-2 the number), inside
                                     the code */
    unsigned nregs;             /*   their number */
};

/** @brief A library as read by blitzlib_read (blitzlib_free). */
struct blitzlib {
    const uint8_t *code;       /* the code hunk */
    uint32_t size;
    uint16_t libnum;            /* header +4 */
    uint32_t error;             /* header +$2C: start of the error check area, 0 = none */
    unsigned nentries;
    struct blitzlib_entry *entries;
    uint32_t libfin;            /* offset of !libfin's toke field, 0 if the long is 0 */
    const char *object;         /* !libfin: the name its toke points to (the
                                   object of an object library), NULL if
                                   there is none or it is not a string */
    uint16_t defmax;            /* !libfin: the default maximum of the objects */
    unsigned nforms;
    struct blitzlib_form *forms;    /* the forms of all entries */
    unsigned nsubs;
    uint32_t *subs;             /* the !subs of all forms and nullsubs: the
                                   offsets of their Dc.l error1,code,error2 */
    uint32_t codestart;         /* first byte behind the token table */
    uint8_t *mask;              /* per byte of [0, codestart): BLITZLIB_* */
};

/** @brief The declaration part (header, token table, !libfin) byte by
    byte, for comparing two builds of a library (blitzlib_compare). */
enum {
    BLITZLIB_DECL,              /* declaration: must be equal */
    BLITZLIB_IGNORE,            /* filled in at run time (next.l, nummer.w,
                                   the long behind the entry kind) or padding */
    BLITZLIB_CODE               /* a code offset (long): only set or not */
};

/**
 * @brief Read header and token table of a library's code hunk
 *        (bounds-checked).
 * @param h       the code hunk
 * @param lib     out: the library (empty on an error)
 * @param err     the message of an error
 * @param errlen  the size of err
 * @return 0 = ok, -1 = broken
 */
int blitzlib_read(const struct hunk *h, struct blitzlib *lib, char *err, size_t errlen);

/** @brief Free what blitzlib_read filled in. */
void blitzlib_free(struct blitzlib *lib);

/**
 * @brief The checks of a library file.
 *
 *   - one hunk, code, relocations only into that hunk
 *   - starts with the library header: MOVEQ #0,d0:RTS (libmacs) or 4 zero
 *     bytes (AmigaOS call libraries of deflibs)
 *   - header and token table read (blitzlib_read)
 *   - a user library (libnum without bit 15): no entry with a token
 *     (statement, function, command, AmigaOS call, dumtoke) behind the
 *     127th entry, counted as blitz2.s fixlibs counts (every entry,
 *     nullsubs included, from libnum*128+1): a token behind the block is
 *     the next library's number, found in this library only while that
 *     number is free (#960); nullsubs there are allowed (init, finit, the
 *     object handlers of !libfin)
 *   - no relocation from the normal code into the error check area (that
 *     area is cut away when the debugger is off; the originals do it, e.g.
 *     memlib err1 -> mess1, the port has them fixed since 2026-10-31)
 *   - an error check of the !subs (error1, error2; error1 + 1 of a
 *     Blitz mode only routine) in the error check area that is the thunk
 *     of a C check function (MOVEM.l regs,-(a7):JSR f, BLITZ_ERRCHK_THUNK)
 *     calls into the error check area, also through the Blitz/Amiga pair
 *     of BLITZ_ERRCHK_AB ($A001, Dc.l blitz, JMP amiga): a check function
 *     in the normal code is kept in every program, also without the
 *     debugger (#1056).  Checks in the normal code are not reported (some
 *     originals keep them there, e.g. maxlenlib, whose header has no error
 *     check area)
 *
 * @param lf    the library file
 * @param name  the prefix of the messages
 * @param out   the errors
 * @return 0 = ok, 1 = error
 */
int blitzlib_check(const struct loadfile *lf, const char *name, FILE *out);

/** @brief Results of blitzlib_reserved. */
enum blitzlib_reserve {
    BLITZLIB_RESERVE_OK,        /* not 32 or 33, or the literal library */
    BLITZLIB_RESERVE_32,        /* library 32: reserved */
    BLITZLIB_RESERVE_33,        /* library 33 that is not the literal library */
    BLITZLIB_RESERVE_ALLOWED    /* library 33 allowed by the caller */
};

/**
 * @brief The reservation of the first byte $90 (#1018, docs/token-table.md):
 *        libraries 32 and 33 are reserved for the literal characters.
 *        Library 32 is refused; library 33 only if it is the literal library
 *        (literallib: 127 dummy tokens, kind 8, entry n named by the one
 *        character $80 + n) - or allow33 is set (RIDosLib in the RWE
 *        variants, an exception the caller names).
 * @param lib      the library (blitzlib_read)
 * @param allow33  1: any library 33 is allowed
 * @return an enum blitzlib_reserve
 */
int blitzlib_reserved(const struct blitzlib *lib, int allow33);

/** @brief The library is the literal library (see blitzlib_reserved). */
int blitzlib_is_literallib(const struct blitzlib *lib);

/**
 * @brief Compare the declaration parts of two builds of a library.
 *
 * The rules of bb2 biglib.py compare: header, entries (kind, forms with
 * argument types, libs, names, help texts, AmigaOS calls with registers),
 * !libfin; code offsets only set/not set; the number of relocations inside
 * the declaration part.
 *
 * Compared by structure, each part from its own offset: the header with
 * the header, entry k with entry k (the entries both have), the end of
 * the table ($FFFF and !libfin) with the end of the table, so a longer
 * entry does not move the comparison of those behind it. Per part one
 * message for its first difference, "NAME: PART +$I: ..." (PART "header",
 * "entry K NAME" - with the token number "($NNNN)" in a library with bit
 * 15 of its number set, "(nullsub)" for a nullsub - or "end of the
 * table", I the offset inside the part, two digits in the header):
 * "$XX != $YY" for two declaration bytes, "code offset set in only one of
 * them", or for bytes of different kinds the kinds, e.g. "declaration
 * byte $02 != code offset" (only a declaration byte is printed with its
 * value; the others are "code offset" and "run time byte"). A part of
 * another length is a message of its own, "NAME: PART: $LA != $LB bytes".
 * Then the number of entries, the length of the declaration part and the
 * number of its relocations, if they differ.
 *
 * @param orig  the code hunk of one build
 * @param other the code hunk of the other
 * @param name  the prefix of the messages
 * @param out   the differences
 * @return the number of differences (-1 = a library does not read,
 *         message to out)
 */
int blitzlib_compare(const struct hunk *orig, const struct hunk *other, const char *name, FILE *out);

/**
 * @brief Write the declaration part of a library as text (the declaration
 *        data, e.g. tests/data/declarations/).
 *
 * Only what blitzlib_compare compares: "library<TAB>NUM<TAB>RELOCS" (the
 * relocations inside the declaration part), then "header<TAB>TOKENS", one
 * line per entry of the token table and "end<TAB>TOKENS" (the $FFFF and
 * !libfin). An entry with a name block is
 * "entry<TAB>K<TAB>NAME<TAB>HELP<TAB>TOKENS<TAB>TOKENS" (the bytes before
 * the name and behind the help text's 0), a nullsub (or a name block that
 * is no plain text) "entry<TAB>K<TAB>-<TAB>TOKENS". NAME and HELP are
 * written as they are, a backslash as "\\" and any other byte that is not
 * printable ASCII as "\xHH" (so the text gives back the same bytes);
 * TOKENS two characters per byte: hex digits for a declaration byte, ".."
 * for a byte filled in at run time or padding, "++++++++" / "--------" for
 * a code offset that is set / zero (no code, no code offsets).
 *
 * @param h       the code hunk of the library
 * @param out     the text
 * @param err     the message of an error
 * @param errlen  the size of err
 * @return 0 = ok, -1 = the library does not read
 */
int blitzlib_decls_write(const struct hunk *h, FILE *out, char *err, size_t errlen);

/** @brief Libraries read back from declaration data: code hunks holding
    only the declaration part (code offsets 1 or 0, the run time bytes 0),
    which blitzlib_compare compares like the libraries. */
struct blitzlib_decls {
    size_t n;
    struct hunk *hunks;
};

/**
 * @brief Read declaration data of blitzlib_decls_write (any number of
 *        libraries; '#' comments and empty lines).
 * @param text    the data
 * @param len     its length
 * @param d       out: the libraries (blitzlib_decls_free)
 * @param err     the message of an error
 * @param errlen  the size of err
 * @return 0 = ok, -1 = broken (a line, or a library that does not read
 *         or does not end where its text ends)
 */
int blitzlib_decls_parse(const char *text, size_t len, struct blitzlib_decls *d, char *err,
                         size_t errlen);

/** @brief Free the libraries of blitzlib_decls_parse. */
void blitzlib_decls_free(struct blitzlib_decls *d);

/**
 * @brief Split a list of intended differences into its lines (in place).
 *
 * One message line of blitzlib_compare per line, exactly as printed
 * (without the newline); empty lines and lines beginning with `#` are
 * skipped.
 *
 * @param text   the list, 0-terminated; its newlines become 0
 * @param lines  the lines found (pointers into text)
 * @param max    room in lines
 * @return the number of lines, -1 if there are more than max
 */
long blitzlib_intended_list(char *text, const char **lines, size_t max);

/**
 * @brief Take the intended differences out of the messages of
 * blitzlib_compare.
 *
 * A message line equal to one of the intended differences is printed as
 * "intended: LINE" and not counted; the other lines are copied as they
 * are.
 *
 * @param msgs      the messages of blitzlib_compare (lines, 0-terminated)
 * @param intended  the intended differences (blitzlib_intended_list)
 * @param n         their number
 * @param seen      per intended difference: set to 1 when found
 * @param out       the other lines and the intended ones found
 * @return the number of the other lines (differences not intended)
 */
int blitzlib_intended(const char *msgs, const char *const *intended, size_t n,
                      unsigned char *seen, FILE *out);

/**
 * @brief Report the intended differences that did not occur (stale
 * entries of the list).
 *
 * Prints "intended difference not found: LINE" for every entry whose seen
 * flag is still 0.
 *
 * @param intended  the intended differences (blitzlib_intended_list)
 * @param n         their number
 * @param seen      per intended difference: 1 = found (blitzlib_intended)
 * @param out       the messages
 * @return the number of stale entries (each one counts as a difference)
 */
int blitzlib_intended_stale(const char *const *intended, size_t n, const unsigned char *seen,
                            FILE *out);


#ifdef __cplusplus
}
#endif

#endif
