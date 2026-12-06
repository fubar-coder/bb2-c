/*
 * tokenizer.h - turning source text into tokenised lines, as an object
 * with a rule set (design D2 of the change ab3-mode-g2, spec
 * ab3-compat/tokenizer).
 *
 * A struct tokenizer holds a token list (names and token numbers, in the
 * order the compiler hands them to the editor: its own tokens, then the
 * libraries' - the first entry of a name wins) and a rule set:
 *
 *   TOKENIZER_RULES_AB3  AmiBlitz3 v3.14.0's preproc_Tokenize
 *                        (Sourcecodes/Amiblitz3/Shared/
 *                        preprocessor.include.ab3:358 at 58a11658): names
 *                        match byte for byte (case-sensitive), only whole
 *                        words that start after a separator, "name$"
 *                        before "name", strings and comments copied
 *                        untouched.
 *
 * (A rule set for TED's tokeniser, ted.s:4198 tokit, is reserved for the
 * change that lets TED use this component; TED keeps its own for now.)
 *
 * The functions around it follow AmiBlitz3's way of loading a source
 * (CLIModeSupport.ab3 LoadSource, AmiBlitz3.ab3 read_includeline): the end
 * of the embedded header of a main source and of an include, and the
 * lines of a tokenised main source, cut at 250 characters.
 *
 * Shared code like shared/xtra: every user compiles tokenizer.c itself
 * with its own options (blitz2-ab3 with blitz2's, the host tools natively).  C99
 * on the freestanding headers: no libc, no libgcc (no 32-bit multiply or
 * divide on the 68000), no writable static data, no allocation - the
 * caller gives the memory of the object.
 */
#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The rule sets. */
enum tokenizer_rules {
    TOKENIZER_RULES_AB3 = 1,    /* AmiBlitz3 v3.14.0 (preproc_Tokenize) */
    TOKENIZER_RULES_AB3_LIT = 2 /* the same, and inside a string or a
                                   comment a byte from 128 becomes the
                                   literal character $90 byte
                                   (docs/formats.md 3.2; blitz2-ab3's
                                   loader, spec ab3-compat/strings) */
};

/** @brief Results of the functions (TOKENIZER_OK = 0). */
enum tokenizer_err {
    TOKENIZER_OK,
    TOKENIZER_DUPLICATE,        /* tokenizer_add: the name is there already,
                                   the first entry stays (not an error) */
    TOKENIZER_E_RULES,          /* not an enum tokenizer_rules */
    TOKENIZER_E_BUCKETS,        /* bucket count not a power of 2 (1..65536) */
    TOKENIZER_E_FULL,           /* no entry left */
    TOKENIZER_E_NAME,           /* empty name, or longer than 65535 bytes */
    TOKENIZER_E_SPACE           /* the output buffer is too small */
};

/** @brief Characters of a line of a main source AmiBlitz3 keeps
    (#MAX_Columns, Shared/common.ab3:96). */
#define TOKENIZER_AB3_COLUMNS 250

/** @brief Bytes tokenizer_text and tokenizer_line may write for len bytes
    of text: a name of one letter becomes a 2-byte token, a string or a
    comment at the end of the text gets its 0. */
#define TOKENIZER_BOUND(len) (2 * (size_t)(len) + 2)

/** @brief The first byte of a literal character (TOKENIZER_RULES_AB3_LIT). */
#define TOKENIZER_LITHI 0x90

/** @brief One name of the token list (the caller's memory). */
struct tokenizer_entry {
    const uint8_t *name;        /* the name's bytes (no 0 needed); must stay */
    uint16_t len;               /* its length */
    uint16_t num;               /* the token: written high byte first */
    uint16_t next;              /* the next entry of its bucket + 1, 0 = none */
};

/** @brief The tokeniser: the token list as a hash table over the caller's
    arrays, and the rule set.  Read-only while tokenising. */
struct tokenizer {
    struct tokenizer_entry *entry;
    uint16_t *bucket;           /* first entry + 1 of each bucket, 0 = none */
    uint32_t n, cap;            /* entries used, entries there are */
    uint32_t mask;              /* buckets - 1 */
    uint8_t rules;              /* enum tokenizer_rules */
};

/**
 * @brief Set up an empty tokeniser.
 * @param t        the object
 * @param rules    an enum tokenizer_rules
 * @param entry    room for cap names (at most 65535)
 * @param cap      the entries there are
 * @param bucket   the hash buckets: nbucket words
 * @param nbucket  a power of 2, 1..65536
 * @return TOKENIZER_OK, TOKENIZER_E_RULES or TOKENIZER_E_BUCKETS
 */
int tokenizer_init(struct tokenizer *t, int rules, struct tokenizer_entry *entry, uint32_t cap,
                   uint16_t *bucket, uint32_t nbucket);

/**
 * @brief Add a name to the token list, in the compiler's order.
 * A name that is there already keeps its first token (AmiBlitz3's
 * preproc_QueryTokens): the call changes nothing.
 * @param t     the tokeniser
 * @param name  the name's bytes (kept by reference)
 * @param len   its length
 * @param num   the token number (bit 15 set as in a tokenised source, or
 *              not: it is written as given)
 * @return TOKENIZER_OK, TOKENIZER_DUPLICATE, TOKENIZER_E_NAME or
 *         TOKENIZER_E_FULL
 */
int tokenizer_add(struct tokenizer *t, const uint8_t *name, size_t len, uint16_t num);

/**
 * @brief Look a name up, byte for byte.
 * @param t     the tokeniser
 * @param name  the bytes
 * @param len   their number
 * @param num   the token if found (may be NULL)
 * @return 1 if found, 0 if not
 */
int tokenizer_find(const struct tokenizer *t, const uint8_t *name, size_t len, uint16_t *num);

/**
 * @brief Tokenise a text as AmiBlitz3 tokenises a whole source buffer.
 * Every LF (and every 0 byte) of the text ends a line with a 0; a TAB
 * outside strings and comments becomes a space, CR, DEL and the other
 * control characters are dropped, a byte from 128 becomes '?'; inside a
 * string or a comment every byte stays except TAB (a space).  A word that
 * ends the text (no character behind it) is not looked up, a string or
 * comment that ends it gets its 0 (AmiBlitz3 reads the 0 behind its
 * buffer).  With TOKENIZER_RULES_AB3_LIT a byte from 128 inside a string or
 * a comment is written as the pair TOKENIZER_LITHI byte.
 * @param t    the tokeniser
 * @param src  the text
 * @param len  its length
 * @param dst  the output (not overlapping src)
 * @param cap  its size; TOKENIZER_BOUND(len) is always enough
 * @param out  the bytes written
 * @return TOKENIZER_OK, TOKENIZER_E_SPACE or TOKENIZER_E_RULES
 */
int tokenizer_text(const struct tokenizer *t, const uint8_t *src, size_t len, uint8_t *dst,
                   size_t cap, size_t *out);

/**
 * @brief Tokenise one line: as tokenizer_text of the line followed by its
 *        LF, so the output ends with the line's 0.
 * @param t    the tokeniser
 * @param src  the line without its LF
 * @param len  its length
 * @param dst  the output (not overlapping src)
 * @param cap  its size; TOKENIZER_BOUND(len) is always enough
 * @param out  the bytes written, the 0 included
 * @return as tokenizer_text
 */
int tokenizer_line(const struct tokenizer *t, const uint8_t *src, size_t len, uint8_t *dst,
                   size_t cap, size_t *out);

/**
 * @brief The end of the embedded header of a main source, as AmiBlitz3's
 *        ParseAB3Header finds it (CLIModeSupport.ab3:576): the lines up to
 *        the first one whose letters, '_', '/' and '-' before a '=' read
 *        "/xtra" in any case, that line with its LF included.
 * @param src  the source text
 * @param len  its length
 * @return the bytes of the header, 0 if there is no such line
 */
size_t tokenizer_ab3_header(const uint8_t *src, size_t len);

/**
 * @brief The end of the embedded header of an include, as AmiBlitz3's
 *        SkipXtraHeader finds it (CLIModeSupport.ab3:401): leading lines
 *        with a ';' up to a "/xtra", "/XTRA" or "/Xtra", that line with
 *        its LF included.
 * @param src  the include's text
 * @param len  its length
 * @return the bytes of the header, 0 if there is none (also if a line
 *         without ';' comes first or the end is reached)
 */
size_t tokenizer_ab3_incheader(const uint8_t *src, size_t len);

/**
 * @brief The lines a header of len bytes has (each LF ends one, a last
 *        line without LF counts).
 */
size_t tokenizer_lines(const uint8_t *src, size_t len);

/**
 * @brief One line of a tokenised main source as AmiBlitz3's LoadSource
 *        takes it (CLIModeSupport.ab3:480): the bytes from pos up to the
 *        next 0 or the end, of which at most TOKENIZER_AB3_COLUMNS are
 *        kept.
 * @param tok   the tokenised text (tokenizer_text)
 * @param len   its length
 * @param pos   the start of the line (< len)
 * @param keep  the bytes of the line kept (without its 0)
 * @return the start of the next line (len after the last one)
 */
size_t tokenizer_ab3_mainline(const uint8_t *tok, size_t len, size_t pos, size_t *keep);

/**
 * @brief tokenizer_ab3_mainline for a text tokenised with
 *        TOKENIZER_RULES_AB3_LIT: a literal character (TOKENIZER_LITHI and
 *        a byte from 128) counts as the one byte AmiBlitz3 keeps for it,
 *        and the cut never falls between its two bytes; every other byte
 *        counts one, as there.  The line kept has at most
 *        TOKENIZER_AB3_COLUMNS bytes as well (the editor's line length is
 *        a byte): a line with literal characters may keep fewer
 *        characters than AmiBlitz3.
 */
size_t tokenizer_ab3_mainline_lit(const uint8_t *tok, size_t len, size_t pos, size_t *keep);

/**
 * @brief The extension of a file name as AmiBlitz3's dos_GetExt finds it
 *        (Sourcecodes/Includes/dos.include.ab3:2353): the part behind the
 *        last '.' among the last 10 characters, not a '.' at the start.
 * @param name  the name
 * @param len   its length
 * @return the offset of the extension in name (behind the '.'); len if
 *         there is none
 */
size_t tokenizer_ab3_getext(const char *name, size_t len);

/**
 * @brief Whether AmiBlitz3 tokenises a main source of this name as text
 *        (CLIModeSupport.ab3 LoadSource: not a .bb or .bb2, in any case)
 *        and skips its embedded header (not a .ab2 either, whose settings
 *        are in its companion .xtra).
 * @param name  the source's name
 * @param len   its length
 * @return a bit set: TOKENIZER_AB3_TEXT, TOKENIZER_AB3_HEADER
 */
int tokenizer_ab3_source(const char *name, size_t len);
#define TOKENIZER_AB3_TEXT   1  /* tokenised as text */
#define TOKENIZER_AB3_HEADER 2  /* its embedded header skipped */

/** @brief The names AmiBlitz3 tries for an include at one place
    (ab3_GetIncludeLock, AmiBlitz3.ab3:25796): the name, then its
    extension replaced by .ab3, .ab2, .bb2, then these behind the old
    extension (dos_SetExt/dos_RemExt of dos.include.ab3). */
#define TOKENIZER_AB3_INCNAMES 7

/**
 * @brief One of the names AmiBlitz3 tries for an include.
 * @param name  the name at that place (path + include name)
 * @param len   its length
 * @param k     which one: 0..TOKENIZER_AB3_INCNAMES-1
 * @param out   the name, with a 0
 * @param cap   the size of out
 * @return its length; 0 if k is out of range or it does not fit
 */
size_t tokenizer_ab3_incname(const char *name, size_t len, int k, char *out, size_t cap);

/**
 * @brief How AmiBlitz3 includes a file of this (full) name
 *        (processInclude, AmiBlitz3.ab3:20754): by its last three
 *        characters, case-sensitively.
 * @param name  the name
 * @param len   its length
 * @return TOKENIZER_AB3_TEXT ("ab3", "AB3", "ab2": tokenised as text),
 *         TOKENIZER_AB3_TOKENISED ("bb2", ".bb": read as it is) or
 *         TOKENIZER_AB3_REFUSED (any other: "You can only include
 *         tokenized files")
 */
int tokenizer_ab3_inctype(const char *name, size_t len);
#define TOKENIZER_AB3_TOKENISED 2
#define TOKENIZER_AB3_REFUSED   0

#ifdef __cplusplus
}
#endif

#endif
