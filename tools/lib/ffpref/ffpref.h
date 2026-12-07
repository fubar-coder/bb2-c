/*
 * ffpref.h - the mathffp reference data (tools/ffpref, README.md there):
 * the text the generator ffpgen writes in the emulator (the results of
 * the ROM's mathffp.library with their condition codes) read, and the
 * compact binary file tests/data/ffp-rom-reference.bin written and read.
 *
 * The text (one record per line, hex results, CC one hex digit of the
 * condition codes after the call, N=8 Z=4 V=2 C=1):
 *   ver V.R
 *   count N
 *   U A neg R/CC abs R/CC tst I/CC fix I/CC floor R/CC ceil R/CC
 *   B A B add R/CC sub R/CC mul R/CC div R/CC cmp I/CC
 *   F I R/CC
 * U: the one-operand functions of A (tst SPTst, fix SPFix as decimal
 * numbers); B: SPAdd(d1 = A, d0 = B) = A+B, SPSub(d1 = A, d0 = B) = B-A,
 * SPMul, SPDiv(d1 = B, d0 = A) = A/B (00000000/0 where A or B is 0: not
 * called), SPCmp(d1 = A, d0 = B); F: SPFlt of the decimal I.  The text
 * repeats operands and pairs (the generator's list has duplicates); the
 * data keep each once (a repetition with another result is an error).
 *
 * The binary file (big-endian):
 *   0   "FFPROM01"                       magic and format version
 *   8   u16 version, u16 revision        of the measured mathffp.library
 *   12  u32 nops, nun, nbin, nflt
 *   28  nops x u32                       the operands (first appearance)
 *       nun x 26 bytes: u16 op; u32 neg, abs, floor, ceil; i32 fix; i8 tst;
 *                       u8 cc(neg)<<4|cc(abs), cc(tst)<<4|cc(fix),
 *                          cc(floor)<<4|cc(ceil)
 *       nbin x 24 bytes: u16 opA, u16 opB; u32 add, sub, mul, div; i8 cmp;
 *                       u8 cc(add)<<4|cc(sub), cc(mul)<<4|cc(div),
 *                          cc(cmp)<<4|(1: div called)
 *       nflt x 9 bytes: i32 i; u32 r; u8 cc
 * and nothing after it.
 */
#ifndef FFPREF_H
#define FFPREF_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The results of the one-operand functions for operand a. */
struct ffpref_un {
    uint32_t a, neg, abs, floor, ceil;
    int32_t fix;
    int tst;
    unsigned cc_neg, cc_abs, cc_tst, cc_fix, cc_floor, cc_ceil;
};

/** @brief The results of the two-operand functions for a, b (see above). */
struct ffpref_bin {
    uint32_t a, b, add, sub, mul, div;
    int cmp;
    int has_div;                /* 0: a or b is 0, div not called */
    unsigned cc_add, cc_sub, cc_mul, cc_div, cc_cmp;
};

/** @brief SPFlt(i). */
struct ffpref_flt {
    int32_t i;
    uint32_t r;
    unsigned cc;
};

/** @brief The reference data. */
struct ffpref {
    unsigned version, revision;
    size_t nun, nbin, nflt;
    struct ffpref_un *un;
    struct ffpref_bin *bin;
    struct ffpref_flt *flt;
};

/**
 * @brief Read the generator's text.
 * @param err  the reason of a failure ("line N: ..."), NUL-terminated
 * @return 0 = read, -1 = malformed or out of memory (err)
 */
int ffpref_parse(const char *text, size_t len, struct ffpref *r, char *err, size_t errlen);

/**
 * @brief The binary file of r.
 * @return malloc'd bytes (*len), NULL = out of memory or more than 65535
 *         operands
 */
unsigned char *ffpref_write(const struct ffpref *r, size_t *len);

/**
 * @brief Read a binary file.
 * @return 0 = read, -1 = not such a file or out of memory (err)
 */
int ffpref_read(const unsigned char *buf, size_t len, struct ffpref *r, char *err, size_t errlen);

void ffpref_free(struct ffpref *r);

/**
 * @brief Compare results with the reference: the version, the counts, then
 *        every record in order (the same operands and pairs, each result
 *        with its condition codes).
 * @param msg  the first difference, one line without newline ("U 800000c1
 *             neg: result 00000000/4, reference 80000041/0")
 * @return 0 = equal, 1 = differ (msg)
 */
int ffpref_diff(const struct ffpref *got, const struct ffpref *want, char *msg, size_t msglen);

#ifdef __cplusplus
}
#endif

#endif
