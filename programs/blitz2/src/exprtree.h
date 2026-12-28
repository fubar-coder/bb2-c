/*
 * exprtree.h - the nodes of an expression (issue #1180): a node for each
 * binary operator, each bracket, each NOT, each run of minus signs and the
 * expression itself, and a leaf for each operand.  An expression is built
 * whole before its code is written (a unit, exprtree_begin): its nodes stay
 * in the arena until the unit ends, and each part of its code is an action
 * (struct expract) in the unit's list, in the order of a walk of the tree
 * that writes a node's enter actions before its children and its exit
 * actions after them; the unit's owner runs them when the expression is
 * built (exprtree_run).  The arena is a static block and further blocks
 * from the system, which prepstack gives back for every statement.
 *
 * An operand is a leaf of the walk that records where its code begins and
 * ends.  A simple element is parsed into a leaf of its own (op: its ELK_*
 * kind), whose code is an action; a string literal is such a leaf as well
 * (ELK_STRING), its text written to the literal area while it is read.  A
 * variable's path (an array's indexes, fields, field arrays, pointers) is
 * read by calcvar's parse part (varparse, parse.c) into a node per step,
 * each with the action of its code, and a variable node at the end, which
 * an element makes its leaf; a string variable is a variable's leaf.  A
 * procedure, OS or library call is a node whose parameters are read
 * between its enter actions and its exit actions; a leaf of the call's
 * value follows it (a string result is a call's).  The operators on
 * strings (+ and the comparisons) are operator nodes like the others: the
 * string protocol (the work area, a length on the stack per string) is
 * kept by the order of the actions.
 *
 * exprtree_climb is the evaluator's walk (blitz2.s:8983 eval5's control):
 * it reads an operand, and while the next operator binds tighter than the
 * pending one it reads that operator's right operand (recursing once per
 * higher precedence, as eval5 did) and builds the operator; along a chain
 * of one precedence it iterates.  What an operand is and what an operator
 * is built into are the hooks exprtree_operand to exprtree_emit (eval.c).
 * The pending operators, brackets, NOTs and the expression are counted:
 * the 65th is "Precedence Stack Overflow" (exprtree_overflow), the limit
 * of the original's precedence stack.
 *
 * Pure C99 without the compiler's globals or AmigaOS headers: blitz2
 * compiles it, and the host test
 * (programs/blitz2/tests/host/test_exprtree.cpp) compiles it with the
 * native compiler.  Where the original's routines went:
 * docs/blitz2/expression-tree.md.
 */
#ifndef EXPRTREE_H
#define EXPRTREE_H

#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The kinds of node. */
enum {
    EXN_EXPR = 1,               /* an expression (eval3, a function argument, an index...) */
    EXN_BRACKET,                /* ( ) or { } */
    EXN_NOT,                    /* NOT and the rest of its expression */
    EXN_NEG,                    /* a run of minus signs before an element (op: how many) */
    EXN_BINOP,                  /* a binary operator */
    EXN_LEAF,                   /* an operand: the code start..end of what it read;
                                   op: its element kind (ELK_*); 0: the operand of the walk,
                                   or the value of a call (callcont) */
    EXN_RESULT,                 /* an operand that is the result of an operator now */
    EXN_VAR,                    /* a variable with its path, read by calcvar's parse part
                                   (varparse, parse.c); an element's leaf in an expression */
    EXN_STEP,                   /* a step of a variable's path (op: its VST_* kind), its
                                   code an action recorded when it is read */
    EXN_CALL,                   /* a procedure, OS or library call (op: its CLK_* kind);
                                   its parameters are read between its enter and exit
                                   actions, then a leaf of its value follows it */
    EXN_EVAL                    /* an evaluation (maineval2: the expression of a statement,
                                   a parameter, an index): its state at the enter action,
                                   the conversion and the pushes of its exit action */
};

/** @brief The facts of a BINOP (exprnode.lflags), decided when it is
 *         built and read by its code. */
enum {
    BNF_LRAW = 1,               /* the left operand is a raw Quick (#1178) */
    BNF_RRAW = 2,               /* the right operand is one */
    BNF_RCMP = 4,               /* the right operand was lowered by a comparison (#1182) */
    BNF_WORDS = 8,              /* a later array index, both operands Byte or Word values (#1179) */
    BNF_FOLD = 16,              /* both operands constants: folded */
    BNF_OWNLEFT = 32,           /* a comparison's left operand gets its own type back (#1177) */
    BNF_NOFOLD = 64,            /* the result is no constant (^: nocando) */
    BNF_P5 = 128,               /* the build's typing refused it, the typing pass may take it (a fraction
                                   under a bit operator, a shifted constant with a point): its
                                   code is the typing pass's or "Illegal Operator for Type" */
    BNF_DIRECT = 256            /* + of two strings read in their own memory: the addresses of
                                   their characters into a0 and a1 (eval.c strletdecide) */
};

/** @brief The facts of an EVAL (exprnode.lflags). */
enum {
    EVF_RAWCUT = 1,             /* a raw Quick rounded down at the end (#1178) */
    EVF_CONV = 2,               /* converted from tbefore to the type asked for, tafter */
    EVF_P5 = 8,                 /* the code is the typing pass's (eval.c p5exit): left
                                   its root (a struct p5node), vtype how its value is taken
                                   (exprtyping.h ETC_*) */
    EVF_FIT = 16,               /* p5exit writes the type got (no wanted type, 48.16: a Quick,
                                   a Long or a Float at run time) */
    EVF_QWRAP = 32,             /* the conversion to a Quick wraps (the left-shift wrap at the
                                   top, type-system-rework's ETX_SHIFTWRAP), not saturated */
    EVF_INTINT = 64,            /* the 48.16 argument of the intrinsic Int, compiled inline:
                                   p5exit writes its value towards zero as a Long */
    EVF_INTFRAC = 128,          /* the 48.16 argument of the intrinsic Frac, compiled inline:
                                   p5exit writes its fraction as a Quick */
    EVF_DIRECT = 256            /* a string left in its own memory: no value, nothing pushed */
};

/** @brief The kinds of call (exprnode.op of a CALL).
 *
 * The call is looked up, its node made, its enter action recorded, its
 * parameters read (each an expression of its own, its code and its push
 * recorded as it is read: the node's children), then its exit action
 * recorded (eval.c). */
enum {
    CLK_PROC = 1,               /* a Function in an expression, f{...} (afunction) */
    CLK_OS,                     /* an OS library function, Name_(...) (amigalib) */
    CLK_LIB                     /* a library function, Name(...) (libfunction) */
};

/** @brief The facts of a CALL (exprnode.lflags), set by its actions. */
enum {
    CLF_SB = 1,                 /* PROC: in a string expression: a3 pushed (dopusha3) */
    CLF_A45 = 2,                /* OS: a parameter in a4 or a5: a4/a5 saved (#958) */
    CLF_A3 = 4,                 /* LIB: a3 saved with the registers below regat (#46) */
    CLF_INLINE = 8              /* LIB: compiled inline (an intrinsic, eval.c intrinsics[]) */
};

/** @brief The steps of a variable's path (exprnode.op of a STEP).
 *
 * They are what calcvar's parse part read, in the order their code is
 * written.  The index of an INDEX and of a BRCLOSE (its subtree) is
 * compiled into D(regat) before the step: its code is aux..start. */
enum {
    VST_LIST = 1,               /* a List array's current item a(): value the array's offset */
    VST_INDEX,                  /* an array's index in D(regat): the first one (VSF_FIRST)
                                   scaled by value (the element size), a later one multiplied
                                   by the dimension at value (makelmul); off the dimension the
                                   check (VSF_CHECK) compares with */
    VST_ARRAY,                  /* the indexes done: the array's base (value its offset) plus
                                   the index into a2, a List array's item header skipped (VSF_LIST) */
    VST_PFIX,                   /* a pointer array's element followed: its pointer into a2 */
    VST_BASE,                   /* a NewType variable's address into a2: value its offset */
    VST_BROPEN,                 /* [ of a field array: off the offset so far added to a2, a2 saved */
    VST_BRCLOSE,                /* ] : a2 back, the index checked against value (VSF_CHECK) */
    VST_BRSCALE,                /* the field array's index scaled by value and added to a2 */
    VST_DEREF,                  /* a pointer field followed: its pointer at off(a2) into a2,
                                   a BCPL pointer (VSF_BCPL) times 4 */
    VST_END                     /* the path done: off the offset so far added to a2 */
};

/** @brief The facts of a STEP (exprnode.lflags; ELF_LOCAL as for a leaf). */
enum {
    VSF_CHECK = 1,              /* INDEX, LIST, BRCLOSE: runtime error checking's check */
    VSF_FIRST = 2,              /* INDEX: the first index */
    VSF_LIST = 4,               /* ARRAY: a List array */
    VSF_BCPL = 8                /* DEREF: a BCPL pointer (@) */
};

/** @brief The element kinds of a LEAF an element makes (exprnode.op).
 *
 * The element is parsed into its leaf, the leaf's code is an action. */
enum {
    ELK_CONST = 1,              /* a number: a literal, #constant, SizeOf, On, Off, Maximum... */
    ELK_PI,                     /* Pi */
    ELK_VAR,                    /* the value of a variable or a field */
    ELK_ADDROF,                 /* &var */
    ELK_LABEL,                  /* ?label */
    ELK_USED,                   /* Used Object */
    ELK_ADDR,                   /* Addr Object(n) */
    ELK_ERRNUM,                 /* ErrNum ("Ern") */
    ELK_STRING                  /* a string literal "...": value its place in the literal
                                   area (data1), aux its length */
};

/** @brief The flags of a node (exprnode.flags). */
enum {
    EXF_RAW = 1,                /* LEAF, RESULT: a raw Quick under a Long type so far (#1178) */
    EXF_CMP = 2,                /* LEAF, RESULT: lowered by a comparison (#1182) */
    EXF_BYTEVAL = 4,            /* LEAF: the operand is one byte value (#978) */
    EXF_BYTECONST = 8,          /* LEAF: the operand is one integer constant from 128 to 255
                                   (#978; right: its leaf) */
    EXF_COMPARE = 16,           /* BINOP: a comparison, the right operand starts at type 0 (#1177) */
    EXF_ABSORBED = 32,          /* NEG: its minus signs are in the literal's FFP value (#1186) */
    EXF_INTCONST = 64           /* LEAF: the operand is one integer constant (right: its leaf;
                                   a comparison takes it in the compared type, cmpconst) */
};

/** @brief The facts of an element's LEAF (exprnode.lflags).
 *
 * They are what its parse part found for its emit part, and what the
 * emitted code is for the code after it. */
enum {
    ELF_POINT = 1,              /* CONST: a literal with a point or an exponent */
    ELF_CUT = 2,                /* CONST: such a literal made a whole number (#1186: litcut) */
    ELF_FOLD = 4,               /* CONST: a constant of the fold (the forthstack's constgot 0) */
    ELF_BYTE = 8,               /* VAR: a Byte value, extended to a Word (#978) */
    ELF_RAW = 16,               /* VAR: a Quick held raw under a Long (#1178: rawq) */
    ELF_CONV = 32,              /* VAR: converted from own to tafter (#1177, #1179: bconv) */
    ELF_WORD = 64,              /* VAR: a Byte or Word value (#1179: wordval) */
    ELF_REF = 128,              /* LABEL: the reference to the label is made at emit */
    ELF_LOCAL = 256,            /* VAR, ADDROF, the node VAR and a STEP: a local variable
                                   (varmode: its a4 offset) */
    ELF_SIGNEXT = 512,          /* CONST: a Word leaf compared with a byte value: the byte it
                                   stands for, sign-extended (#978) */
    ELF_DROP = 1024,            /* VAR: a comparison's left operand: the conversion not
                                   written, its own type kept (#1177) */
    ELF_FFP = 2048,             /* CONST: a comparison's left operand made a whole number:
                                   its FFP value (aux) written (#1186) */
    ELF_NARROW = 4096,          /* CONST, VAR: the last code of a later array index, only
                                   its low word built: a constant's move.w, a conversion
                                   to Long without its ext.l (#1179, arrevalchk) */
    ELF_DIRECT = 8192,          /* STRING, VAR of a string: the address of its characters
                                   loaded, no copy in the work area; tbefore: the move.l that
                                   loads it without its source, 0: written by its operator */
    ELF_KEEP = 16384,           /* such a VAR, the left one: its path's address (a2) kept in
                                   D(regat) while the right operand is evaluated */
    ELF_BASE = 32768            /* such a left operand, the right one in the work area: the
                                   string base got in its place (makesbase) */
};

/** @brief What the source read for a node holds (exprnode.reg of a LEAF, a
 *         RESULT, a VAR and an EVAL), for the string read in its own
 *         memory (exprtree_direct and the functions beside it).
 *
 * EXR_CALL and EXR_CANWRITE count at any depth: in a parameter and in an
 * index too, and in the index of an index.  A call is what the source
 * writes as one (an EXN_CALL): a Function of the program, a library
 * function (also one compiled inline: Len, Asc, Int, Frac) or an OS call.
 * An operator, a conversion, a runtime error check or ErrNum that is
 * compiled as a jsr of a library routine (a Float or Quick operation in an
 * index, a comparison of strings there) is none: it changes no variable of
 * the program, which is the reason why a call counts at all. */
enum {
    EXR_CALL = 1,               /* a call */
    EXR_CANWRITE = 2,           /* a call that can write a variable of the program: a
                                   Function of the program, an OS call (it can get any
                                   address), a library function with a parameter that
                                   takes a variable by its address (BL_VARPTR:
                                   FileRequest$) or a whole array or List (BL_ARRAY:
                                   StringSort of risortlib, NextItem); a library
                                   function that writes to an address it gets as a
                                   number is not recognised */
    EXR_PTR = 4,                /* VAR and its element's leaf: the path follows a pointer
                                   (*p\s, a pointer array's element, a pointer field on
                                   the way); a pointer in an index of it is not meant */
    EXR_STRING = 8,             /* VAR and its element's leaf: the path ends in a string
                                   (not in a pointer to one) */
    EXR_INDEX = 16              /* VAR and its element's leaf: an array element, a List's
                                   current element, an index of a field on the way */
};

/** @brief The limit of the counted nodes (the original's precstack: 64
 *         entries). */
#define EXPRTREE_PENDING 64

/** @brief The number of nodes of the arena's static block (168, 7728 bytes
 *         on the 68000).
 *
 * An expression's nodes and the actions of its code stay in the arena
 * until it is built and its code written; what the static block cannot
 * hold is in further blocks (EXPRTREE_BLOCK).  Its size holds the pending
 * nodes with their left operands of any expression (161 nodes,
 * docs/blitz2/expression-tree.md, "Node bound") and a usual line's
 * expression. */
#define EXPRTREE_NODES 168

/** @brief A node of an expression.
 *
 * BINOP: op the operator (exprtype.h's ETO_*), prec its
 *         precedence, left the operand before it (a LEAF or a RESULT),
 *         right the one after it (once read), start where the right
 *         operand's code begins, reg the register of the left operand,
 *         tbefore the left operand's type, vtype the type so far after
 *         the right one, tafter the result's, lflags the facts the build
 *         decided (BNF_*), flags those of the code before it (EXF_*).
 *         LEAF of the walk (op 0): start..end its code (end 0: none to
 *         look at), tbefore its type, value and aux the caller's (eval.c:
 *         the action its code begins with, the code recorded before it);
 *         a RESULT the same, value of its operator's left operand.  LEAF
 *         of an element (op its ELK_*): tbefore the type so far it was
 *         read under, own its own type, tafter the type so far after it,
 *         lflags its facts (ELF_*), value, aux, vtype and off what its
 *         kind needs (eval.c, libcall.c; docs/blitz2/expression-tree.md),
 *         start..end the code its action wrote.  VAR (parse.c, varparse):
 *         value the variable or its last field (struct var *), aux its
 *         type (struct type *), vtype and off calcvar's type and offset,
 *         lflags ELF_LOCAL.  STEP (op its VST_*): value, off and lflags
 *         (VSF_*, ELF_LOCAL) what its kind needs, start..end the code
 *         stepemit wrote.  EVAL (eval.c, maineval2): tbefore the type got,
 *         tafter the type of the result, lflags its EVF_*, value, aux and
 *         off what its enter action kept.  What was read for a string
 *         (exprtree_direct): a LEAF of the walk has in left the leaf of
 *         the element it is (brackets around it left out; NULL: behind a
 *         minus sign or NOT), a RESULT its BINOP (in a unit; else NULL), an
 *         EVAL in right the one of its whole expression; LEAF, RESULT,
 *         VAR and EVAL in reg their EXR_*; a VAR, and the leaf it becomes,
 *         in right the variable its path begins with (a struct var *, to
 *         compare only) and in prec the sum of the offsets of the path's
 *         fields.  CALL (op its CLK_*): tbefore
 *         the type so far it was read under, own the type of its value;
 *         a PROC's value the procedure (struct proc *), aux the movem mask
 *         its enter action saved (savem), reg regat before the
 *         parameters; an OS call's value the library function's entry
 *         (looktoke's sub), aux its token's library (struct blitzlib *)
 *         until the enter action, then the movem.l (a7)+ of the registers
 *         that action saved, off the offset of its library base, reg the
 *         number of parameters; a library function's value its entry
 *         (looktoke's sub), aux its library (struct blitzlib *), off its
 *         form (libform's, as an offset from value), vtype the movem mask
 *         its enter action saved, reg regat before the parameters, prec
 *         its intrinsic (eval.c intrinsics[]: the index + 1; 0 none);
 *         lflags its CLF_*.  The counted ones (EXPR,
 *         BRACKET, NOT, BINOP) are linked by down, the pending one
 *         below. */
struct exprnode {
    struct exprnode *down;
    struct exprnode *left, *right;
    unsigned long start, end;
    unsigned long value, aux;
    unsigned short prec;
    unsigned short op;
    unsigned short tbefore, tafter;
    unsigned short vtype;
    short off;
    unsigned char kind, reg, flags, own;
    unsigned short lflags;
};

/** @brief The hooks of the walk, defined by the caller (eval.c; the host
 *         test its own).
 *
 * ctx is the caller's.  They are functions, not pointers: the walk
 * recurses once per level, and each value it keeps is part of every
 * level's frame (#1080). */
/** reads the operand l (a new LEAF) and the operator after it: its
 *  precedence (0: none), *op its ETO_* */
unsigned exprtree_operand(void *ctx, struct exprnode *l, unsigned *op);
/** the operand l is read; consumer is the operator that will take it
 *  (the next one if it binds tighter than the pending one, else the
 *  pending one; ETO_END: none) */
void exprtree_left(void *ctx, struct exprnode *l, unsigned consumer);
/** no operator binds tighter than the pending one: the level ends with
 *  its left operand l */
void exprtree_done(void *ctx, struct exprnode *l);
/** the operator n (op, prec, left set) is next, before it is counted */
void exprtree_pre(void *ctx, struct exprnode *n);
/** n is counted, its right operand is read next */
void exprtree_enter(void *ctx, struct exprnode *n);
/** n's right operand n->right is read: type n (n->tafter) and give it its
 *  code */
void exprtree_emit(void *ctx, struct exprnode *n);

/** @brief The size of a further block of the arena in bytes. */
#define EXPRTREE_BLOCK 4096

/** @brief The caller's error functions, which never return.
 *
 * exprtree_overflow is for the 65th counted node ("Precedence Stack
 * Overflow"), exprtree_nomem for a further block of the arena that the
 * system does not give ("Out of Memory"). */
#ifdef __GNUC__
__attribute__((noreturn))
#endif
void exprtree_overflow(void);
#ifdef __GNUC__
__attribute__((noreturn))
#endif
void exprtree_nomem(void);

/** @brief The caller's memory for a further block of the arena.
 *
 * exprtree_getblock returns EXPRTREE_BLOCK bytes, or NULL when the system
 * has none; exprtree_freeblock gives such a block back. */
void *exprtree_getblock(void);
void exprtree_freeblock(void *block);

/** @brief Every node free, none pending, the further blocks given back
 *         (prepstack, the end of a pass). */
void exprtree_reset(void);

/** @brief A new node of kind kind, cleared.
 *
 * It comes from the static block, or from a further block when that is
 * full; when the system has no further block, exprtree_nomem is called,
 * once, and nothing is retried. */
struct exprnode *exprtree_new(unsigned kind);

/** @brief size bytes from the arena, aligned as a node, not cleared;
 *         released with the nodes (exprtree_release, exprtree_reset). */
void *exprtree_alloc(unsigned size);

/** @brief memset of the C library, called as a function: a node is
 *         cleared with it.
 *
 * memset of a node's constant size is expanded by gcc under -Os to a loop
 * of clr.b on the 68000 (a byte per step; nodes and actions are made for
 * every element of an expression); under another name (the symbol of
 * libnix's memset) gcc does not know it as the builtin and calls it, and
 * libnix clears by longs and movem. */
#ifdef __m68k__
void *exprtree_memset(void *p, int c, size_t n) __asm__("_memset");
#else
#define exprtree_memset memset
#endif

/** @brief Counts n (makes it pending) with operator op and precedence prec.
 *
 * The 65th calls exprtree_overflow. */
void exprtree_push(struct exprnode *n, unsigned op, unsigned prec);

/** @brief The pending node on top (NULL: none). */
struct exprnode *exprtree_top(void);

/** @brief n is done: a counted n is no longer pending (with the nodes
 *         counted after it); outside an expression being built (a unit,
 *         exprtree_begin) n and everything allocated after it are free.
 *
 * Inside a unit the nodes stay until the unit's end (exprtree_unwind).
 * The further blocks stay with the arena for the next nodes until
 * exprtree_reset. */
void exprtree_release(struct exprnode *n);

/** @brief A place in the arena (exprtree_mark), to free it back to
 *         (exprtree_unwind). */
struct exprmark {
    void *block;                /* the block (NULL: the static one) */
    char *at;                   /* the first free byte */
};
struct exprmark exprtree_mark(void);
void exprtree_unwind(struct exprmark m);

/** @brief The bytes of the arena in use; the number of nodes in use when
 *         only nodes are allocated; the number of pending ones; the
 *         number of further blocks the arena holds. */
unsigned long exprtree_used(void);
unsigned exprtree_live(void);
unsigned exprtree_pending(void);
unsigned exprtree_blocks(void);

/** @brief The walk of one level (eval5), returning the precedence of the
 *         operator that ends it (0: none), *op that operator, *last the
 *         level's operand (a LEAF, or the RESULT of its last operator).
 *
 * There must be a pending node (the expression's, or an operator's). */
unsigned exprtree_climb(void *ctx, unsigned *op, struct exprnode **last);

/** @brief An action of the emission: a part of a node's code.
 *
 * While an expression is built (a unit) its code is not written: each
 * part of it is an action, appended to the unit's list in the order the
 * expression is read, which is the order of a walk of its tree that
 * writes a node's enter actions before its children and its exit actions
 * after them.  The unit's owner runs the actions when the expression is
 * built (exprtree_end); fn writes the code from the action (p the node it
 * belongs to or what it needs, x and y its arguments) and the emitter's
 * state, ctx is the caller's record of that state at the action (eval.c:
 * regat, varmode, evaldepth). */
struct expract;
typedef void exprtree_actfn(struct expract *a);
struct expract {
    struct expract *next;
    exprtree_actfn *fn;
    void *p;
    unsigned long x;
    unsigned short y;
    unsigned short ctx[3];
};

/** @brief The unit being built, saved while another one is (evalconst:
 *         a constant computed in the middle of an expression). */
struct exprunit {
    struct expract *first, **tail;
    int building;
};

/** @brief A new unit: the one being built (if any) is saved in *outer;
 *         exprtree_suspend: none is built until exprtree_end(outer). */
void exprtree_begin(struct exprunit *outer);
void exprtree_suspend(struct exprunit *outer);

/** @brief The unit's actions, in order; the saved unit *outer is the one
 *         being built again. */
struct expract *exprtree_end(struct exprunit *outer);

/** @brief An expression is being built (inside a unit). */
int exprtree_building(void);

/** @brief The actions from a on run in order (exprtree_runact each, the
 *         caller's), the code of a unit written. */
void exprtree_run(struct expract *a);
void exprtree_runact(struct expract *a);

/** @brief The actions of a unit are being run. */
int exprtree_replaying(void);

/** @brief A new action fn appended to the unit being built, cleared but
 *         for fn (there must be one: exprtree_building). */
struct expract *exprtree_act(exprtree_actfn *fn);

/** @brief The last action of the unit being built (NULL: none yet). */
struct expract *exprtree_lastact(void);

/** @brief Facts of the source being read (EXR_CALL, EXR_CANWRITE).
 *
 * exprtree_readfact notes one; exprtree_readbegin begins a part of the
 * source (an operand, an evaluation, a variable's path) and returns the
 * facts noted before it, exprtree_readend ends it: it returns the part's
 * facts, which are the enclosing part's from then on as well. */
void exprtree_readfact(unsigned facts);
unsigned exprtree_readbegin(void);
unsigned exprtree_readend(unsigned outer);

/** @brief The strings that are read in their own memory (OpenSpec change
 *         string-direct-paths, design decisions 2 to 5): questions to the
 *         tree without a side effect.
 *
 * n is an operand (BINOP's left or right), an evaluation (EVAL: its whole
 * expression), or a variable node or its element's leaf (the target of an
 * assignment: varparse, parse.c).  They are answered as soon as n is
 * read, before its code is written, inside the unit that n belongs to
 * (outside one a released node is gone).  For any other node, and where
 * the tree does not know, the answer is the one that keeps the general
 * code.
 *
 * exprtree_strleaf: the leaf of the string n is, when n is one string
 *   literal (op ELK_STRING: value its place in the literal area, aux its
 *   length) or one string variable, field or element (op ELK_VAR, or a VAR:
 *   vtype and off say where its address is), brackets around it or not; an
 *   index may hold calls.  NULL: anything else (an operator, a call, a
 *   number, a pointer to a string).
 * exprtree_direct: the same leaf when n is also read without a call (no
 *   EXR_CALL), else NULL.
 * exprtree_canwrite: n holds a call that can write a variable of the
 *   program (EXR_CANWRITE), at any depth; n may be any operand, a string or
 *   not.
 * exprtree_pointer: the path of the string n follows a pointer; 0 for a
 *   literal, 1 where exprtree_strleaf has no leaf.
 * exprtree_samevar: the strings a and b name the same variable or field in
 *   the source.  Indexes are not compared (a$(1) and a$(2) are the same),
 *   nor is what a pointer points to (*p\s and rr\s differ:
 *   exprtree_pointer).  1 also when a or b has no leaf, and for two
 *   fields behind the same pointer variable whose offsets have the same
 *   sum; 0 when one is a literal. */
const struct exprnode *exprtree_strleaf(const struct exprnode *n);
const struct exprnode *exprtree_direct(const struct exprnode *n);
int exprtree_canwrite(const struct exprnode *n);
int exprtree_pointer(const struct exprnode *n);
int exprtree_samevar(const struct exprnode *a, const struct exprnode *b);

#ifdef __cplusplus
}
#endif

#endif
