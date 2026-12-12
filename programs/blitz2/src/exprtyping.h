/*
 * exprtyping.h - the typing pass (OpenSpec changes
 * expr-tree-5-operand-typing, design decisions 1 and 6-10, issues #1216,
 * #1183; and type-system-rework): a pure function over the finished tree
 * of an expression that decides, for every operation, the format it
 * computes in (a whole number of its type, 16.16, 48.16 or Float), the
 * conversions of its two operands, the path of its code and, for the
 * expression, how its value is taken (at the consumer).  The flow typing
 * at build time stays for the errors (exprtype.c); this pass is the second
 * one over the tree (design decision 1), its decisions are what the
 * emission follows.  It has two steps: the classes of the rules of
 * type-system-rework (exprtyping_classify: the class of every node from
 * its operator and its operands, the named exceptions of the destination)
 * and the decisions of the code by those classes (exprtyping_type).  What
 * the classes refuse is refused (the user's decision of 2026-11-29, Q-A).
 *
 * The pass reads the tree (struct exprtyping_node: the operands, the
 * operators, the variables' types and the constants' values) and writes
 * its decisions into the nodes (the out part) and the result.  It has no
 * state of its own, allocates nothing and calls nothing but itself,
 * memset and the stack check (stackcheck.h: empty outside the 68000
 * build), so blitz2 and the host test
 * (programs/blitz2/tests/host/test_exprtyping.cpp, which checks every
 * class of exprtyping_classify against the matrix model's EM_RULES_TSR and
 * the decisions of exprtyping_type) compile the same file.  The recursion
 * is as deep as the tree; blitz2's trees are bounded by the precedence
 * stack (exprtree.h, EXPRTREE_PENDING) along a nesting, and along a chain
 * of one precedence the left operand is the deeper one (the tree of
 * l+a+b+... is a chain of left operands), bounded only by the line: every
 * recursive function checks the stack at its entry (Fixed (#1267)).
 *
 * Pure C99 without the compiler's globals or AmigaOS headers.
 */
#ifndef EXPRTYPING_H
#define EXPRTYPING_H

#include <stdint.h>

#include "exprtype.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The kinds of node. */
enum {
    ETN_VAR = 1,                /* a variable or a function value: type its type */
    ETN_CONST,                  /* a literal or a constant: num/den, point */
    ETN_BIN,                    /* a binary operator: op (ETO_*), l, r */
    ETN_NEG,                    /* a minus sign (a run of them: even) before an element: l */
    ETN_NOT                     /* NOT and the rest of its expression: l */
};

/** @brief The format a value is held in (exprtyping_node.fmt). */
enum {
    ETF_TYPE = 0,               /* as its type is held today: a whole number in its size, a Quick
                                   16.16, a Float FFP */
    ETF_Q16,                    /* 16.16 in one register (D0) */
    ETF_Q48                     /* 48.16 in a register pair: D0 the low 32 bits, D1 the high ones */
};

/** @brief The path of an operation's code (exprtyping_op.path). */
enum {
    ETY_PLAIN = 'p',            /* both operands in las = ras, today's handler of that type; a
                                   Mod with the result Quick or Float is the exact Mod (an operand
                                   with a fraction) */
    ETY_COMPARE = 'c',          /* a comparison in the common type las = ras, the lower operand up */
    ETY_EXACT = 'x',            /* a comparison of two values in their own formats, exactly (a Long
                                   with a Quick, or the two sides of a fractional comparison) */
    ETY_Q16 = '1',              /* a 16.16 operation (qmul, qdivide, an exact Mod) */
    ETY_Q48 = '3',              /* a 48.16 operation */
    ETY_MIXED = 'm',            /* a Quick and a whole number under a Long by the routines of #1178
                                   (mixmult, lqdiv, longdiv): lwide, rwide mark the Quick operand */
    ETY_SHIFT = 's'             /* a shift by the classes' own code (task 4.4 of type-system-rework):
                                   of Quick class in 48.16 (the left operand in las, a 48.16 pair
                                   when lwide; result ET_LONG, ETF_Q48); the count in ras */
};

/** @brief An operand that is a constant (exprtyping_op.lfrom, rfrom):
 *         folded, it is no operand of its own type. */
#define ETY_CONST 0xff

/** @brief How the expression's value is taken (exprtyping_result.consumer). */
enum {
    ETC_TYPE = 0,               /* not computed in a fractional format: its type, converted to the
                                   wanted one as today */
    ETC_BOOL,                   /* a comparison: Word -1 or 0 */
    ETC_KEEP,                   /* the 16.16 value (a 48.16 one: its low 32 bits) as a Quick; no
                                   wanted type and a whole value at the top (a bit operator,
                                   shift or NOT): that value */
    ETC_FLOOR,                  /* the whole part, rounded down, as a Long */
    ETC_FIT,                    /* no wanted type, 48.16, decided at run time: a Quick when the
                                   value fits one, else a Long when it is whole and fits one,
                                   else a Float (blitz2: where the type got is pushed; in a
                                   condition its whole part rounded down as a Long) */
    ETC_SAT,                    /* a wanted Quick, 48.16 (the classes, task 4.2 of
                                   type-system-rework): the Quick rounded down and saturated,
                                   $7FFFFFFF above and $80000000 below the Quick range */
    ETC_TOFLOAT                 /* a wanted Float, 48.16 (the classes): the Float of the value */
};

/** @brief The decision for a binary operator (the out part of a BIN).
 *
 * lfrom is the left operand's own type (ETY_CONST: a constant; ET_QUICK
 * for a fractional subtree), las the type it is taken in and lwide that
 * it is taken as 48.16; the same for the right operand.  result is the
 * type after the operation (ETY_Q16: ET_QUICK, ETY_Q48: ET_LONG, a
 * comparison ET_WORD). */
struct exprtyping_op {
    unsigned char path;         /* ETY_* */
    unsigned char lfrom, las, lwide;
    unsigned char rfrom, ras, rwide;
    unsigned char result;
    unsigned char fast;         /* ETY_Q48: both operands narrow (their high part the sign
                                   extension of the low part; the fast path decided now);
                                   ETY_PLAIN: a Long / of two values in the Word range by the
                                   inline DIVS.W of #1179 (the whole-width rule) */
};

/** @brief A node of the tree.
 *
 * The in part is the caller's: kind, op (BIN), type (VAR), the value of a
 * CONST as num/den (den > 0; a literal: its decimal digits, den a power of
 * ten) and point (a literal with a point or an exponent), inexact (a
 * literal whose num/den is not its written value, as blitz2's FFP value:
 * its written value is not exact in 16.16), even (a NEG that is a run
 * of an even number of minus signs), l and r.  The
 * out part is the pass's: typed (the node was typed), t the type of its
 * value as its consumer takes it, fmt its format, own the type it is
 * computed in when that differs from t (a bit operator in a Float
 * comparison: computed whole, taken as a Float), and o for a BIN. */
struct exprtyping_node {
    /* in */
    unsigned char kind;         /* ETN_* */
    unsigned char op;           /* BIN: ETO_* */
    unsigned char type;         /* VAR: ET_BYTE .. ET_FLOAT */
    unsigned char point;        /* CONST: written with a point */
    unsigned char inexact;      /* CONST with a point: the written value is not exact in 16.16
                                   (0: judged on num/den) */
    unsigned char flt;          /* CONST with a point: a Float beside every operand, never read
                                   as a Quick (Pi: blitz2 fetches it as a Float whatever the
                                   type so far) */
    unsigned char even;        /* NEG: a run of an even number of minus signs (blitz2's EXN_NEG
                                   with its count): one node, typed as one minus sign, its value
                                   the operand's (each minus sign negates in the node's type) */
    int64_t num, den;           /* CONST: the value num/den */
    int64_t q;                  /* CONST with qset: its written value as 48.16, the magnitude cut
                                   down to 1/65536 (#1250): its value in Quick class, where num/den
                                   (blitz2: the FFP value of a literal with a point, the Long of a
                                   whole one) stays its Float or whole value */
    int64_t dnum, dden;         /* CONST with dset: its written decimal value dnum/dden (its
                                   value in a Float-class fold: exprtyping_constvalue_dec) */
    unsigned char dset;         /* CONST with a point: dnum/dden is set (the digits kept, the
                                   value within int64_t) */
    unsigned char qset;         /* CONST: q is set (a literal with a point below 2^47; a whole
                                   literal from 2^31 to 2^47-1, which is Quick class, a 48.16
                                   constant, beside a Quick-class operand) */
    unsigned char boolv;        /* VAR: a Word that is -1 or 0 (a comparison of strings, the
                                   compiler's leaf) */
    unsigned char case48;       /* the root: a Case of a 48.16 Select (a literal there is read as
                                   beside a Quick-class operand) */
    unsigned char casew;        /* the root: a Case of a Byte, Word or Long Select, its width (8, 16,
                                   32; 0: none), compared as an equality (#1321) */
    unsigned char pattern;      /* CONST: written with $ or %, or a #constant whose definition has
                                   such a number (the notation of a whole constant; the warning
                                   quickwrap, eval.c p5pattern) */
    unsigned char pw;           /* a decimal calculation with a point whose exact value pwv is
                                   whole, set by the compiler where it is that whole constant
                                   (Fixed (#1334)): beside a Byte, Word or Long value in a
                                   comparison, as the Case of a Byte, Word or Long Select, beyond
                                   the Long range where a whole value is needed */
    int64_t pwv;
    struct exprtyping_node *l, *r;
    /* out */
    unsigned char typed;
    unsigned char t, fmt, own;
    unsigned char wide;         /* a NEG computed in t, wider than its operand (the whole-width
                                   rule: the operand converted to t first) */
    struct exprtyping_op o;
    /* out of exprtyping_classify */
    unsigned char cls;          /* ET_BYTE, ET_WORD, ET_LONG a whole number of that width,
                                   ET_QUICK 48.16, ET_FLOAT */
    unsigned char exc;          /* ETX_*: the exception that gives this node another type */
    /* the walks along a chain's left operands (a chain of one precedence uses no stack in
       proportion to its length): the node above while a walk goes down through this
       one, and what the walk keeps of this node until it comes back up */
    struct exprtyping_node *up;
    unsigned char fr[6];
    unsigned char wbn;          /* exprtyping_type: wb_need of the node plus 1, 0 not known yet */
    unsigned char isc;          /* exprtyping_isconst plus 1, 0 not known yet (a subtree does not
                                   change once built) */
    unsigned short cgen;        /* exprtyping_classify: the class below, of the classification
                                   cgen, for the node reached as cargs says */
    unsigned char cargs[2];
    unsigned char cmemo[10];
    /* exprtyping_classify: a node of a decimal calculation beyond the Long range classed 48.16
       (#1321), its value the exact whole one */
    unsigned char decq;
    /* the decimal calculation of the subtree (dc_of), kept like isc: DC_* plus 1, 0 not known
       yet; dval its exact value */
    unsigned char dst;
    int64_t dval;
};

/** @brief The result of the pass. */
struct exprtyping_result {
    unsigned char refused;      /* the classes refused the expression ("Illegal Operator for Type") */
    unsigned char t;            /* the root's type before the conversion to the wanted type */
    unsigned char fmt;          /* the root's format (ETF_*) */
    unsigned char consumer;     /* ETC_* */
    unsigned char conv;         /* the wanted type t is converted to (0: none) */
};

/**
 * @brief Types the tree root under the wanted type want (ET_NONE: If and
 *        Print, else ET_BYTE .. ET_FLOAT: a destination or a parameter;
 *        an array index ET_LONG).
 *
 * Writes the out part of every node it types (the nodes of a folded
 * constant subtree are not typed: their constant is) and *res.  Returns 0,
 * or 1 when the expression is refused (res->refused): a tree without
 * classes, so every refusal is the classifier's.  A constant operand of a
 * bit operator, NOT or a shift count with a fraction whose whole part is
 * beyond the Long range is the low 32 bits of that whole part, as its
 * variable form (#1350).  want is never ET_STRING.
 *
 * The tree must be classed by exprtyping_classify under the same want (the
 * root's cls set, as blitz2 does before, p5end); a tree without classes is
 * refused.  Every decision follows the classes (OpenSpec change
 * type-system-rework, tasks 3.1, 3.2 and 4.1 to 4.7): a node is typed from
 * its operands; the destination reaches the expression only as its
 * conversion at the root (a constant alone at the top is read in the
 * wanted type, the conversion done at compile time), by the named
 * exceptions (ETX_*) and, for the narrow whole code of design.md
 * "Optimizations that keep the value", by the width of a destination that
 * wraps, through the operators that keep the low bits.  A node of whole
 * class without an exception is computed in its operands' type where that
 * code gives its class value for every operand value, else in the narrowest
 * whole type that does (the operands extended, the Long code; a minus sign
 * wide, a Long / of two Word-range values o.fast); a whole Mod keeps its
 * operands' type (every type's code gives the floor Mod).  The shifts (task
 * 4.4) follow their classes: a whole shift as a Long, a shift of Quick
 * class (a Quick left operand, the shift exception) in 16.16 where only its
 * low 32 bits reach the value (LSR, ASR of a 16.16 operand, a left shift at
 * the top under a Quick, Byte or Word destination), else in 48.16
 * (ETY_SHIFT, ETF_Q48); a Quick count rounded down.  Every operation of
 * Quick class (+ - * / and the unary minus; task 4.2) is computed in 48.16
 * (ETY_Q48, ETF_Q48) wherever it is, its operands typed by their classes (a
 * whole operand as a whole number); a Mod of Quick class in 48.16, in 16.16
 * where both operands are held exactly in 16.16.  ^ takes each operand as a
 * Float.  A comparison compares in Float when an operand is of Float
 * class, else exactly in the operands' own formats.  The value is taken at
 * the root by the destination: a Quick saturated (ETC_SAT), a whole number
 * rounded down (ETC_FLOOR), a Float (ETC_TOFLOAT), none as ETC_FIT; inside
 * the operation with a Float as a Float, by a bit operator, shift count or
 * NOT as its whole part, a Long rounded down.  A constant subtree is folded
 * by its classes and read by its class (task 3.3, #1231: a Quick or Float
 * class that type, a whole value its smallest type, alone at the top the
 * wanted type), as an operand of a bit operator or a shift count the
 * Quick variable of its value, its whole part rounded down (the user's
 * decision of 2026-12-08: l ASR (3/2.0) shifts by 1, 3 LSL 2.5 by 2; the
 * warning: exprtyping_constfrac).  Under a wanted Float a bit operator,
 * shift or NOT converts its value at the end (rf.f=3 AND 3 is 3.0,
 * rf.f=1.5 LSL 2 6.0), a constant with a point in it taken as under every
 * other destination.
 */
int exprtyping_type(struct exprtyping_node *root, unsigned want, struct exprtyping_result *res);

/** @brief The exceptions of the rules of type-system-rework that give a
 *         node another type or conversion than the standard rules
 *         (exprtyping_node.exc; each one's warning, spec compiler/warnings
 *         "The type exceptions warn", parse.h W_*). */
enum {
    ETX_DIVFRAC = 1,            /* the whole-division exception (C1): a whole / with its fraction
                                   under a Quick or Float destination */
    ETX_DIVQUICK = 2,           /* a whole / beside a Quick-class operand with its fraction (C3) */
    ETX_FLOATTOP = 4,           /* the top operation under a Float destination in Float (D) */
    ETX_SHIFTFRAC = 8,          /* the shift exception (E): a whole right shift with 16 fraction bits */
    ETX_SHIFTWRAP = 16          /* the left-shift wrap (J): the top left shift to a Quick wrapped
                                   (warns only for a Quick left operand: a whole one wraps
                                   as any whole value, Q15 of 2026-11-29) */
};

/** @brief What exprtyping_decimal finds in a classed tree (#1321). */
enum {
    ETD_WRAP = 1,               /* a decimal calculation beyond the Long range keeps its low 32
                                   bits where a whole value is needed (the warning decwrap) */
    ETD_OVER = 2                /* a decimal calculation, or a part of it, beyond -(2^47-1) to
                                   2^47-1 ("Numeric Over Flow") */
};

/**
 * @brief The classes of the rules of the OpenSpec change
 *        type-system-rework under the destination want (ET_NONE: no
 *        destination, If and Print; else ET_BYTE .. ET_FLOAT, a typed
 *        parameter as its type, an array index ET_LONG).
 *
 * Every node is typed from its operator and its operands only (tasks 3.1,
 * 3.2): an operation on whole numbers one step wider than the wider
 * operand (Byte to Word, Word to Long, Long stays), the unary minus and NOT
 * of a whole operand one step wider than it, NOT of a Quick a Long; an
 * operation with a Quick and no Float 48.16; with a Float Float; ^ Float; a
 * comparison a Word; a bit operator whole; a shift the type of its left
 * operand (a whole LSL, ASL a Long).  A whole constant is its smallest
 * type; a constant with a point a Quick when its written value is exact
 * in 16.16 (not inexact) or a Quick is the other operand of its operator,
 * else a Float.  A calculation of decimal whole constants beyond the Long
 * range (exprtyping_decimal; Fixed (#1321)) is 48.16 (decq) where its
 * consumer needs no whole value: the root without a wanted type or under
 * a Float, beside a Quick or a Float, an ordering comparison, = and <>
 * beside a constant or with a value outside the unsigned range of the
 * other operand's width (D-057), an operand of ^ or of + - * / Mod beside
 * a whole value that no Byte, Word, Long or Quick destination takes
 * through arithmetic operators; else it is a Long of its low 32 bits.  A
 * lone whole literal written in decimal beyond the Long range (Fixed
 * (#1327)) is 48.16 in a comparison with a Byte, Word or Long value: an
 * ordering comparison, and = and <> and the Case of a Byte, Word or Long
 * Select (exprtyping_bigcase) where it is outside the unsigned range of
 * that width (D-057).  A decimal calculation with a point the compiler
 * marked pw (Fixed (#1334)) is the whole constant of its exact value pwv,
 * classed as a decimal calculation of whole constants of that value.  The
 * destination reaches into the expression only by the named exceptions
 * (ETX_*).  Writes cls and exc of every node and the set of the
 * exceptions that warn in *warn (ETX_SHIFTWRAP only of a Quick node); returns 0, or 1 when an operator is
 * refused ("Illegal Operator for Type"; *warn 0): a leaf that is no Byte ..
 * Float value, a Float operand of NOT, of a bit operator (either side) or
 * of a shift (the shifted operand or the count); nothing else, and not
 * depending on want.  exprtyping_type takes
 * these classes for every decision (tasks 3.1, 3.2, 4.1 to 4.7).
 */
int exprtyping_classify(struct exprtyping_node *root, unsigned want, unsigned *warn);

/** @brief The node is a constant subtree, folded into one constant (no
 *         operation of its own). */
int exprtyping_isconst(const struct exprtyping_node *n);

/** @brief The value of a constant subtree in *num / *den (den > 0): a
 *         classed subtree (exprtyping_foldcls) folded by its classes
 *         (type-system-rework task 3.4; spec delta compiler/expression-
 *         types, "A constant expression gives the value of its variable
 *         form"), else (a tree the classes refuse) a literal and its minus
 *         signs exactly.
 *
 * The fold by the classes computes every node in its class as its
 * variable form computes it, the rule table of the matrix model's
 * EM_RULES_TSR: a whole number in its width (wrapped; / towards zero, Mod
 * the floor Mod: -6 Mod 4 is 2, 7 Mod -3 is -2; an operation of decimal
 * whole constants takes their exact values, #1321, so a / or Mod of a
 * calculation beyond the Long range is exact and its low bits are the
 * value of a whole class), 48.16 with a product or
 * quotient cut down to 1/65536 (the value a multiple of 1/65536), a Float
 * exactly from its operands' values, a comparison -1 or 0 on the full
 * values, the bit operators on the whole parts, the shifts as the 68000
 * (the count modulo 64; a whole left operand as a Long, a Quick's LSR on its 16.16 bits, the shift exception with 16
 * fraction bits), a division by 0 0.  The value is the node's class's,
 * before any conversion to a destination.  Returns 0, or 1 when the value
 * is beyond the exact range of the pass (int64_t numerator and
 * denominator; also a comparison with a Float whose difference is beyond
 * it), or has none. */
int exprtyping_constvalue(const struct exprtyping_node *n, int64_t *num, int64_t *den);

/** @brief The caller's value of a comparison the fold has no value for.
 *
 * Called with the comparison n of two operands, one of Float class, whose
 * operands' exact values or exact difference the fold does not know (the
 * fallback: the pass compares their FFP values).  Returns nonzero with *v
 * -1 or 0, the comparison's value; 0: no value here either. */
typedef int exprtyping_cmpfall_fn(const struct exprtyping_node *n, int32_t *v);

/** @brief The value of a constant subtree with the decimal values of its
 *         literals.
 *
 * As exprtyping_constvalue, but a literal with a point in Float class is
 * its written decimal value dnum/dden instead of its FFP value (Pi keeps
 * its FFP number): the value its consumer converts once.  The classes, and
 * every type they decide, are those of exprtyping_constvalue's values.
 * Returns 1 also when a node of Float class has no exact value: a literal
 * without its decimal value (dset 0), a numerator or denominator beyond
 * int64_t, a / or Mod of Float class by 0 (the caller's fallback).
 * Fixed (#1351): a comparison with an operand of Float class that has no
 * exact value or difference, wherever it stands in n, takes the value of
 * cmp (not NULL) where cmp gives one; that -1 or 0 feeds the operators
 * above it (the operands of a comparison are brought to their common
 * type whatever its destination). */
int exprtyping_constvalue_dec(const struct exprtyping_node *n, int64_t *num, int64_t *den,
                              exprtyping_cmpfall_fn *cmp);

/** @brief The divisor of the classed / or Mod n of two constants is 0 as
 *         the fold computes it: its value with the decimal values of its literals
 *         (exprtyping_constvalue_dec with cmp), taken as the division of n's class
 *         takes it (a whole divisor its whole value, a Quick one its 48.16
 *         value, a Float one its exact value).
 *
 * Returns 1 when that divisor is 0, 0 when it is not (or n is no classed
 * / or Mod), -1 when the divisor has no exact value (a Float-class node
 * without one, a comparison of a Float without an exact difference that
 * cmp gives no value for: the fallback decides it, the caller's). */
int exprtyping_divzero(const struct exprtyping_node *n, exprtyping_cmpfall_fn *cmp);

/** @brief A fraction of a constant is cut in the classed tree n (the
 *         warning constfrac, spec delta compiler/warnings, "A fraction cut
 *         from a constant warns"; the user's decision of 2026-12-08, "Wie
 *         Quick-Variable. ABER: Wenn der Nachkommateil nicht 0 ist, dann
 *         soll eine Warnung ausgegeben werden").
 *
 * Returns 1 when a constant subtree (exprtyping_isconst) is taken as its
 * whole part where its value, as the classes fold it, has a fraction: an
 * operand of AND, OR, EOR, &, |, NOT or BitTst, BitSet, BitClr, BitChg
 * (either side), or the count of LSL, ASL, LSR, ASR.  A shifted operand
 * keeps its fraction bits (1.5 LSL 2 is 6) and the operands of a
 * comparison are no bit operands: neither warns; a subtree that is not
 * constant has no value known at compile time.  0 otherwise, also for a
 * tree that is not classed. */
int exprtyping_constfrac(const struct exprtyping_node *n);

/** @brief A constant of the classed tree n loses both its fraction and its
 *         bits beyond 32 (the warning decwrap beside constfrac; #1350, the
 *         user's decision of 2026-12-10, round first-release, "#1350
 *         warnings; 0.5 LSL 48 as a value": "Zu 1 und 2: Wie empfohlen";
 *         with a $ or % number the decision of 2026-12-11, "decwrap beside
 *         constfrac also with a `$`/`%` number").
 *
 * Returns 1 when a constant subtree that exprtyping_constfrac finds (an
 * operand of a bit operator or NOT, a bit number or a shift count with a
 * fraction) is a calculation with a point of Quick class (the operators
 * + - * / Mod, literals without an exponent; a $ or % number or a pattern
 * #constant in it too) whose whole part, rounded down, is beyond the Long
 * range (l AND (1073741824.5*4.5), Not ($80000000-1.5): their low 32 bits
 * taken).  A whole value (0.5 LSL 48, the 48.16 value -2^47) does not.  0
 * otherwise, also for a tree that is not classed. */
int exprtyping_constfracwrap(const struct exprtyping_node *n);

/** @brief A constant left shift of Quick class in the classed tree n
 *         wraps in 48.16 (the warning shiftwrap; #1364, the user's
 *         decision of 2026-12-10, round first-release, "#1364: a warning
 *         and the variable form's value, not an error").
 *
 * Returns 1 when a constant subtree LSL or ASL of Quick class (1.5 LSL 47,
 * 0.5 LSL 48), taken as a value (the whole tree, or reached through minus
 * signs, arithmetic, comparisons and shifted operands; not an operand of a
 * bit operator or NOT, not a count), has a value beyond -(2^47-1) to
 * 2^47-1, its 48.16 value wrapped as its variable form wraps it.  Not one
 * marked ETX_SHIFTWRAP (the left-shift wrap at the top under a Quick
 * destination warns as that).  0 otherwise, also for a tree that is not
 * classed. */
int exprtyping_constshiftwrap(const struct exprtyping_node *n);

/**
 * @brief The decimal calculations of the classed tree n under the wanted
 *        type want (Fixed (#1321); spec compiler/expression-types, "A
 *        decimal constant calculation beyond the Long range keeps its
 *        exact value", compiler/warnings, "A decimal constant that wraps to
 *        32 bits warns").
 *
 * A decimal calculation is a constant subtree of + - * / Mod and minus
 * signs with at least one operator, every number of it a whole constant
 * written in decimal (no pattern: no $ or % number and no #constant whose
 * definition has one); it is computed exactly (/ towards zero, Mod with
 * the divisor's sign).  Returns ETD_OVER when the value of such a
 * calculation or of a part of it is beyond -(2^47-1) to 2^47-1, and
 * ETD_WRAP when one whose value is beyond the Long range is classed whole
 * (its low 32 bits taken) where its consumer needs a whole value: not as
 * the operand of = or <> or the Case of a Byte, Word or Long Select (the
 * bit pattern of D-057: the warning decpattern) and not under a Quick
 * destination (it wraps there modulo 65536: quickwrap).  0 for a tree
 * that is not classed.
 */
int exprtyping_decimal(const struct exprtyping_node *n, unsigned want);

/**
 * @brief The Case n of a Byte, Word or Long Select (casew 8, 16, 32) is a
 *        lone whole literal written in decimal beyond the Long range (also
 *        under minus signs) that is compared by its written value (Fixed
 *        (#1327); spec compiler/expression-types, "A lone decimal whole
 *        constant beyond the Long range compared with a Byte, Word or Long
 *        is compared with its written value"; D-057).
 *
 * That is every such literal of a Byte or Word Select and one beyond
 * 4294967295 or below -2147483648 of a Long Select (a Long Select takes one
 * from 2147483648 to 4294967295 as the Long of its bit pattern).  Its
 * written value in *v; exprtyping_classify classes it 48.16, so the Case
 * matches no value of the Select.  0 for every other node.
 */
int exprtyping_bigcase(const struct exprtyping_node *n, int64_t *v);

/**
 * @brief The constant subtree n is a whole constant written in decimal
 *        (the warning decpattern; spec compiler/warnings, "A decimal
 *        constant compared as a bit pattern warns"; the user's decisions
 *        of 2026-12-10, round first-release, Q18 of decimal-constant-intent,
 *        "decpattern (Recommended)").
 *
 * A decimal whole literal or a #constant whose definition has no $ or %
 * number nor pattern #constant (pattern 0; a #constant of a resident is a
 * pattern), also under minus signs, its written value; a calculation of
 * such constants (+ - * / Mod, exprtyping_decimal), its exact value.  The
 * value in *v; 0 for every other node (a literal with a point: the caller
 * reads its written value, p5pointlit).
 */
int exprtyping_decwhole(const struct exprtyping_node *n, int64_t *v);

/**
 * @brief The constant subtree n is a decimal calculation with a point: its
 *        leaves are literals with a point or decimal whole literals and
 *        #constants (no $ or % number, no pattern #constant, no Pi), at
 *        least one with a point, its operators + - * / Mod and minus signs.
 *
 * The caller decides by its exact value reduced (36863.5+0.5 is 36864/1,
 * a whole number as 36864.0 and 36864): the warnings decpattern and
 * decwrap (the user's decision of 2026-12-10, round first-release, the
 * last follow-up of "#1321/#1325 after the measurement").
 */
int exprtyping_decpoint(const struct exprtyping_node *n);

/** @brief The constant subtree n is folded by its classes: it is classed
 *         (exprtyping_classify); else (a tree the classes refuse) only a
 *         literal and its minus signs have a value, exactly. */
int exprtyping_foldcls(const struct exprtyping_node *n);

/** @brief n, under its minus signs, is a constant the classes take as a
 *         Float beside a whole operand: Pi, or a constant with a point
 *         that is not exact in 16.16 inside the Quick range (65535.0,
 *         1.3).  A constant evaluation refuses it as the right operand of
 *         a bit operator or a shift with "Illegal Constant Expression"
 *         (#1355). */
int exprtyping_floatconst(const struct exprtyping_node *n);

#ifdef __cplusplus
}
#endif

#endif
