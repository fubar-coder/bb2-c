/*
 * bytepatch.c - a checked patch of bytes at an offset (bytepatch.h).
 */
#include "bytepatch.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int digit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

int bytepatch_hex(const char *hex, uint8_t **out, size_t *len)
{
    size_t n = strlen(hex), i;
    uint8_t *p;

    if (!n || n % 2)
        return -1;
    for (i = 0; i < n; i++)
        if (digit(hex[i]) < 0)
            return -1;
    if (!(p = malloc(n / 2)))
        return -1;
    for (i = 0; i < n / 2; i++)
        p[i] = (uint8_t)(digit(hex[2 * i]) << 4 | digit(hex[2 * i + 1]));
    *out = p;
    *len = n / 2;
    return 0;
}

static void show(char *dst, size_t cap, const uint8_t *p, size_t n)
{
    size_t i, k = 0;

    for (i = 0; i < n && k + 3 < cap; i++)
        k += (size_t)snprintf(dst + k, cap - k, "%02x", p[i]);
    if (!k && cap)
        dst[0] = 0;
}

int bytepatch_apply(uint8_t *data, size_t size, size_t offset, const uint8_t *expect,
                    const uint8_t *replace, size_t n, char *err, size_t errlen)
{
    char want[80], got[80];

    if (offset > size || n > size - offset) {
        snprintf(err, errlen, "the patch (offset 0x%zx, %zu bytes) lies outside the file (%zu bytes)",
                 offset, n, size);
        return -1;
    }
    if (memcmp(data + offset, expect, n)) {
        show(want, sizeof want, expect, n);
        show(got, sizeof got, data + offset, n);
        snprintf(err, errlen, "at offset 0x%zx: expected %s, found %s", offset, want, got);
        return -1;
    }
    memcpy(data + offset, replace, n);
    return 0;
}
