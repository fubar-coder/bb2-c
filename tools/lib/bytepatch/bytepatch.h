/*
 * bytepatch.h - a named patch of a few bytes at a fixed offset of a file,
 * made only where the file holds the bytes the patch expects (the check of
 * the patch).  Used for the original library a benchmark measures with one
 * fix (tests/perf: the target of btrk.playtracker).
 */
#ifndef BYTEPATCH_H
#define BYTEPATCH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Decode a hexadecimal text (pairs of digits, no blanks) to bytes.
 * @param hex  the text
 * @param out  out: the bytes (malloc'd, free it)
 * @param len  out: their count
 * @return 0 = ok, -1 = empty, odd count or a character that is no digit
 */
int bytepatch_hex(const char *hex, uint8_t **out, size_t *len);

/**
 * @brief Replace the bytes at OFFSET of DATA by REPLACE, if they are EXPECT.
 * @param data     the file's bytes (changed on success only)
 * @param size     their count
 * @param offset   where the patch starts
 * @param expect   the bytes that must be there
 * @param replace  the new bytes
 * @param n        the length of expect and replace
 * @param err      the message of an error
 * @param errlen   the size of err
 * @return 0 = patched, -1 = the patch lies outside the file, or the bytes
 *         there are not the expected ones (the message names both)
 */
int bytepatch_apply(uint8_t *data, size_t size, size_t offset, const uint8_t *expect,
                    const uint8_t *replace, size_t n, char *err, size_t errlen);

#ifdef __cplusplus
}
#endif

#endif
