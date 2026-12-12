/*
 * offlist.c - the relocation offsets of a compile in chained blocks of
 * 4-byte entries (offlist.h; change acidlibs-on-demand, design D12).  No
 * asm counterpart: blitz2.s:7006 addoff2 allocated an 8-byte node per
 * entry and pushed it in front of firstoff, 7022 killoffs freed them.
 */
#include <stddef.h>
#include "offlist.h"

void offlist_add(struct offlist *l, uint32_t off)
{
    struct offblock *b = l->last;

    if (!b || b->n == OFFLIST_N) {
        b = offlist_getblock();
        if (!b)
            offlist_nomem();
        b->prev = l->last;
        b->n = 0;
        l->last = b;
    }
    b->off[b->n++] = off;
    l->count++;
}

void offlist_kill(struct offlist *l)
{
    struct offblock *b = l->last, *prev;

    while (b) {
        prev = b->prev;
        offlist_freeblock(b);
        b = prev;
    }
    l->last = NULL;
    l->count = 0;
}

void offlist_cut(struct offlist *l, uint32_t mark)
{
    struct offblock *b;
    uint32_t drop;

    while (l->count > mark) {
        b = l->last;
        drop = l->count - mark;
        if (drop < b->n) {
            b->n -= drop;
            l->count = mark;
        } else {
            l->count -= b->n;
            l->last = b->prev;
            offlist_freeblock(b);
        }
    }
}

void offlist_walk(const struct offlist *l, struct offwalk *w)
{
    w->b = l->last;
    w->i = w->b ? w->b->n : 0;
}

uint32_t *offlist_next(struct offwalk *w)
{
    while (w->b && !w->i) {
        w->b = w->b->prev;
        w->i = w->b ? w->b->n : 0;
    }
    if (!w->b)
        return NULL;
    return &w->b->off[--w->i];
}
