/*
 * text.h - the growing text of a page (page.c, tsr.c; internal to
 * lib/exprtype_tables): appended to, its memory doubled as needed; a failed
 * allocation is remembered (oom) and ends the appending.
 */
#ifndef EXPRTYPE_TABLES_TEXT_H
#define EXPRTYPE_TABLES_TEXT_H

#include <stddef.h>

struct sb {
    char *p;
    size_t n, cap;
    int oom;
};

void sb_add(struct sb *s, const char *t, size_t len);
void sb_puts(struct sb *s, const char *t);
void sb_printf(struct sb *s, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

#endif
