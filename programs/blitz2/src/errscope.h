/*
 * errscope.h - the open blocks of the source and what the first pass of a
 * compile leaves behind about its SetErr, as pure C (no AmigaOS call, no
 * asm counterpart; change seterr-scope, design D1, D2 and D4).  Compiled
 * into blitz2_core and into the host test
 * programs/blitz2/tests/host/test_errscope.cpp.
 *
 * A block is a For, While, Repeat, a branch of an If, a branch of a Select
 * or the part of a Select in front of its first Case.  The handler of a
 * SetErr belongs to the block of its SetErr and is none.  Each open block
 * is a struct scope inside the compiler's own node of it, linked from the
 * innermost outwards.
 *
 * Blocks, SetErr and Goto are numbered in the order of the source, in
 * every pass alike.  A SetErr counts when it contains a statement or a
 * label.  A program with one that counts is compiled again (errscope.again),
 * and from that pass on the questions below are answered:
 *
 *   errscope_depth     the depth d of the place
 *   errscope_keep      the bytes K the open blocks have on the stack
 *   errscope_removal   a block that ends or is popped: the depth from which
 *                      its handlers are removed, 0: none to remove
 *   errscope_popremoval  the same for a Pop, which removes nothing behind a
 *                      Pop Gosub unless the block has something on the stack
 *   errscope_goto      the same for a Goto, which removes nothing behind a Pop
 *                      Gosub
 *   errscope_own       a loop's handlers end with each pass, not at its exit
 *   errscope_expects   a removal finds a handler as a rule
 *   errscope_counts    the SetErr just begun counts
 *   errscope.any       the program has a SetErr that counts
 *   errscope_tests     Return and Pop Gosub test for handlers (design D3)
 *
 * A block that began in front of a SetErr cannot end in its handler, and one
 * that began in it cannot be open at its End SetErr (design D1):
 * errscope_crossed, errscope_open_inside.  The warnings of design D8:
 * errscope_clrerr, errscope_returns.  In every pass alike; outside a compile
 * nothing is refused and no warning given.
 *
 * In the first pass and outside a compile (a line of direct mode) nothing
 * is removed; outside a compile depth and bytes are 0.
 *
 * Memory: nothing for a program without a SetErr that counts.
 */
#ifndef ERRSCOPE_H
#define ERRSCOPE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The kinds of a block (scope.kind). */
enum { SCOPE_FOR = 1, SCOPE_WHILE, SCOPE_REPEAT, SCOPE_IF, SCOPE_SELECT };

/** @brief An open block, part of the compiler's node of it. */
struct scope {
    struct scope *outer;    /**< the block around it, NULL: none */
    uint32_t number;        /**< 1 for the first block of the source, 2, ... */
    uint16_t popped;        /**< 0, or 1 + the depth of its Pop (tokens2.c scopepopped) */
    uint8_t kind;           /**< SCOPE_... */
    uint8_t seterr;         /**< a SetErr stood in it, not only in a block inside it */
};

/** @brief The words of a wordmap block. */
#define WORDMAP_N 64

/** @brief A block of a wordmap. */
struct wordblock {
    struct wordblock *next;
    uint32_t index;             /**< its first word is number index * WORDMAP_N */
    uint16_t w[WORDMAP_N];
};

/** @brief Words by number, 0 unless set: only the blocks that hold a set
 *         one exist, the one used last in front. */
struct wordmap {
    struct wordblock *first;
};

/** @brief The word number n. */
uint16_t wordmap_get(struct wordmap *m, uint32_t n);

/** @brief The bits set in word number n. */
void wordmap_or(struct wordmap *m, uint32_t n, uint16_t bits);

/** @brief Every block given back. */
void wordmap_kill(struct wordmap *m);

/** @brief The passes (errscope.pass). */
enum {
    ERRSCOPE_OFF,           /**< no compile: before the first pass and behind the last */
    ERRSCOPE_FIRST,         /**< the pass that collects */
    ERRSCOPE_LATER          /**< the passes that use its data */
};

/** @brief The state of a compile. */
struct errscope {
    struct scope *open;     /**< the innermost open block */
    uint32_t blocks;        /**< the numbers given so far in this pass */
    uint32_t seterrs;
    uint32_t gotos;
    uint32_t statements;    /**< the statements that are not empty */
    uint32_t ended;         /**< of them the last End SetErr of a SetErr that counts outside every
                                 block, 0: none */
    uint32_t handler;       /**< 1 + blocks at the SetErr whose handler is open, 0: none is */
    uint32_t firstblocks;   /**< the counts at the end of the first pass */
    uint32_t firstseterrs;
    uint32_t firstgotos;
    struct wordmap held;    /**< a bit per block: a SetErr that counts in it or in a block inside it */
    struct wordmap counted; /**< a bit per SetErr: it counts */
    struct wordmap left;    /**< a word per Goto to a label further down: 1 + the number of blocks,
                                 from the outermost, open at the Goto and at the label */
    uint8_t pass;           /**< ERRSCOPE_... */
    uint8_t any;            /**< a SetErr counts */
    uint8_t tests;          /**< a call can run a SetErr that counts */
    uint8_t again;          /**< the first pass has ended and the program is compiled again */
    uint8_t label;          /**< a label of the main program was there */
    uint8_t behind;         /**< one stood in front of the SetErr just begun */
    uint8_t begun;          /**< in a SetErr that does not count so far */
    uint8_t filled;         /**< a statement has begun in it */
    uint8_t gosubpopped;    /**< behind a Pop Gosub, before the next jump, label or SetErr */
    struct scope *gosubin;  /**< the innermost open block at that Pop Gosub */
};
extern struct errscope errscope;

/** @brief The caller's memory for a block of a wordmap: errscope_getblock
 *         returns sizeof(struct wordblock) bytes or NULL; errscope_nomem
 *         does not return (blitz2: "Out of Memory", nomemerr). */
void *errscope_getblock(void);
void errscope_freeblock(void *block);
#ifdef __GNUC__
__attribute__((noreturn))
#endif
void errscope_nomem(void);

/** @brief The caller's nodes: the bytes the open block s has on the stack
 *         at this place, when no Pop has removed it. */
uint16_t errscope_bytes(const struct scope *s);

/** @brief A compile starts, or has ended on any path: the data cleared. */
void errscope_start(void);
void errscope_stop(void);

/** @brief A pass starts. */
void errscope_passstart(void);

/** @brief The source of a pass has ended.
 *  @return 0: its blocks, SetErr or Goto are not as many as in the first
 *          pass, so the data do not belong to this source */
int errscope_passend(void);

/** @brief The compile ends with an error: a block that began in front of a
 *         SetErr ends in its handler (errscope_branch, errscope_close).  Does
 *         not return. */
#ifdef __GNUC__
__attribute__((noreturn))
#endif
void errscope_crossed(void);

/** @brief The block s begins; its next branch begins; it ends. */
void errscope_open(struct scope *s, uint8_t kind);
void errscope_branch(struct scope *s);
void errscope_close(struct scope *s);

/** @brief A statement that is not empty begins. */
void errscope_statement(void);

/** @brief A SetErr begins; it ends. */
void errscope_seterr(void);
void errscope_endseterr(void);

/** @brief At an End SetErr: a block that began in the handler is still open. */
int errscope_open_inside(void);

/** @brief A ClrErr: it stands in a block without a SetErr in front of it.  One
 *         behind it counts too (tokens2.c clrerrwarn). */
int errscope_clrerr(void);

/** @brief A Return: outside every block, the statement in front of it the End
 *         SetErr of a SetErr that counts and stands outside every block. */
int errscope_returns(void);

/** @brief A label is defined; inmain: one of the main program. */
void errscope_label(int inmain);

/** @brief A Goto is there: its number is errscope.gotos from now on.
 *
 * A Goto to a label further down is judged at the label in the first pass
 * (errscope_forward), one to a label further up here.
 *  @param defined  the label is defined already
 *  @param blocks   errscope.blocks at that label, 0 if it stands outside
 *                  every block (only used in the later passes)
 *  @return the depth from which the Goto removes handlers, 0: none */
uint16_t errscope_goto(int defined, uint32_t blocks);

/** @brief The label of an earlier Goto is defined here.
 *  @param number   the Goto's
 *  @param blocks   errscope.blocks at the Goto */
void errscope_forward(uint32_t number, uint32_t blocks);

/** @brief The Goto to labels further down are judged at their labels in this
 *         pass (errscope_forward). */
#ifdef BLITZ2_SIZECHECK
#define errscope_judged() (errscope.pass != ERRSCOPE_OFF)
#else
#define errscope_judged() (errscope.pass == ERRSCOPE_FIRST)
#endif

/** @brief The number of open blocks (d). */
uint16_t errscope_depth(void);

/** @brief The bytes the open blocks have on the stack, without those a Pop
 *         has removed (K). */
uint16_t errscope_keep(void);

/** @brief The depth inside the open block s, if it has a SetErr that
 *         counts, else 0 (s may be NULL). */
uint16_t errscope_removal(const struct scope *s);

/** @brief A SetErr stood in the open block s up to here, not only in a block
 *         inside it: a pass of a loop then ends its handlers (#1475). */
int errscope_own(const struct scope *s);

/** @brief errscope_removal for a Pop of the block s.  Behind a Pop Gosub, up to the
 *         next jump, label or SetErr or the end of the block with the Pop
 *         Gosub, the handlers of the call have gone already, and those the
 *         removal would find belong to the caller: 0 for a block that has
 *         nothing on the stack. */
uint16_t errscope_popremoval(const struct scope *s);

/** @brief A removal from the depth d on finds a handler as a rule: a SetErr stands
 *         in front of it in one of the open blocks from that depth on that no
 *         Pop has removed, not only in a block inside them that has ended.  1
 *         for d = 0, the ClrErr outside every block. */
int errscope_expects(uint16_t d);

/** @brief A Pop Gosub; an unconditional jump (Goto, Return, End). */
void errscope_popgosub(void);
void errscope_jump(void);

/** @brief This pass writes the code of a program with a SetErr that counts:
 *         SetErr, ClrErr and the ends of blocks use seterrlib. */
#define errscope_handlers() (errscope.pass == ERRSCOPE_LATER && errscope.any)

/** @brief This pass writes the code of a program whose Return and Pop Gosub
 *         remove the handlers of the call that ends (design D3). */
#define errscope_tests() (errscope_handlers() && errscope.tests)

/** @brief The SetErr begun last counts. */
int errscope_counts(void);

#ifdef BLITZ2_SIZECHECK
/** @brief The check of the numbers for the compiler of the test runs
 *         (sizecheck.h says how it is built): every program's passes must
 *         meet the same blocks, SetErr, labels and Goto at the same depths
 *         with the same bytes on the stack, and in a later pass a Goto must
 *         find at its label what the first pass has left behind. */
struct errscopecheck {
    uint32_t sum, firstsum;     /**< over the events of this and the first pass */
    uint32_t skew;              /**< added to the Goto counted in a later pass (the test of
                                     errscope_passend) */
    uint8_t bad;                /**< a pass was different */
    /** the events, if set.  what: 'B' block, 'b' next branch, 'e' its
     *  end, 'S' SetErr, 'C' it counts, 'l' label, 'G' Goto, 'F' the label
     *  of a Goto further up, 'P' Pop, '.' the end of a pass (number: any
     *  and tests).  value: 'B' the kind, 'S' it counts, 'b', 'e', 'P' and 'G' the
     *  depth to remove from, 'F' the blocks still open */
    void (*dump)(char what, uint32_t number, uint16_t depth, uint16_t keep, uint16_t value);
};
extern struct errscopecheck errscopecheck;
void errscope_event(char what, uint32_t number, uint16_t value);
#else
#define errscope_event(what, number, value) ((void)0)
#endif

#ifdef __cplusplus
}
#endif

#endif
