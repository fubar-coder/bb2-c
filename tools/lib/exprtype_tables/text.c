/*
 * text.c - the growing text of a page (text.h).
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "text.h"

void sb_add(struct sb *s, const char *t, size_t len)
{
    if (s->oom)
        return;
    if (s->n + len + 1 > s->cap) {
        size_t nc = s->cap ? s->cap : 4096;
        char *p;

        while (nc < s->n + len + 1)
            nc *= 2;
        p = realloc(s->p, nc);
        if (!p) {
            s->oom = 1;
            return;
        }
        s->p = p;
        s->cap = nc;
    }
    memcpy(s->p + s->n, t, len);
    s->n += len;
    s->p[s->n] = 0;
}

void sb_puts(struct sb *s, const char *t)
{
    sb_add(s, t, strlen(t));
}

void sb_printf(struct sb *s, const char *fmt, ...)
{
    char buf[1024];
    va_list ap;
    int k;

    va_start(ap, fmt);
    k = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (k < 0 || (size_t)k >= sizeof buf) {
        s->oom = 1;             /* not reached: the texts are short */
        return;
    }
    sb_add(s, buf, (size_t)k);
}
