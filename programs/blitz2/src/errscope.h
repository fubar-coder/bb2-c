/*
 * errscope.h - the open blocks of the source and what the first pass of a
 * compile leaves behind about its SetErr and its Defer, as pure C (no
 * AmigaOS call, no asm counterpart; changes seterr-scope, design D1, D2 and
 * D4, and scope-cleanup, #1477).  Compiled
 * into blitz2_core and into the host test
 * programs/blitz2/tests/host/test_errscope.cpp.
 *
 * A block is a For, While, Repeat, a branch of an If, a branch of a Select
 * or the part of a Select in front of its first Case.  The handler of a
 * SetErr belongs to the block of its SetErr and is none.  Each open block
 * is a struct scope inside the compiler's own node of it, linked from the
 * innermost outwards.
 *
 * Blocks, SetErr, Defer and Goto are numbered in the order of the source, in
 * every pass alike.  A SetErr counts when it contains a statement or a
 * label, a Defer always.  A program with one that counts is compiled again
 * (errscope.again), and from that pass on the questions below are answered.  A
 * Defer has an entry of the list the handlers are in, so all that is said
 * here of the handlers of a block and of a call holds for its Defers too,
 * except for the warnings and errscope_counts.
 *
 *   errscope_depth     the depth d of the place
 *   errscope_keep      the bytes K the open blocks have on the stack
 *   errscope_removal   a block that ends or is popped: the depth from which
 *                      its handlers are removed, 0: none to remove
 *   errscope_popremoval  the same for a Pop, which removes nothing behind a
 *                      Pop Gosub unless the block has something on the stack
 *   errscope_goto      the blocks a Goto leaves, none behind a Pop Gosub.  In front of it the
 *                      compiler ends each of them, and for a For without Pop For writes the
 *                      missing one
 *   errscope_own       a loop's handlers end with each pass, not at its exit
 *   errscope_expects   a removal finds a handler as a rule
 *   errscope_counts    the SetErr just begun counts
 *   errscope.any       the program has a SetErr that counts or a Defer
 *   errscope_defers    the program has a Defer
 *   errscope_tests     Return and Pop Gosub test for handlers (design D3)
 *
 * A SetErr stands in the main program only, a Defer in a procedure too, whose
 * end is that of its own.  A call that can run a Defer is therefore
 * looked for in each procedure and in the main program on its own
 * (errscope_label, errscope_defer: a label in front of it, or a loop with it
 * around a label); no block is open where a procedure begins.  A program with a
 * SetErr and no Defer gets the same answers as without the Defers here.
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
 * The places (change defer-block-heads, design, decisions 1 to 5, #1477).  Each
 * call that can have a Defer has N places for them, and the main program
 * and its subroutines places for the handlers.  The first pass gives them out
 * at the end of each procedure and of the source, the later ones ask.  A body
 * is a procedure or the main program without the text of the procedures, and a
 * region of it what the design calls a subroutine: the text from a label directly
 * behind an unconditional jump on, both outside every block and not in the code
 * of a handler or a SetInt routine, or from the start of the body.  An entry is a
 * Defer or a SetErr that counts.
 *
 *   errscope_deferplace    the place of the Defer just met, and whether it takes
 *                          the first free one
 *   errscope_endplaces     the places and the handlers that end with a block
 *   errscope_handlerplace  the place of the handler of this block, and the first
 *                          place behind the Defers of the block
 *   errscope_bygosub       a Gosub can run this code: the Defer block is found by
 *                          the stack pointer, else it is reached directly
 *   errscope_waits         a Return or Pop Gosub here has a test
 *   errscope_places        N of a procedure or of the main program
 *   errscope_frame         the bytes of the frame of a procedure as the first pass found it
 *   errscope.given         handlers: how many places the main program has for
 *                          them; storeplaces, storehandlers: both of a Defer block of
 *                          the store, 0: no Gosub can run an entry
 *
 * What a jump joins or leaves is known where the later of it and its label
 * stands.  Blocks and entries have a common clock for it: a block that is
 * open was open at an earlier place if it began before it.
 *
 * Memory: the fields in the compiler's own nodes of a block, a label and a jump.  Beside them,
 * in blocks of WORDMAP_N words, 16 bytes for each block with an entry in it and 8 for each
 * region; in a program without an entry only 8 for a region that a Goto connects or that has a
 * Pop Gosub, and a word for a Goto to a label further down that leaves a For without Pop For.
 *
 * Limits: 65535 blocks with an entry in them, more are "Out of Memory".  The labels of the
 * main program and those of all procedures begin REGION_MOST regions each, a further one is
 * part of the region in front of it: more places and tests, the same order of the Defers.
 * A procedure for which none is left is "Out of Memory" if it needs one.
 */
#ifndef ERRSCOPE_H
#define ERRSCOPE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The kinds of a block (scope.kind). */
enum { SCOPE_FOR = 1, SCOPE_WHILE, SCOPE_REPEAT, SCOPE_IF, SCOPE_SELECT };

/** @brief What stood in a block (scope.own). */
enum { SCOPE_SETERR = 1, SCOPE_DEFER = 2 };

/** @brief An open block, part of the compiler's node of it. */
struct scope {
    struct scope *outer;    /**< the block around it, NULL: none */
    uint32_t number;        /**< 1 for the first block of the source, 2, ... */
    uint16_t popped;        /**< 0, or 1 + the depth of its Pop (tokens2.c scopepopped) */
    uint8_t kind;           /**< SCOPE_... */
    uint8_t own;            /**< SCOPE_SETERR, SCOPE_DEFER: one stood in it, not only in a block
                                 inside it */
    uint32_t clock;         /**< errscope.clock at its start */
    uint32_t entered;       /**< the same at the last entry directly in it, 0: none */
    uint16_t node;          /**< its number in errplaces.nodes, 0: none (so far) */
    uint16_t defers;        /**< the Defers directly in it so far */
    uint16_t pending;       /**< jumps in it to labels further down that leave it without its
                                 end if it ends before the label */
    uint16_t flags;         /**< NODE_... */
};

/** @brief A label, part of the compiler's node of it.  A program has many: what a
 *         region needs is in errplaces.regions. */
struct spot {
    uint32_t clock;         /**< errscope.clock at the label */
    uint16_t region;        /**< the number of its region */
};

/** @brief The regions of the main program have the numbers from 1 on, those of the
 *         procedures from REGION_PROCS + 1 on, so those of a body follow one another. */
#define REGION_MOST  0x7fff
#define REGION_PROCS 0x8000U

/** @brief A Goto or On..Goto, part of the compiler's reference to a label
 *         further down. */
struct errjump {
    uint32_t number;        /**< the Goto's, 0: an On..Goto or outside every block */
    uint32_t clock;         /**< errscope.clock there */
    uint32_t leaves;        /**< an On..Goto: the clock of the innermost block, which it leaves without
                                 its end if the block ends before the label; a Goto: that of the
                                 innermost For without a Pop For; 0: none */
    uint16_t from;          /**< its region, 0: not judged */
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

/** @brief A procedure, or the main program without its procedures. */
struct errbody {
    uint32_t jumped;        /**< the unconditional jump that stood last outside every block: its
                                 number among the statements */
    uint32_t outside;       /**< errscope.clock at the last entry outside every block */
    uint16_t firstregion;
    uint16_t region;        /**< the one the source is in, its last; 0: none was left */
    uint16_t defers;        /**< in it so far: the Defers outside every block */
    uint16_t regionflags;   /**< the same: REGION_... */
    uint16_t proc;          /**< the procedure, 0: the main program */
    uint16_t firstnode;     /**< the nodes in front of it */
    uint16_t frame;         /**< errscope_setframe */
    uint8_t nested;         /**< in the code of a handler or a SetInt routine */
    uint8_t flags;          /**< errscope.c BODY_... */
};

/** @brief What the first pass gives out. */
struct errplaces {
    struct wordmap nodes;   /**< eight words per block with an entry in it or in a block inside
                                 it (errscope.c NODE_...) */
    struct wordmap regions; /**< four words per region (REGION_...), 0 if it has nothing */
    struct wordmap procs;   /**< four words per procedure with an entry (errscope.c PROC_...) */
    uint16_t places;        /**< of the main program */
    uint16_t own;           /**< of them those of the Defers outside every block */
    uint16_t handlers;      /**< the places for the handlers of the main program */
    uint16_t storeplaces;   /**< the same of a Defer block in the store */
    uint16_t storehandlers;
    uint8_t handler;        /**< a SetErr that counts stands outside every block */
    uint8_t gosub;          /**< a Gosub can run code of the main program */
};

/** @brief The state of a compile. */
struct errscope {
    struct scope *open;     /**< the innermost open block */
    uint32_t blocks;        /**< the numbers given so far in this pass */
    uint32_t seterrs;
    uint32_t defers;
    uint32_t gotos;
    uint32_t statements;    /**< the statements that are not empty */
    uint32_t ended;         /**< of them the last End SetErr of a SetErr that counts outside every
                                 block, 0: none */
    uint32_t handler;       /**< 1 + blocks at the SetErr whose handler is open, 0: none is */
    uint32_t firstblocks;   /**< the counts at the end of the first pass */
    uint32_t firstseterrs;
    uint32_t firstdefers;
    uint32_t firstgotos;
    uint32_t clock;         /**< the blocks and entries so far */
    uint16_t regions[2];    /**< the regions so far: of the main program; of the procedures */
    uint16_t nodes;         /**< the blocks with an entry in them so far (first pass) */
    uint8_t inproc;         /**< the index in body */
    struct errbody body[2]; /**< the main program; the procedure that is compiled */
    struct errplaces given; /**< the places */
    struct wordmap held;    /**< a word per block: its number in errplaces.nodes, if a SetErr that
                                 counts or a Defer is in it or in a block inside it */
    struct wordmap counted; /**< a bit per SetErr: it counts */
    struct wordmap left;    /**< a word per Goto to a label further down: 1 + the number of blocks,
                                 from the outermost, open at the Goto and at the label */
    struct wordmap proctests;   /**< a bit per procedure: tests for the calls in it */
#ifdef BLITZ2_SIZECHECK
    uint16_t procs;         /**< the procedures so far */
#endif
    uint8_t pass;           /**< ERRSCOPE_... */
    uint8_t any;            /**< a SetErr counts or a Defer is there */
    uint8_t anydefer;       /**< a Defer is there */
    uint8_t tests;          /**< a call in the main program can run a SetErr that counts or a Defer */
    uint8_t again;          /**< the first pass has ended and the program is compiled again */
    uint8_t behind;         /**< one stood in front of the SetErr just begun */
    uint8_t begun;          /**< in a SetErr that does not count so far */
    uint8_t filled;         /**< a statement has begun in it */
    uint8_t gosubpopped;    /**< behind a Pop Gosub, before the next jump, label, SetErr or Defer */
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
 *  @return 0: its blocks, SetErr, Defer or Goto are not as many as in the first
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

/** @brief A Defer: in the procedure number proc, 0: in the main program. */
void errscope_defer(uint16_t proc);

/** @brief At an End SetErr: a block that began in the handler is still open. */
int errscope_open_inside(void);

/** @brief A ClrErr: it stands in a block without a SetErr in front of it.  One
 *         behind it counts too (tokens2.c clrerrwarn). */
int errscope_clrerr(void);

/** @brief A Return: outside every block, the statement in front of it the End
 *         SetErr of a SetErr that counts and stands outside every block. */
int errscope_returns(void);

/** @brief A label is defined; s is its memory, up to the end of the pass. */
void errscope_label(struct spot *s);

/** @brief The procedure number proc begins, no block is open; it ends. */
void errscope_proc(uint16_t proc);
void errscope_endproc(void);

/** @brief A SetInt routine begins; it ends. */
void errscope_setint(void);
void errscope_endsetint(void);

/** @brief A Gosub or an On..Gosub. */
void errscope_gosub(void);

/** @brief A ?label or inline assembler: by it a label of the body can be called without a
 *         Gosub. */
void errscope_callable(void);

/** @brief A Goto is there: its number is errscope.gotos from now on.
 *
 * A Goto to a label further down is judged at the label (errscope_forward), one
 * to a label further up here.
 *  @param label    the label, NULL: it stands further down
 *  @param g        what errscope_forward needs, filled in here
 *  @param left     1: in the pass that judges the Goto here, it leaves a For without Pop For
 *  @return in a later pass of a program with an entry: the depth of the outermost block it
 *          leaves, 0: none */
uint16_t errscope_goto(struct spot *label, struct errjump *g, uint8_t *left);

/** @brief The same for each label of an On..Goto, which removes nothing. */
void errscope_ongoto(struct spot *label, struct errjump *g);

/** @brief The label of an earlier Goto or On..Goto is defined here.
 *  @return 1: a Goto, and it leaves a For without Pop For */
int errscope_forward(const struct errjump *g, struct spot *label);

/** @brief This pass collects for the places, and the Goto to labels further down are
 *         judged at their labels (errscope_forward). */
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
 *         counts or a Defer, else 0 (s may be NULL). */
uint16_t errscope_removal(const struct scope *s);

/** @brief A SetErr or a Defer stood in the open block s up to here, not only in
 *         a block inside it: a pass of a loop then ends its handlers (#1475). */
int errscope_own(const struct scope *s);

/** @brief errscope_removal for a Pop of the block s.  Behind a Pop Gosub, up to the
 *         next jump, label, SetErr or Defer or the end of the block with the Pop
 *         Gosub, the handlers of the call have gone already, and those the
 *         removal would find belong to the caller: 0 for a block that has
 *         nothing on the stack. */
uint16_t errscope_popremoval(const struct scope *s);

/** @brief A removal from the depth d on finds a handler as a rule: a SetErr or a
 *         Defer stands in front of it in one of the open blocks from that depth on that no
 *         Pop has removed, not only in a block inside them that has ended.  1
 *         for d = 0, the ClrErr outside every block. */
int errscope_expects(uint16_t d);

/** @brief A Pop Gosub; an unconditional jump (Goto, Return, End). */
void errscope_popgosub(void);
void errscope_jump(void);

/** @brief This pass writes the code of a program with a SetErr that counts or a
 *         Defer: SetErr, ClrErr and the ends of blocks use seterrlib. */
#define errscope_handlers() (errscope.pass == ERRSCOPE_LATER && errscope.any)

/** @brief This pass writes the code of a program with a Defer. */
#define errscope_defers() (errscope.pass == ERRSCOPE_LATER && errscope.anydefer)

/** @brief This pass writes the code of a program whose Return and Pop Gosub in the
 *         procedure number proc, 0: in the main program, remove the handlers of
 *         the call that ends (design D3). */
int errscope_tests(uint16_t proc);

/** @brief The SetErr begun last counts. */
int errscope_counts(void);

/** @brief A place that is none. */
#define ERRSCOPE_NONE 0xffff

/* The places, in a later pass of a program with an entry. */

/** @brief The place of a Defer. */
struct deferplace {
    uint16_t place;
    uint16_t first, end;    /**< the places from first up to, without, end: with search the
                                 Defer takes the first free one of them, or none if it is in one */
    uint8_t search;
};
void errscope_deferplace(struct deferplace *p);

/** @brief What ends with a block. */
struct endplaces {
    uint16_t first, end;    /**< the places from first up to, without, end */
    uint16_t handler;       /**< the handlers from this place on, ERRSCOPE_NONE: none */
    uint8_t between;        /**< a handler can have been installed between the Defers of these
                                 places, by a block left without its end */
};

/** @brief The open block s ends here or is left.
 *  @return 0: nothing ends with it */
int errscope_endplaces(const struct scope *s, struct endplaces *p);

/** @brief The place of the handler of this block, ERRSCOPE_NONE: no SetErr that
 *         counts stands in it, also not further down.  behind: the first place behind the Defers
 *         of the block (may be NULL). */
uint16_t errscope_handlerplace(uint16_t *behind);

/** @brief A Gosub can run this code.  Asked where an entry stands or ends, also by a Goto or
 *         Pop out of blocks inside that of the entry. */
int errscope_bygosub(void);

/** @brief Something of the running call can wait at a Return or Pop Gosub here. */
int errscope_waits(void);

/** @brief The places of the procedure number proc, 0: of the main program. */
uint16_t errscope_places(uint16_t proc);

/** @brief The bytes of the frame of the procedure that is open, without its Defer block: given in
 *         every pass in front of its errscope_endproc; asked in a later pass for the procedure
 *         number proc, if it has places. */
void errscope_setframe(uint16_t bytes);
uint16_t errscope_frame(uint16_t proc);

#ifdef BLITZ2_SIZECHECK
/** @brief The check of the numbers for the compiler of the test runs
 *         (sizecheck.h says how it is built): every program's passes must
 *         meet the same blocks, SetErr, Defer, labels and Goto at the same depths
 *         with the same bytes on the stack, and in a later pass a Goto must
 *         find at its label what the first pass has left behind.  Every pass gives out
 *         the places, and they must be the same. */
struct errscopecheck {
    uint32_t sum, firstsum;     /**< over the events of this and the first pass */
    struct errplaces given;     /**< the places a later pass gives out */
    uint32_t places;            /**< over those of the first pass */
    uint8_t placeskew;          /**< the later passes meet one Gosub more (the test of the
                                     comparison of the places) */
    uint32_t skew;              /**< added to the Goto counted in a later pass (the test of
                                     errscope_passend) */
    uint8_t bad;                /**< a pass was different */
    /** the events, if set.  what: 'B' block, 'b' next branch, 'e' its
     *  end, 'S' SetErr, 'C' it counts, 'D' Defer, 'l' label, 'G' Goto, 'F' the
     *  label of a Goto further up, 'P' Pop, '.' the end of a pass (number:
     *  any and tests, 4 more with a Defer).  value: 'B' the kind, 'S' it counts,
     *  'D' a Return there tests, 'b', 'e', 'P' and 'G' the depth to remove
     *  from, 'F' the blocks still open.
     *  In the later passes also the places, with other numbers than depth, keep and
     *  value: 'd' a Defer: its place, the end of its range, 1 it takes the first free one + 2
     *  errscope_bygosub; 'h' a SetErr that counts: errscope_handlerplace, the place behind the Defers,
     *  errscope_bygosub; 'x' a block or branch ends: struct endplaces, the handler + 1, with
     *  between 256 more; 'r' a Return or Pop Gosub: errscope_waits; 'n' a procedure begins: its
     *  places; 'm' the source ends: the places of the main program, its handlers; 's' the
     *  same of the store */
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
