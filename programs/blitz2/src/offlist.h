/*
 * offlist.h - the relocation offsets of a compile as pure C (no AmigaOS
 * call; change acidlibs-on-demand, design D12): chained blocks of 4-byte
 * entries in place of the original's list of 8-byte nodes (blitz2.s:7006
 * addoff2, 7022 killoffs, firstoff).  Compiled into blitz2_core and into
 * the host test programs/blitz2/tests/host/test_offlist.cpp.
 *
 * The entries are kept in the order they were added.  A walk goes over
 * them from the newest to the oldest, the order of the original's list
 * (addoff2 pushed each node in front), so that the executable's
 * relocation block and the fixes of savefile come out as before.  A mark
 * is the number of entries at a place (offlist.count); offlist_cut takes
 * the entries after it away again, wherever the block boundaries lie.
 */
#ifndef OFFLIST_H
#define OFFLIST_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The entries of a block: a block is 512 bytes with 32-bit
 *         pointers (the link, the count, 126 entries). */
#define OFFLIST_N 126

/** @brief A block of entries, from the system (offlist_getblock). */
struct offblock {
    struct offblock *prev;      /**< the block of the entries before it */
    uint32_t n;                 /**< the entries used, 1 .. OFFLIST_N */
    uint32_t off[OFFLIST_N];    /**< the entries, oldest first */
};

/** @brief The list: its newest block and the number of entries. */
struct offlist {
    struct offblock *last;      /**< the newest block, NULL: no entry */
    uint32_t count;             /**< the entries in all blocks */
};

/** @brief A walk over the entries, the newest first. */
struct offwalk {
    struct offblock *b;         /**< the block, NULL: the end */
    uint32_t i;                 /**< the entries of b not walked yet */
};

/** @brief The caller's memory for a block.
 *
 * offlist_getblock returns sizeof(struct offblock) bytes, or NULL when
 * the system has none; offlist_freeblock gives such a block back.
 * offlist_nomem does not return (blitz2: the compile error "Out of
 * Memory", nomemerr). */
void *offlist_getblock(void);
void offlist_freeblock(void *block);
#ifdef __GNUC__
__attribute__((noreturn))
#endif
void offlist_nomem(void);

/** @brief Adds the entry off behind the others; a full newest block (or
 *         none) gets a new block, and when the system has none,
 *         offlist_nomem is called with the list unchanged. */
void offlist_add(struct offlist *l, uint32_t off);

/** @brief Every entry taken away, every block given back. */
void offlist_kill(struct offlist *l);

/** @brief The entries after the first mark ones taken away (mark:
 *         l->count at the place to return to); the blocks left empty
 *         given back.  A mark at or above l->count changes nothing. */
void offlist_cut(struct offlist *l, uint32_t mark);

/** @brief Starts the walk w over l. */
void offlist_walk(const struct offlist *l, struct offwalk *w);

/** @brief The next entry of the walk (the newest first), NULL at the
 *         end; the entry may be changed in place. */
uint32_t *offlist_next(struct offwalk *w);

#ifdef __cplusplus
}
#endif

#endif
