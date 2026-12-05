/*
 * libcode.c - the original bytes of a library's code from its copy in the
 * library area (libcode.h).
 */
#include "libcode.h"

int libcode_read(const struct libcode *c, uint32_t off, uint8_t *buf, uint32_t len)
{
    uint32_t end = off + len, a, b, i, r, v, delta;
    uint8_t orig[4];

    /* in front of the copy, in it, behind it */
    a = off < c->codeoff ? (end < c->codeoff ? end : c->codeoff) : off;
    b = end < c->copyend ? end : c->copyend;
    if (b < a)
        b = a;
    if (a > off && c->read(c->ctx, off, buf, a - off))
        return -1;
    for (i = a; i < b; i++)
        buf[i - off] = c->copy[i - c->codeoff];
    if (end > b && c->read(c->ctx, b, buf + (b - off), end - b))
        return -1;
    /* the relocations the range overlaps, undone */
    delta = c->outaddr - c->codeoff;
    for (i = 0; i < c->nrelocs; i++) {
        r = c->relocs[i];
        if (r >= end || r + 4 <= off || r < c->codeoff || r + 4 > c->copyend)
            continue;
        a = r - c->codeoff;
        v = ((uint32_t)c->copy[a] << 24 | (uint32_t)c->copy[a + 1] << 16
             | (uint32_t)c->copy[a + 2] << 8 | c->copy[a + 3]) - delta;
        orig[0] = (uint8_t)(v >> 24);
        orig[1] = (uint8_t)(v >> 16);
        orig[2] = (uint8_t)(v >> 8);
        orig[3] = (uint8_t)v;
        for (a = 0; a < 4; a++)
            if (r + a >= off && r + a < end)
                buf[r + a - off] = orig[a];
    }
    return 0;
}
