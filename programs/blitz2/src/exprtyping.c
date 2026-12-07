/*
 * exprtyping.c - the typing pass (exprtyping.h; OpenSpec changes
 * expr-tree-5-operand-typing and type-system-rework).  No asm counterpart:
 * the original typed an expression while it read it (the type so far,
 * blitz2.s:8983 eval5); this pass types the finished tree.
 *
 * Its parts: the fold by the classes (cls_val: the value of a constant
 * subtree as its variable form computes it), the constants (const_*: a
 * constant subtree read by its class), the fractional world (frac_*: an
 * operation of Quick class in 48.16 or 16.16, a comparison of the
 * fractional world), the operand typing of everything else (typed: every
 * operation in its class's code, the whole-width rule wb_*, the whole
 * shifts), the root (exprtyping_type) and the classes themselves
 * (exprtyping_classify).
 */
#include "exprtyping.h"

#include <stddef.h>
#include <string.h>

#include "exprarith.h"
#include "stackcheck.h"

/* ------------------------------------------------------------ rationals */

/* rq_floor, cv_wrap and cv_q are not inlined: gcc would copy their 64-bit
   arithmetic, a long sequence on the 68000, into every caller */

/* an exact value num/den (den > 0, lowest terms); ok 0: beyond int64 */
struct rq {
    int64_t n, d;
    int ok;
};

static int64_t gcd64(int64_t a, int64_t b)
{
    if (a < 0)
        a = -a;
    while (b) {
        int64_t t = a % b;

        a = b;
        b = t;
    }
    return a ? a : 1;
}

static struct rq rq_make(int64_t n, int64_t d, int ok)
{
    struct rq r;
    int64_t g;

    r.ok = ok && d != 0 && n != INT64_MIN && d != INT64_MIN;
    if (!r.ok) {
        r.n = 0;
        r.d = 1;
        return r;
    }
    if (d < 0) {
        n = -n;
        d = -d;
    }
    g = gcd64(n, d);
    r.n = n / g;
    r.d = d / g;
    return r;
}

static struct rq rq_int(int64_t v)
{
    return rq_make(v, 1, 1);
}

static struct rq rq_op(struct rq a, struct rq b, char op)
{
    int64_t x, y, n, d;
    int ok = a.ok && b.ok;

    if (!ok)
        return rq_make(0, 1, 0);
    switch (op) {
    case '+':
    case '-':
        if (exprarith_mulovf(a.n, b.d, &x) || exprarith_mulovf(b.n, a.d, &y) || exprarith_mulovf(a.d, b.d, &d))
            return rq_make(0, 1, 0);
        if (op == '+' ? __builtin_add_overflow(x, y, &n) : __builtin_sub_overflow(x, y, &n))
            return rq_make(0, 1, 0);
        return rq_make(n, d, 1);
    case '*':
        if (exprarith_mulovf(a.n, b.n, &n) || exprarith_mulovf(a.d, b.d, &d))
            return rq_make(0, 1, 0);
        return rq_make(n, d, 1);
    default:                    /* '/', b not 0 */
        if (exprarith_mulovf(a.n, b.d, &n) || exprarith_mulovf(a.d, b.n, &d))
            return rq_make(0, 1, 0);
        return rq_make(n, d, 1);
    }
}

/* a wanted Byte, Word or Long */
static int is_wholewant(unsigned want)
{
    return want == ET_BYTE || want == ET_WORD || want == ET_LONG;
}

static int rq_isint(struct rq a)
{
    return a.ok && a.d == 1;
}

static __attribute__((noinline)) int64_t rq_floor(struct rq a)
{
    int64_t q = a.n / a.d;

    if (a.n % a.d && a.n < 0)
        q--;
    return q;
}

static int64_t rq_ceil(struct rq a)
{
    int64_t q = a.n / a.d;

    if (a.n % a.d && a.n > 0)
        q++;
    return q;
}

/* the value fits a constant of type t (a Quick's whole range -32768..32767) */
static int rq_fits(struct rq a, unsigned t)
{
    int64_t lo, hi;

    if (!a.ok)
        return t == ET_FLOAT;
    switch (t) {
    case ET_BYTE: lo = -128; hi = 127; break;
    case ET_WORD:
    case ET_QUICK: lo = -32768; hi = 32767; break;
    case ET_LONG: lo = INT32_MIN; hi = INT32_MAX; break;
    default: return 1;
    }
    return rq_floor(a) >= lo && rq_ceil(a) <= hi;
}

/* ------------------------------------------------------------ the tree */

static int is_arith(unsigned op)
{
    return op == ETO_ADD || op == ETO_SUB || op == ETO_MUL || op == ETO_DIV || op == ETO_MOD;
}

static int is_shift(unsigned op)
{
    return op == ETO_LSL || op == ETO_ASL || op == ETO_LSR || op == ETO_ASR;
}

/* the logic and bit operators (whole parts) */
static int is_bit(unsigned op)
{
    return op == ETO_AND || op == ETO_OR || op == ETO_EOR || op == ETO_AMP || op == ETO_BAR
           || (op >= ETO_BITTST && op <= ETO_BITCHG);
}

static int is_cmp(const struct exprtyping_node *n)
{
    return n->kind == ETN_BIN && exprtype_iscompare(n->op);
}

/* Fixed (#1267): it recurses on the right operands only, the left ones
   (a chain of one precedence, whose length only the line bounds; the
   compiler calls it for every new operator of a chain) are its loop */
int exprtyping_isconst(const struct exprtyping_node *top)
{
    struct exprtyping_node *n = (struct exprtyping_node *)top;
    int v;

    stackcheck();
    /* down while the answer is the left operand's, up with it (kept in
       each node: the compiler asks for every new operator of a chain,
       the typing for every node) */
    for (;;) {
        if (n->isc) {
            v = n->isc - 1;
            break;
        }
        if (n->kind == ETN_NEG || (n->kind == ETN_BIN && n->op != ETO_POW && exprtyping_isconst(n->r))) {
            n->l->up = n;
            n = n->l;
            continue;
        }
        v = n->kind == ETN_CONST;
        n->isc = (unsigned char)(v + 1);
        break;
    }
    while (n != top) {
        n = n->up;
        n->isc = (unsigned char)(v + 1);
    }
    return v;
}

#define isconst exprtyping_isconst

/* The walks below recurse on the right operands only; the left ones (a
   chain of one precedence, whose length only the line bounds) are their
   loop */
static int has_quick(const struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        switch (n->kind) {
        case ETN_VAR: return n->type == ET_QUICK;
        case ETN_CONST: return 0;
        case ETN_BIN:
            if (has_quick(n->r))
                return 1;
            break;
        default: break;
        }
    }
}

/* a node of Quick class in the subtree (exprtyping_classify): with the
   classes a comparison with such an operand and no Float is the exact one
   of the fractional world (task 3.3: also where only a constant with a
   point is a Quick, l/3.0>3.2) */
static int has_qcls(const struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        if (n->cls == ET_QUICK)
            return 1;
        switch (n->kind) {
        case ETN_BIN:
            if (has_qcls(n->r))
                return 1;
            break;
        case ETN_NEG:
        case ETN_NOT: break;
        default: return 0;
        }
    }
}

/* a constant written with a point somewhere in the subtree */
static int has_point(const struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        switch (n->kind) {
        case ETN_VAR: return 0;
        case ETN_CONST: return n->point;
        case ETN_BIN:
            if (has_point(n->r))
                return 1;
            break;
        default: break;
        }
    }
}

/* a constant subtree with a shift of a constant with a point: not folded,
   the shifted constant is a Quick ("Wie eine Quick-Variable", the answer
   of expr-tree-5 on bit operators and shifts with fractions) */
static int shifts_point(const struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        switch (n->kind) {
        case ETN_BIN:
            if ((is_shift(n->op) && has_point(n->l)) || shifts_point(n->r))
                return 1;
            break;
        case ETN_NEG:
        case ETN_NOT: break;
        default: return 0;
        }
    }
}

static int folded(const struct exprtyping_node *n)
{
    return isconst(n) && !shifts_point(n);
}

/* a constant with a point in an operand of a bit operator, shift or NOT,
   not looking into a comparison: its result is a whole boolean, its
   operands are no operands of the bit operator.  Fixed (#1243): the search
   went into comparisons and refused rf.f=vw AND (vq>0.5) */
static int has_point_operand(const struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        if (is_cmp(n))
            return 0;
        switch (n->kind) {
        case ETN_VAR: return 0;
        case ETN_CONST: return n->point;
        case ETN_BIN:
            if (has_point_operand(n->r))
                return 1;
            break;
        default: break;
        }
    }
}

/* under a wanted Float a constant with a point as an operand of a bit
   operator or NOT, or as the shifted operand, is refused (task 4.1, the
   decision of 2026-11-28 "a shifted constant with a point under a Float
   destination"); a shift count is whole by its value (the decision of
   2026-11-29, Q-B: a constant count, a variable count with a point stays
   refused).  n is a bit operator, shift or NOT the wanted Float reaches */
static int float_point(const struct exprtyping_node *n)
{
    if (n->kind == ETN_NOT)
        return has_point_operand(n->l);
    return has_point_operand(n->l)
           || (has_point_operand(n->r) && (!is_shift(n->op) || !isconst(n->r)));
}

/* ------------------------------------- the fold by the classes (TSR) */

/* The value of a constant subtree by the classes of exprtyping_classify
   (type-system-rework task 3.4; spec delta compiler/expression-types, "A
   constant expression gives the value of its variable form"): every node
   computed in its class as the variable form computes it, the same rule
   table as the matrix model's EM_RULES_TSR (tools/lib/exprmatrix/model.c,
   tsr_eval): a whole number in its width (int32 wrap; / towards zero, Mod
   the floor Mod), 48.16 as int64 (exprarith_q48_down: a product or
   quotient cut down to 1/65536, Q1), a Float exactly from its operands'
   values (the FFP value of a literal; rounded to FFP where the code takes
   it, as the fold before), a comparison on the full values a Word -1 or 0,
   the bit operators on the whole parts, the shifts as the 68000 shifts
   (#1233): the count modulo 64, a whole left operand as a Long (Fixed
   (#1244)), a Quick's LSR on its 16.16 bits, the shift exception
   (ETX_SHIFTFRAC) with 16 fraction bits.  A / or Mod by 0 gives
   0 (a constant divisor 0 is the compile error "Division by Zero"). */
struct cv {
    unsigned char k;            /* ET_BYTE, ET_WORD, ET_LONG (whole), ET_QUICK (48.16), ET_FLOAT */
    int64_t v;                  /* whole: the value in its width; ET_QUICK: value * 65536 */
    struct rq f;                /* ET_FLOAT: the value */
};

static int cv_iswhole(unsigned k)
{
    return k >= ET_BYTE && k <= ET_LONG;
}

static __attribute__((noinline)) int64_t cv_wrap(int64_t v, unsigned k)
{
    return k == ET_BYTE ? (int8_t)(uint8_t)(uint64_t)v
                        : k == ET_WORD ? (int16_t)(uint16_t)(uint64_t)v : (int32_t)(uint32_t)(uint64_t)v;
}

/* the whole part, rounded down */
static int64_t cv_whole(const struct cv *a)
{
    if (cv_iswhole(a->k))
        return a->v;
    if (a->k == ET_QUICK)
        return (a->v - (a->v & 0xffff)) / 65536;      /* floor */
    return a->f.ok ? rq_floor(a->f) : 0;
}

/* the value as 48.16 (value * 65536) */
static __attribute__((noinline)) int64_t cv_q(const struct cv *a)
{
    return cv_iswhole(a->k) ? a->v * 65536 : a->v;
}

/* the value as a rational */
static struct rq cv_rq(const struct cv *a)
{
    if (cv_iswhole(a->k))
        return rq_int(a->v);
    if (a->k == ET_QUICK)
        return rq_make(a->v, 65536, 1);
    return a->f;
}

static struct cv cls_val(const struct exprtyping_node *n);

/* exprtyping_constvalue_dec: the walk takes a Float-class literal with a
   point by its decimal value (cv_dec); cv_decbad: a node of Float class
   had no exact value then; cv_cmpbad: a comparison of a Float had no
   exact difference (its value not known) */
static unsigned char cv_dec, cv_decbad, cv_cmpbad;

/* the shift n of the values a and b of its operands */
static struct cv cls_shift(const struct exprtyping_node *n, struct cv *o, struct cv a, const struct cv *bp)
{
    unsigned cnt = (unsigned)(cv_whole(bp) & 63), op = n->op;

    if (a.k == ET_QUICK) {
        /* a Quick: LSL, ASL, ASR in 48.16, LSR on the 16.16 bits (Q15) */
        if (op == ETO_LSR)
            o->v = (int32_t)(cnt >= 32 ? 0u : (uint32_t)(uint64_t)a.v >> cnt);
        else if (op == ETO_ASR)
            o->v = a.v >> cnt;
        else
            o->v = (int64_t)((uint64_t)a.v << cnt);
    } else if (n->exc & ETX_SHIFTFRAC) {
        /* the shift exception: the value with 16 fraction bits, on the
           16.16 bits inside the Quick range, in 48.16 beyond it (N1) */
        int64_t raw = a.v * 65536;

        if (a.v >= -32768 && a.v <= 32767) {
            if (op == ETO_LSR)
                o->v = (int32_t)(cnt >= 32 ? 0u : (uint32_t)raw >> cnt);
            else
                o->v = (int32_t)raw >> (cnt > 31 ? 31 : cnt);
        } else if (op == ETO_LSR)
            o->v = (int64_t)((uint64_t)raw >> cnt);
        else
            o->v = raw >> cnt;
    } else if (op == ETO_LSL || op == ETO_ASL)
        o->v = (int32_t)(cnt >= 32 ? 0u : (uint32_t)a.v << cnt);      /* as a Long (Q12 A) */
    else if (op == ETO_LSR)
        /* the left operand as a Long (shpoke; Fixed (#1244)) */
        o->v = (int32_t)(cnt >= 32 ? 0u : (uint32_t)a.v >> cnt);
    else
        o->v = a.v >> cnt;
    if (cv_iswhole(o->k))
        o->v = cv_wrap(o->v, o->k);
    return *o;
}

static int cv_cmp(unsigned op, int c)
{
    switch (op) {
    case ETO_EQ: return c == 0;
    case ETO_NE: return c != 0;
    case ETO_LT: return c < 0;
    case ETO_LE: return c <= 0;
    case ETO_GT: return c > 0;
    default: return c >= 0;
    }
}

/* the node n of the values a and b of its operands (a minus sign, NOT:
   a; a binary operator: a and b; a leaf: neither) */
static __attribute__((noinline)) struct cv cv_node(const struct exprtyping_node *n, const struct cv *ap,
                                                    const struct cv *bp)
{
    struct cv o, a = *ap, b = *bp;
    unsigned op = n->op, f = 0;

    stackcheck();                   /* its frame and the arithmetic below it */
    memset(&o, 0, sizeof o);
    o.k = n->cls;
    o.f = rq_int(0);
    switch (n->kind) {
    case ETN_CONST:
        if (cv_iswhole(o.k))
            o.v = (int32_t)(uint32_t)(uint64_t)(n->den > 1 ? n->num / n->den : n->num);
        else if (o.k == ET_QUICK)
            /* the written value cut down to 1/65536 (#1250; without q the
               value num/den cut down) */
            o.v = n->qset ? n->q : rq_floor(rq_op(rq_make(n->num, n->den, 1), rq_int(65536), '*'));
        else if (cv_dec && n->point && !n->flt)
            /* its written decimal value (D2f; without one: none) */
            o.f = rq_make(n->dnum, n->dden, n->dset);
        else
            o.f = rq_make(n->num, n->den, 1);
        if (!o.f.ok)
            cv_decbad = 1;
        return o;
    case ETN_NEG:
        /* a run of an even number of minus signs: the operand's value in
           the node's class (each sign negates in it) */
        if (cv_iswhole(o.k))
            o.v = cv_wrap(n->even ? a.v : -a.v, o.k);
        else if (o.k == ET_QUICK)
            o.v = n->even ? cv_q(&a) : (int64_t)((uint64_t)0 - (uint64_t)cv_q(&a));
        else
            o.f = n->even ? cv_rq(&a) : rq_op(rq_int(0), cv_rq(&a), '-');
        return o;
    case ETN_NOT:
        o.v = cv_wrap(~cv_whole(&a), o.k);
        return o;
    case ETN_BIN: break;
    default: return o;          /* no constant */
    }
    if (is_shift(op))
        return cls_shift(n, &o, a, &b);
    if (exprtype_iscompare(op)) {
        /* comparisons on the full value (round 3) */
        int c;

        if (a.k == ET_FLOAT || b.k == ET_FLOAT) {
            struct rq d = rq_op(cv_rq(&a), cv_rq(&b), '-');

            if (!d.ok)
                cv_cmpbad = 1;      /* not known (not "equal") */
            c = d.n > 0 ? 1 : d.n < 0 ? -1 : 0;
        } else {
            int64_t x = cv_q(&a), y = cv_q(&b);

            c = (x > y) - (x < y);
        }
        o.v = cv_cmp(op, c) ? -1 : 0;
        return o;
    }
    if (is_bit(op)) {
        uint32_t x = (uint32_t)cv_whole(&a), y = (uint32_t)cv_whole(&b), bit = (uint32_t)1 << (y & 31);

        switch (op) {
        case ETO_AND:
        case ETO_AMP: x &= y; break;
        case ETO_OR:
        case ETO_BAR: x |= y; break;
        case ETO_EOR: x ^= y; break;
        case ETO_BITTST: x = (x & bit) ? 0xffffffffu : 0; break;
        case ETO_BITSET: x |= bit; break;
        case ETO_BITCLR: x &= ~bit; break;
        default: x ^= bit; break;
        }
        o.v = cv_wrap((int32_t)x, o.k);
        return o;
    }
    if (o.k == ET_FLOAT) {
        struct rq x = cv_rq(&a), y = cv_rq(&b);

        switch (op) {
        case ETO_ADD: o.f = rq_op(x, y, '+'); break;
        case ETO_SUB: o.f = rq_op(x, y, '-'); break;
        case ETO_MUL: o.f = rq_op(x, y, '*'); break;
        case ETO_DIV: o.f = y.ok && y.n ? rq_op(x, y, '/') : rq_int(0); break;
        default:
            /* the floor Mod (Q2) */
            o.f = y.ok && y.n ? rq_op(x, rq_op(y, rq_int(rq_floor(rq_op(x, y, '/'))), '*'), '-') : rq_int(0);
            break;
        }
        if (!o.f.ok || ((op == ETO_DIV || op == ETO_MOD) && !y.n))
            cv_decbad = 1;
        return o;
    }
    if (o.k == ET_QUICK) {
        int64_t y = cv_q(&b);

        o.v = (op == ETO_DIV || op == ETO_MOD) && !y ? 0 : exprarith_q48_down(op, cv_q(&a), y, &f);
        return o;
    }
    {
        int64_t x = a.v, y = b.v, r;

        switch (op) {
        case ETO_ADD: r = x + y; break;
        case ETO_SUB: r = x - y; break;
        case ETO_MUL: r = (int64_t)((uint64_t)x * (uint64_t)y); break;
        case ETO_DIV: r = y ? x / y : 0; break;    /* towards zero (round 1) */
        default:
            /* the floor Mod (Q2) */
            r = y ? x % y : 0;
            if (r && (r < 0) != (y < 0))
                r += y;
            break;
        }
        o.v = cv_wrap(r, o.k);
    }
    return o;
}

/* the walk: down the left operands, up with each node's value from the
   one below it (its right operand by recursion) */
static struct cv cls_val(const struct exprtyping_node *top)
{
    struct exprtyping_node *n = (struct exprtyping_node *)top;
    struct cv a, b;

    stackcheck();
    while (n->kind == ETN_NEG || n->kind == ETN_NOT || n->kind == ETN_BIN) {
        n->l->up = n;
        n = n->l;
    }
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    a = cv_node(n, &a, &b);
    while (n != top) {
        n = n->up;
        if (n->kind == ETN_BIN)
            b = cls_val(n->r);
        a = cv_node(n, &a, &b);
    }
    return a;
}

int exprtyping_foldcls(const struct exprtyping_node *n)
{
    return n->cls != 0;
}

/* the value of a classed constant subtree as a rational */
static struct rq cls_rq(const struct exprtyping_node *n)
{
    struct cv a = cls_val(n);

    return cv_rq(&a);
}

/* a single literal with its minus signs (its reading is the constants'
   reading, not a fold) */
static int is_literal(const struct exprtyping_node *n)
{
    while (n->kind == ETN_NEG)
        n = n->l;
    return n->kind == ETN_CONST;
}

/* the type a classed constant subtree at the root is taken in (t: the
   one const_type gives it): t where it holds the value of the
   subtree's class and its conversion to the destination is the class's
   (a whole number of a whole class that fits t, a Quick of a 48.16 value
   in the Quick range, a Float of a Float), else the destination want
   (the value converted at compile time), without one the type the value
   is taken in without a destination (its whole type; a 48.16 value a
   Quick when it fits one, else a Long when it is whole and fits one, else
   a Float; a Float) */
static unsigned fold_type(const struct exprtyping_node *n, unsigned want, unsigned t)
{
    struct cv a = cls_val(n);
    struct rq v = cv_rq(&a);

    /* t holds a whole value exactly (its conversions keep a whole value as
       the class's do), or the value of its own class */
    if (v.ok && rq_isint(v)
        && ((cv_iswhole(t) && rq_fits(v, t)) || (t == ET_QUICK && rq_fits(v, ET_QUICK))
            || (t == ET_FLOAT && v.n > -0x1000000 && v.n < 0x1000000)))
        return t;
    if (cv_iswhole(a.k))
        return want ? want : a.k;
    if (a.k == ET_QUICK) {
        int quick = a.v >= INT32_MIN && a.v <= INT32_MAX;

        if (t == ET_QUICK && quick)
            return t;
        if (want)
            return want;
        return quick ? ET_QUICK : !(a.v & 0xffff) && (a.v >> 16) >= INT32_MIN && (a.v >> 16) <= INT32_MAX ? ET_LONG
                                                                                                          : ET_FLOAT;
    }
    return t == ET_FLOAT ? t : want ? want : ET_FLOAT;
}

/* the value of a constant subtree: a classed tree (exprtyping_classify)
   folds by its classes (cls_val); a tree without classes (one the classes
   refuse) only a literal and its minus signs, exactly (blitz2 reads a Case
   value so before it classes the expression) */
static struct rq const_value(const struct exprtyping_node *n)
{
    int neg = 0;
    struct rq a;

    /* the minus signs above it: each odd run negates once */
    while (!exprtyping_foldcls(n) && n->kind == ETN_NEG) {
        neg ^= !n->even;
        n = n->l;
    }
    if (exprtyping_foldcls(n))
        a = cls_rq(n);
    else if (n->kind == ETN_CONST)
        a = rq_make(n->num, n->den, 1);
    else
        return rq_make(0, 1, 0);
    return neg ? rq_op(rq_int(0), a, '-') : a;
}

int exprtyping_constvalue(const struct exprtyping_node *n, int64_t *num, int64_t *den)
{
    struct rq a;

    cv_cmpbad = 0;
    a = const_value(n);

    *num = a.n;
    *den = a.d;
    return !a.ok || cv_cmpbad;
}

int exprtyping_constvalue_dec(const struct exprtyping_node *n, int64_t *num, int64_t *den)
{
    int big;

    cv_dec = 1;
    cv_decbad = 0;
    big = exprtyping_constvalue(n, num, den);
    cv_dec = 0;
    return big || cv_decbad;
}

int exprtyping_divzero(const struct exprtyping_node *n)
{
    struct cv b;
    struct rq y;
    int z;

    if (n->kind != ETN_BIN || (n->op != ETO_DIV && n->op != ETO_MOD) || !n->cls)
        return 0;
    cv_dec = 1;
    cv_decbad = 0;
    cv_cmpbad = 0;
    b = cls_val(n->r);
    /* the divisor as cv_node's division takes it */
    if (n->cls == ET_FLOAT) {
        y = cv_rq(&b);
        z = y.ok ? !y.n : -1;
    } else
        z = n->cls == ET_QUICK ? !cv_q(&b) : !b.v;
    cv_dec = 0;
    return cv_decbad || cv_cmpbad ? -1 : z;
}

/* ------------------------------------------------------------ the pass */

struct ctx {
    int dry;                    /* typing a subtree only for its type: nothing written */
    int refused;
    int fmtfloat;               /* the Float typed under is a comparison's, no wanted type */
    int bittaker;               /* the operand typed is taken by a bit operator, shift or NOT */
    const struct exprtyping_node *top;  /* the root (a constant at the top, a shift at the top) */
    unsigned wrap;              /* the next node typed is reached from a destination that wraps at
                                   wrap bits (8, 16, 32) through operators that keep the low bits
                                   only (wb_modular); 0 none.  typed() takes it at its entry */
};

static unsigned tmax(unsigned a, unsigned b)
{
    return a > b ? a : b;
}

static void mark(struct ctx *c, struct exprtyping_node *n, unsigned t, unsigned fmt)
{
    if (c->dry)
        return;
    n->typed = 1;
    n->t = (unsigned char)t;
    n->own = (unsigned char)t;
    n->fmt = (unsigned char)fmt;
}

static void record(struct ctx *c, struct exprtyping_node *n, unsigned path, unsigned lfrom, unsigned las,
                   unsigned lwide, unsigned rfrom, unsigned ras, unsigned rwide, unsigned result)
{
    if (c->dry)
        return;
    n->o.path = (unsigned char)path;
    n->o.lfrom = (unsigned char)lfrom;
    n->o.las = (unsigned char)las;
    n->o.lwide = (unsigned char)lwide;
    n->o.rfrom = (unsigned char)rfrom;
    n->o.ras = (unsigned char)ras;
    n->o.rwide = (unsigned char)rwide;
    n->o.result = (unsigned char)result;
    n->o.fast = 0;
}

static unsigned refuse(struct ctx *c)
{
    c->refused = 1;
    return 0;
}

/* --------------------------------------------------- the constants */

/* the type today's constant fetch (consttype2) gives a whole constant of
   value a under the type t: its smallest type (no type or a Byte), at
   least a Word, a Long, a Quick in the Quick range (else a Long), a Float */
static unsigned const_fetch(struct rq a, unsigned t)
{
    if (!a.ok)
        return ET_FLOAT;
    switch (t) {
    case ET_NONE:
    case ET_BYTE: return a.n >= -128 && a.n <= 127 ? ET_BYTE : a.n >= -32768 && a.n <= 32767 ? ET_WORD : ET_LONG;
    case ET_WORD: return a.n >= -32768 && a.n <= 32767 ? ET_WORD : ET_LONG;
    case ET_LONG: return ET_LONG;
    case ET_QUICK: return a.n > 32767 || a.n < -32768 ? ET_LONG : ET_QUICK;
    default: return ET_FLOAT;
    }
}

enum { BIT_NONE, BIT_OPERAND, BIT_COUNT, BIT_SHIFTED };

/* the type of the constant subtree n, folded by its classes (const_value),
   beside an operand of type beside (0: none) under the wanted type want;
   role: BIT_* (an operand of AND, OR, EOR or NOT, a shift count, the
   shifted operand).  A constant subtree of Quick or Float class is that
   type (task 3.3, #1231; spec "A constant with a point is read by its
   operands": 3/2.0 the Quick 1.5), its value the exact one of its folded
   operands (read as a Quick: p5encode cuts it down); a Quick-class value
   beyond the Quick range is the 48.16 value as its consumer takes it:
   under a whole destination, or whole and without one, the Long rounded
   down (42.5*1000 42500, -5.25 Mod 2-100000 -100000), else the Float.  A
   whole value is a whole constant of its smallest type, only alone at the
   top in the wanted type (the conversion done at compile time; task 3.2).
   A bit operator takes a value with a fraction as its whole part, rounded
   down; a shifted constant with a fraction is a Quick; a shift count is a
   whole number by its value (the user's decision of 2026-11-29, Q-B:
   l ASR (3/1.5) shifts by 2), one with a fraction is refused (the classes
   refuse a literal with a point as count) */
/* every shift in the constant subtree n has a whole count (a count with a
   fraction is refused, Q-B: also inside a folded subtree, 3 LSL (1.5 Mod 3)) */
static int counts_whole(const struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        switch (n->kind) {
        case ETN_NEG: break;
        case ETN_BIN:
            if ((is_shift(n->op) && !rq_isint(const_value(n->r))) || !counts_whole(n->r))
                return 0;
            break;
        default: return 1;
        }
    }
}

static unsigned const_type(struct ctx *c, const struct exprtyping_node *n, unsigned want, unsigned beside,
                           int role)
{
    struct rq a = const_value(n);
    int whole = rq_isint(a);

    if (!counts_whole(n))
        return refuse(c);

    if (role == BIT_NONE && (n->cls == ET_QUICK || n->cls == ET_FLOAT)) {
        if (n->cls == ET_QUICK && a.ok && !rq_fits(a, ET_QUICK))
            return is_wholewant(want) || (!want && whole && rq_fits(a, ET_LONG)) ? ET_LONG : ET_FLOAT;
        return n->cls;
    }
    if (!whole) {
        if (role == BIT_SHIFTED && a.ok)
            return ET_QUICK;
        if (role == BIT_COUNT || !a.ok)
            return refuse(c);
        a = rq_int(rq_floor(a));
        if (!rq_fits(a, ET_LONG))
            return refuse(c);
    }
    if (role == BIT_SHIFTED && !is_literal(n) && n->cls >= ET_BYTE && n->cls <= ET_LONG)
        return n->cls;          /* a shifted operation of whole class: shifted in its class's width */
    return const_fetch(a, !beside && n == c->top ? want : 0);
}

/* ------------------------------------------------- the predicates */

static unsigned typed(struct ctx *c, struct exprtyping_node *n, unsigned want, unsigned beside, int role);
static unsigned frac_operand(struct ctx *c, struct exprtyping_node *n, unsigned want);

static int q48_class(const struct exprtyping_node *n);
static int q_shift(const struct exprtyping_node *n);

/* the subtree holds a Float value (tasks 3.1, 4.6): a node of Float class;
   a comparison compares in Float when an operand is of Float class */
static int is_floaty(const struct exprtyping_node *n)
{
    return is_cmp(n) ? n->l->cls == ET_FLOAT || n->r->cls == ET_FLOAT : n->cls == ET_FLOAT;
}

/* the type of a subtree by the operand typing, nothing written */
static unsigned dry_type(struct ctx *c, struct exprtyping_node *n, unsigned want)
{
    struct ctx d = *c;
    unsigned t;

    d.dry = 1;
    d.refused = 0;
    t = typed(&d, n, want, 0, BIT_NONE);
    return d.refused ? 0 : t;
}

/* -------------------------------------------- the fractional world */

/* an operation of Quick class (exprtyping_classify) that the classes
   compute in 48.16 (task 4.2): + - * / and Mod (in 16.16 where that is
   value-identical, task 4.7) and the unary minus, not a constant subtree */
static int q48_class(const struct exprtyping_node *n)
{
    return n->cls == ET_QUICK && !folded(n) && (n->kind == ETN_NEG || (n->kind == ETN_BIN && is_arith(n->op)));
}

/* a shift of Quick class (task 4.4): a Quick left operand, or the shift
   exception (E) of a whole one; typed by frac_shift */
static int q_shift(const struct exprtyping_node *n)
{
    return n->cls == ET_QUICK && n->kind == ETN_BIN && is_shift(n->op) && !folded(n);
}

/* the format of a fractional value (ETF_*) as the bits of the model's
   formats: 0 whole, 16 (16.16), 32 (48.16; a Float side 32 too) */
enum { FW_WHOLE = 0, FW_16 = 16, FW_48 = 32 };

static unsigned frac_value(struct ctx *c, struct exprtyping_node *n, unsigned want, int force, unsigned *from);

/* a bit operator, shift, NOT or ^ with a Quick inside: by the operand
   typing (its operands typed by their own), its result in the fractional
   format of its type */
static unsigned wb_width(unsigned t);

static unsigned frac_other(struct ctx *c, struct exprtyping_node *n, unsigned want)
{
    unsigned t;

    stackcheck();
    if (n == c->top)
        c->wrap = wb_width(want);   /* the whole destination wraps at the top */
    t = typed(c, n, want, 0, BIT_NONE);

    return t == ET_QUICK ? FW_16 : t == ET_FLOAT ? FW_48 : FW_WHOLE;
}

/* an operand of a fractional operation (task 4.2): a node of Quick class
   in the fractional world in its format (from ET_QUICK), a whole one as the
   whole number its class is, typed without a destination (from its type;
   ETY_CONST a constant) */
static unsigned frac_side(struct ctx *c, struct exprtyping_node *n, unsigned want, int force, unsigned *from)
{
    stackcheck();
    if (folded(n)) {
        *from = ETY_CONST;
        return FW_WHOLE;
    }
    if (n->cls == ET_QUICK) {
        *from = ET_QUICK;
        return frac_value(c, n, want, force, from);
    }
    *from = typed(c, n, 0, 0, BIT_NONE);   /* no destination reaches it */
    return FW_WHOLE;
}

/* a whole type a shift count is taken in: a Quick rounded down (quicktoword),
   a fractional value as frac_operand gives it; an address a Long */
static unsigned shift_count(unsigned t)
{
    return t == ET_QUICK ? ET_WORD : t >= ET_BYTE && t <= ET_LONG ? t : ET_LONG;
}

/* A shift of Quick class under the classes (task 4.4 of type-system-rework;
   spec delta compiler/expression-types, "A shift keeps the type of its left
   operand", "A shift at the top under a Quick destination", "A left shift
   at the top under a Quick destination wraps"): a Quick left operand's LSR
   on its 16.16 bits (the low 32 bits of a 48.16 one), its ASR on the 16.16
   bits when it is held in them (exact) and in 48.16 when it is a 48.16
   pair, its LSL and ASL in 48.16; the shift exception (E) of a whole left
   operand with 16 fraction bits: of a Byte or Word class on the 16.16 bits
   (in the Quick range), of a Long class in 48.16 (on the 16.16 bits inside
   the Quick range, in 48.16 beyond it: the code decides at run time).  A
   left shift of a Quick at the top under a Quick destination (J) or under
   a Byte or Word one is the 16.16 shift: only the low 32 bits of the
   48.16 value reach the result.  The 16.16 shifts are the build's code
   (ETY_PLAIN in Quick, the count converted to a Quick and rounded down by
   the handler); the 48.16 ones the pass's (ETY_SHIFT).  The count is
   whole: a Quick rounded down, a 48.16 value as frac_operand takes it under
   a shift (its whole part). */
/* the part of frac_shift after its left operand of Quick class (lt
   ET_QUICK, lf its from) or of whole class (lt its type, lf the same), fl
   its format */
static unsigned frac_shift_post(struct ctx *c, struct exprtyping_node *n, unsigned want, unsigned lt, unsigned lf,
                                unsigned fl)
{
    unsigned op = n->op, rt;
    int lc = isconst(n->l), rc = isconst(n->r), wide;

    if (c->refused)
        return FW_WHOLE;
    c->bittaker = 1;
    c->wrap = 0;
    rt = typed(c, n->r, want, rc ? lt : 0, rc ? BIT_COUNT : BIT_NONE);
    if (c->refused)
        return FW_WHOLE;
    if (lt == ET_STRING || rt == ET_STRING || rt == ET_FLOAT) {
        refuse(c);
        return FW_WHOLE;
    }
    if (n->l->cls != ET_QUICK)
        wide = n->l->cls == ET_LONG;
    else if (op == ETO_LSR)
        wide = 0;
    else if (op == ETO_ASR)
        wide = fl == FW_48;
    else
        wide = !((want == ET_QUICK && (n->exc & ETX_SHIFTWRAP))
                 || (n == c->top && (want == ET_BYTE || want == ET_WORD)));
    if (!wide) {
        record(c, n, ETY_PLAIN, lc ? ETY_CONST : lf, ET_QUICK, 0, rc ? ETY_CONST : rt, ET_QUICK, 0, ET_QUICK);
        mark(c, n, ET_QUICK, ETF_TYPE);
        return FW_16;
    }
    record(c, n, ETY_SHIFT, lc ? ETY_CONST : lf, n->l->cls == ET_QUICK ? ET_QUICK : ET_LONG, fl == FW_48,
           rc ? ETY_CONST : rt, shift_count(rt), 0, ET_LONG);
    mark(c, n, ET_LONG, ETF_Q48);
    return FW_48;
}

/* a shift n of the fractional world: its left operand by the fractional
   world if it is a Quick, else by the operand typing (the shift
   exception); the format by frac_shift_post */
static unsigned frac_shift(struct ctx *c, struct exprtyping_node *n, unsigned want)
{
    unsigned lt, lf = ET_QUICK, fl = FW_WHOLE;

    if (n->l->cls == ET_QUICK) {
        fl = frac_side(c, n->l, want, 0, &lf);
        lt = ET_QUICK;
    } else {
        /* the shift exception (E): the whole left operand by the operand typing */
        c->bittaker = 1;
        c->wrap = 0;
        lt = typed(c, n->l, want, 0, isconst(n->l) ? BIT_SHIFTED : BIT_NONE);
        lf = lt;
    }
    return frac_shift_post(c, n, want, lt, lf, fl);
}

/* a value of the classed subtree n is not held exactly in 16.16, so a Mod
   of Quick class with n as an operand, and every Mod below it, is computed
   in 48.16 (tasks 3.1, 4.7; design.md "Optimizations that keep the
   value": the 16.16 Mod only where it is value-identical, the floor Mod's
   remainder being smaller than its divisor): a constant beyond the Quick
   range, a Long variable, an operation of whole class whose code gives no
   Byte, Word or Quick (a comparison's Word, a whole Mod or a bit operator
   on a Quick are held), and in an operation of Quick class such an operand
   (a 48.16 operation below takes the Mod to 48.16 by its own format) */
static int q16_wide(struct ctx *c, struct exprtyping_node *n)
{
    unsigned t;

    stackcheck();
    for (;; n = n->l) {
        if (folded(n)) {
            struct rq a = const_value(n);

            return !a.ok || !rq_fits(a, ET_QUICK);
        }
        if (n->kind == ETN_VAR)
            return n->type != ET_BYTE && n->type != ET_WORD && n->type != ET_QUICK;
        if (n->cls != ET_QUICK) {
            t = dry_type(c, n, 0);
            return t != ET_BYTE && t != ET_WORD && t != ET_QUICK;
        }
        if (n->kind == ETN_NEG)
            continue;
        if (n->kind != ETN_BIN)
            return 0;
        if (is_shift(n->op)) {
            if (n->l->cls != ET_QUICK)
                return n->l->cls == ET_LONG;
        } else if (q16_wide(c, n->r))
            return 1;
    }
}

/* n in the fractional world under want; force: every operation 48.16.
   The walk goes down the left operands that frac_side takes to
   frac_value (of Quick class, not a constant) and comes up with each
   node's format from the one below it (frac_post); a node's part before
   its left operand is frac_pre, what its part after needs is kept in
   n->fr meanwhile */
enum { FP_NEG = 1, FP_SHIFT, FP_CMP, FP_ARITH, FP_MOD };

/* the right operand of the node n (frame k, want w, force fo): its
   format, *rf its from (none for a minus sign or a shift) */
static unsigned frac_right(struct ctx *c, struct exprtyping_node *n, unsigned k, unsigned w, int fo, unsigned *rf)
{
    *rf = 0;
    switch (k) {
    case FP_CMP: return frac_side(c, n->r, 0, 0, rf);
    case FP_ARITH: return frac_side(c, n->r, w, 0, rf);
    case FP_MOD: return frac_side(c, n->r, w, fo, rf);
    default: return FW_WHOLE;
    }
}

/* the part of the node n (frame k, want w, force fo) after its operands:
   fl the left one's format, lf its from; fr, rf the right one's
   (frac_right) */
static __attribute__((noinline)) unsigned frac_post(struct ctx *c, struct exprtyping_node *n, unsigned k,
                                                    unsigned w, int fo, unsigned fl, unsigned lf, unsigned fr,
                                                    unsigned rf)
{
    unsigned f;

    switch (k) {
    case FP_NEG:
        f = fl;
        if (n->cls == ET_QUICK) {
            /* a minus sign of Quick class in 48.16 (its operand widened
               first: -q of -32768 is 32768) */
            if (!c->dry)
                n->wide = (unsigned char)(f != FW_48);
            f = FW_48;
        }
        mark(c, n, f ? ET_QUICK : lf, f == FW_48 ? ETF_Q48 : f ? ETF_Q16 : ETF_TYPE);
        return f;
    case FP_SHIFT: return frac_shift_post(c, n, w, ET_QUICK, lf, fl);
    case FP_CMP:
        /* both sides with no wanted type, each in its own format by its
           class (a Quick operation 48.16), compared exactly (task 4.6) */
        record(c, n, ETY_EXACT, isconst(n->l) ? ETY_CONST : lf, lf, fl == FW_48, isconst(n->r) ? ETY_CONST : rf, rf,
               fr == FW_48, ET_WORD);
        mark(c, n, ET_WORD, ETF_TYPE);
        return FW_WHOLE;
    case FP_ARITH:
        /* every + - * / of Quick class in 48.16 (task 4.2), its operands by
           their classes */
        f = FW_48;
        break;
    default:
        f = fo || fl == FW_48 || fr == FW_48 ? FW_48 : FW_16;
        break;
    }
    record(c, n, f == FW_48 ? ETY_Q48 : ETY_Q16, isconst(n->l) ? ETY_CONST : lf, ET_QUICK, f == FW_48,
           isconst(n->r) ? ETY_CONST : rf, ET_QUICK, f == FW_48, f == FW_48 ? ET_LONG : ET_QUICK);
    mark(c, n, f == FW_48 ? ET_LONG : ET_QUICK, f == FW_48 ? ETF_Q48 : ETF_Q16);
    return f;
}

/* TRUE: n done, *f its format; FALSE: its left operand is the walk's next
   node, under *want and *force */
static __attribute__((noinline)) int frac_pre(struct ctx *c, struct exprtyping_node *n, unsigned *want, int *force,
                                                 unsigned *f)
{
    unsigned w = *want, lw = w, k, lf;
    int fo = *force, lfo = fo;

    switch (n->kind) {
    case ETN_VAR:
        mark(c, n, ET_QUICK, ETF_Q16);
        *f = FW_16;
        return 1;
    case ETN_NEG: k = FP_NEG; break;
    case ETN_NOT: *f = frac_other(c, n, w); return 1;
    default:
        if (q_shift(n)) {
            if (n->l->cls != ET_QUICK) {
                *f = frac_shift(c, n, w);
                return 1;
            }
            k = FP_SHIFT;
            lfo = 0;
        } else if (!exprtype_iscompare(n->op) && !is_arith(n->op)) {
            *f = frac_other(c, n, w);
            return 1;
        } else if (exprtype_iscompare(n->op)) {
            k = FP_CMP;
            lw = 0;
            lfo = 0;
        } else if (n->op != ETO_MOD) {
            k = FP_ARITH;
            lfo = 0;
        } else {
            /* Mod of Quick class (tasks 3.1, 4.7): in 48.16, in 16.16 only
               where that is value-identical (both operands held exactly
               in 16.16: the floor Mod's remainder is smaller than the
               divisor); a 48.16 Mod above takes every Mod below it in
               48.16 too (force) */
            if (q16_wide(c, n->l) || q16_wide(c, n->r))
                fo = 1;
            k = FP_MOD;
            lfo = fo;
        }
        break;
    }
    if (folded(n->l) || n->l->cls != ET_QUICK) {
        unsigned fl = frac_side(c, n->l, lw, lfo, &lf), rf, fr = frac_right(c, n, k, w, fo, &rf);

        *f = frac_post(c, n, k, w, fo, fl, lf, fr, rf);
        return 1;
    }
    n->fr[0] = (unsigned char)k;
    n->fr[1] = (unsigned char)w;
    n->fr[2] = (unsigned char)fo;
    *want = lw;
    *force = lfo;
    return 0;
}

/* the fractional world's value format of the subtree top under want
   (force: a 48.16 operation above): down the left operands (frac_pre),
   up again by the links the way down set (frac_post); *from is ET_QUICK
   (the left operand's type of a Quick chain) */
static unsigned frac_value(struct ctx *c, struct exprtyping_node *top, unsigned want, int force, unsigned *from)
{
    struct exprtyping_node *n = top;
    unsigned f;

    stackcheck();
    *from = ET_QUICK;
    while (!frac_pre(c, n, &want, &force, &f)) {
        n->l->up = n;
        n = n->l;
    }
    while (n != top) {
        unsigned k, w, fr, rf;
        int fo;

        n = n->up;
        k = n->fr[0];
        w = n->fr[1];
        fo = n->fr[2];
        fr = frac_right(c, n, k, w, fo, &rf);
        f = frac_post(c, n, k, w, fo, f, ET_QUICK, fr, rf);
    }
    return f;
}

/* a fractional subtree inside an operation of the operand typing (a bit
   operator, a shift, NOT, an expression with a Float) or a comparison of
   the fractional world: computed by the fractional world under want, then
   taken by the operation: a 16.16 value as the Quick it is; a 48.16 value
   by a bit operator, shift or NOT as its whole part, a Long (rounded down,
   task 4.4), anywhere else straight as a Float; a comparison as its Word */
static unsigned frac_operand(struct ctx *c, struct exprtyping_node *n, unsigned want)
{
    unsigned from, f, t;
    int bit = c->bittaker;

    stackcheck();
    f = frac_value(c, n, want, 0, &from);
    if (is_cmp(n))
        return ET_WORD;
    t = f != FW_48 ? ET_QUICK : bit ? ET_LONG : ET_FLOAT;
    if (!c->dry) {
        n->t = (unsigned char)t;
        n->fmt = f == FW_48 ? ETF_Q48 : ETF_Q16;
    }
    return t;
}

/* ---------------------------------------------- the operand typing */

/* the type today's handler of op gives for operands of type t */
static unsigned handler_result(unsigned op, unsigned t)
{
    switch (op) {
    case ETO_ADD:
    case ETO_MUL: return t == ET_BYTE ? ET_WORD : t == ET_WORD ? ET_LONG : t;
    case ETO_MOD: return t == ET_QUICK ? ET_WORD : t == ET_FLOAT ? ET_LONG : t;
    case ETO_POW: return ET_FLOAT;
    default:
        if (is_shift(op))
            return t == ET_QUICK ? ET_QUICK : ET_LONG;
        return t;
    }
}

static int wb_modular(unsigned kind, unsigned op);

/* the operands of the binary n (no comparison) whose left operand is a
   constant and whose right one is not: the constant after the other
   operand, which it is typed beside; wrap: ctx.wrap at n (passed on to the
   operands of + - * and the bit operators and to the left one of a left
   shift, the whole-width rule).  The other operands are typed by
   typed_pre and typed_post, the left one first */
static int operands(struct ctx *c, struct exprtyping_node *n, unsigned want, unsigned wrap, unsigned *lt,
                    unsigned *rt)
{
    int shift = is_shift(n->op), bit = is_bit(n->op) && !shift;

    c->bittaker = bit || shift;
    c->wrap = wb_modular(ETN_BIN, n->op) ? wrap : 0;
    *rt = typed(c, n->r, want, 0, BIT_NONE);
    if (c->refused)
        return 1;
    c->bittaker = bit || shift;
    c->wrap = wb_modular(ETN_BIN, n->op) || n->op == ETO_LSL || n->op == ETO_ASL ? wrap : 0;
    *lt = typed(c, n->l, want, shift ? 0 : *rt, shift ? BIT_SHIFTED : bit ? BIT_OPERAND : BIT_NONE);
    return c->refused;
}

static unsigned typed_compare_end(struct ctx *c, struct exprtyping_node *n, unsigned lt, unsigned rt);

static unsigned typed_compare(struct ctx *c, struct exprtyping_node *n)
{
    unsigned lt = 0, rt = 0;

    if (is_floaty(n)) {
        /* the comparison's common format is Float: it reaches both operands
           (a fractional side computed and taken as a Float) */
        struct exprtyping_node *o[2];
        unsigned *t[2];
        int i;

        o[0] = n->l;
        o[1] = n->r;
        t[0] = &lt;
        t[1] = &rt;
        for (i = 0; i < 2 && !c->refused; i++) {
            c->bittaker = 0;
            if (!isconst(o[i]) && has_quick(o[i]) && !is_floaty(o[i]))
                *t[i] = frac_operand(c, o[i], 0);
            else {
                int sf = c->fmtfloat;

                c->fmtfloat = 1;
                *t[i] = typed(c, o[i], ET_FLOAT, isconst(o[i]) ? ET_FLOAT : 0, BIT_NONE);
                c->fmtfloat = sf;
            }
        }
    } else if (isconst(n->l) && !isconst(n->r)) {
        c->bittaker = 0;
        rt = typed(c, n->r, 0, 0, BIT_NONE);
        if (!c->refused) {
            c->bittaker = 0;
            lt = typed(c, n->l, 0, rt, BIT_NONE);
        }
    } else {
        c->bittaker = 0;
        lt = typed(c, n->l, 0, 0, BIT_NONE);
        if (!c->refused) {
            c->bittaker = 0;
            rt = typed(c, n->r, 0, isconst(n->r) ? lt : 0, BIT_NONE);
        }
    }
    return typed_compare_end(c, n, lt, rt);
}

/* the comparison n after its operands, of types lt and rt */
static unsigned typed_compare_end(struct ctx *c, struct exprtyping_node *n, unsigned lt, unsigned rt)
{
    unsigned T;

    if (c->refused)
        return 0;
    if (lt == ET_STRING || rt == ET_STRING)
        return refuse(c);
    if ((lt == ET_LONG && rt == ET_QUICK) || (lt == ET_QUICK && rt == ET_LONG)) {
        record(c, n, ETY_EXACT, isconst(n->l) ? ETY_CONST : lt, lt, 0, isconst(n->r) ? ETY_CONST : rt, rt, 0,
               ET_WORD);
    } else {
        T = tmax(lt, rt);
        if (T > ET_FLOAT)
            return refuse(c);
        record(c, n, ETY_COMPARE, isconst(n->l) ? ETY_CONST : lt, T, 0, isconst(n->r) ? ETY_CONST : rt, T, 0,
               ET_WORD);
    }
    mark(c, n, ET_WORD, ETF_TYPE);
    return ET_WORD;
}

/* ------------------------------------------- the whole-width rule */

/* The whole-number operations of type-system-rework (task 4.1; spec delta
   compiler/expression-types, "A whole-number operation is one step wider
   than its operands", "Optimizations keep the value"; design.md
   "Decisions" 2 and 3): a node of whole class (exprtyping_classify: cls a
   Byte, Word or Long, no exception) gives the value of its class, the
   exact value of + - * and the unary minus up to a Word operand, modulo
   2^32 for a Long.  The type the operand typing chose (today's, the
   wanted one among them) stays where its code gives that value for every
   operand value: under a destination that wraps at n bits through + - *,
   the unary minus, NOT and the bit operators (their low n bits depend on
   the operands' low n bits only, design "Narrow whole code"; a / of two
   Byte or Word operands in its Byte or Word too: DIVS.W keeps the
   dividend on its one overflow, -32768 / -1, whose low 16 bits are the
   quotient's), or where the operands' value range fits the code (a range
   bound: a Word add of values of at most 15 bits, a 16.16 or Float
   operation within its exact range, MULS.W of two Words).  Elsewhere the
   operation is computed in the narrowest whole type whose code holds the
   value: the operands extended (ext) and the Long code, a / of two values
   in the Word range by #1179's inline DIVS.W with the fall-back for
   -32768 / -1 (o.fast).  Mod keeps the type the operand typing gives it
   (task 4.7: every type's code gives the floor Mod, #1197), its operands
   get their exact values. */

/* the signed width of v: the least k with -2^(k-1) <= v < 2^(k-1) */
static unsigned wb_vbits(int64_t v)
{
    unsigned k = 1;

    while (k < 63 && (v < -((int64_t)1 << (k - 1)) || v >= ((int64_t)1 << (k - 1))))
        k++;
    return k;
}

static unsigned wb_need(const struct exprtyping_node *n);

/* the signed width of n's value as an operand: at most 32 (a Long wraps) */
static unsigned wb_bits(const struct exprtyping_node *n)
{
    unsigned b = wb_need(n);

    return b > 32 ? 32 : b;
}

/* the signed width the exact value of n's operation needs (beyond 32: a
   Long that wraps); a value with a fraction as its whole part, the
   classes that are no whole number 32.  Kept in the node (wbn) for the
   typing (the typing of every node asks for its operands'); its left
   operand's by wb_need's walk */
static unsigned wb_need1(const struct exprtyping_node *n)
{
    unsigned l, r;

    if (n->wbn)
        return n->wbn - 1u;
    if (folded(n)) {
        struct rq a = const_value(n);

        return a.ok ? wb_vbits(rq_floor(a)) : 32;
    }
    if (n->cls == ET_QUICK && n->kind != ETN_VAR)
        /* a 16.16 value: its whole part */
        return n->typed && n->fmt != ETF_Q48 && n->t == ET_QUICK ? 16 : 32;
    switch (n->kind) {
    case ETN_VAR:
        if (n->boolv)
            return 1;       /* a comparison's -1 or 0 */
        switch (n->type) {
        case ET_BYTE: return 8;
        case ET_WORD:
        case ET_QUICK: return 16;  /* a Quick as a whole number: rounded down */
        default: return 32;
        }
    case ETN_NEG: return wb_bits(n->l) + 1;
    case ETN_NOT: return wb_bits(n->l);
    case ETN_BIN: break;
    default: return 32;
    }
    if (exprtype_iscompare(n->op) || n->op == ETO_BITTST)
        return 1;           /* -1 or 0 */
    if (n->cls == ET_FLOAT || is_shift(n->op) || n->op == ETO_POW || n->op > ETO_BITTST)
        return 32;
    l = wb_bits(n->l);
    r = wb_bits(n->r);
    switch (n->op) {
    case ETO_ADD:
    case ETO_SUB: return tmax(l, r) + 1;
    case ETO_MUL: return l + r;
    case ETO_DIV:
        if (folded(n->r)) {
            struct rq d = const_value(n->r);

            if (d.ok && rq_isint(d) && (d.n >= 2 || d.n <= -2))
                return l;   /* a divisor of at least 2: no wider than the dividend */
        }
        return l + 1;       /* -32768 / -1 */
    case ETO_MOD: return tmax(l, r) + 1;    /* the floor fix-up adds the divisor once */
    default: return tmax(l, r);             /* AND, OR, EOR */
    }
}

/* the walk: down the left operands not known yet, up with each node's
   width from the one below it (kept) */
static unsigned wb_need(const struct exprtyping_node *top)
{
    struct exprtyping_node *n = (struct exprtyping_node *)top;

    stackcheck();
    while (!n->wbn && !folded(n) && (n->cls != ET_QUICK || n->kind == ETN_VAR)
           && (n->kind == ETN_NEG || n->kind == ETN_NOT
               || (n->kind == ETN_BIN && !exprtype_iscompare(n->op) && n->op < ETO_BITTST && n->cls != ET_FLOAT
                   && !is_shift(n->op) && n->op != ETO_POW))) {
        n->l->up = n;
        n = n->l;
    }
    for (;;) {
        n->wbn = (unsigned char)(wb_need1(n) + 1);
        if (n == top)
            return n->wbn - 1u;
        n = n->up;
    }
}

/* the operation keeps the low n bits of its operands' low n bits (+ - *,
   the unary minus, NOT, the bit operators; kind ETN_NEG, ETN_NOT or a
   BIN's op) */
static int wb_modular(unsigned kind, unsigned op)
{
    if (kind != ETN_BIN)
        return 1;
    return op == ETO_ADD || op == ETO_SUB || op == ETO_MUL || op == ETO_AND || op == ETO_OR || op == ETO_EOR
           || op == ETO_AMP || op == ETO_BAR;
}

static unsigned wb_width(unsigned t)
{
    return t == ET_BYTE ? 8 : t == ET_WORD ? 16 : t == ET_LONG || t == ET_ADDR ? 32 : 0;
}

/* the code of the operation in type t (today's handler; kind and op as
   wb_modular) takes operands of up to *in bits exactly and holds its
   result exactly up to the bits returned (64: modulo 2^32, as the class of
   a Long; 0: never, a / with its fraction) */
static unsigned wb_cap(unsigned kind, unsigned op, unsigned t, unsigned *in)
{
    int bin = kind == ETN_BIN;

    switch (t) {
    case ET_BYTE:
        *in = 8;
        return bin && (op == ETO_ADD || op == ETO_MUL) ? 16 : 8;   /* add.w, muls.w: now a Word */
    case ET_WORD:
        *in = 16;
        return bin && op == ETO_MUL ? 32 : 16;                      /* muls.w: now a Long */
    case ET_LONG:
    case ET_ADDR: *in = 32; return 64;
    case ET_QUICK: *in = 16; return bin && op == ETO_DIV ? 0 : 16;
    case ET_FLOAT:
        *in = 24;           /* the FFP mantissa */
        return bin && op == ETO_DIV ? 0 : 24;
    default: *in = 0; return 0;
    }
}

static int wb_exact(unsigned kind, unsigned op, unsigned t, unsigned lb, unsigned rb, unsigned need)
{
    unsigned in, cap = wb_cap(kind, op, t, &in);

    return lb <= in && rb <= in && need <= cap;
}

/* the type the whole-class node n (kind, op) is computed in: T, the
   operand typing's, where its code gives the class value, else the
   narrowest whole type at least its operands' (lt, rt; rt 0 for a unary
   one) that does; wrap as ctx.wrap at n; *fast: a / of two values in the
   Word range by the inline DIVS.W */
static unsigned wb_type(const struct ctx *c, const struct exprtyping_node *n, unsigned T, unsigned lt,
                        unsigned rt, unsigned wrap, int *fast)
{
    unsigned kind = n->kind, op = kind == ETN_BIN ? n->op : 0, lb, rb = 0, need, t, base;

    *fast = 0;
    if (c->dry || n->exc || n->cls < ET_BYTE || n->cls > ET_LONG || op == ETO_MOD
        || is_shift(op) || (op >= ETO_BITTST && kind == ETN_BIN))
        return T;
    lb = wb_bits(n->l);
    if (kind == ETN_BIN)
        rb = wb_bits(n->r);
    need = wb_need(n);
    if (wrap && wb_width(T) >= wrap) {
        unsigned in;

        if (wb_modular(kind, op))
            return T;
        if (op == ETO_DIV && T <= ET_WORD && (wb_cap(kind, op, T, &in), lb <= in && rb <= in))
            return T;
    }
    if (wb_exact(kind, op, T, lb, rb, need))
        return T;
    /* the narrowest whole type of the operands (a Quick's whole part a
       Word, a Float's a Long) that holds the value */
    base = tmax(lt, rt);
    base = base == ET_QUICK ? ET_WORD : base >= ET_FLOAT || base == 0 ? ET_LONG : base;
    for (t = base; t < ET_LONG && !wb_exact(kind, op, t, lb, rb, need); t++)
        ;
    if (t == ET_LONG && op == ETO_DIV && lb <= 16 && rb <= 16)
        *fast = 1;
    return t;
}

/* a whole type of the build's (a Quick or Float as the Long of its whole
   part; 0 none) */
static unsigned whole_of(unsigned t)
{
    return (t >= ET_BYTE && t <= ET_LONG) || t == ET_ADDR ? t : t ? ET_LONG : 0;
}

/* A shift of whole class under the classes (task 4.4; spec "A shift keeps
   the type of its left operand"), its operands typed (lt, rt): as a Long,
   the build's handler (shpoke converts the left operand to a Long; Fixed
   (#1244): also for LSR of a Byte or Word class); the type of the build's
   code the left
   operand's, or the whole type wt a wrapping destination reaches it with
   (task 3.1; not the count's), a Quick count rounded down by its
   conversion to that type.  The left shift that is the whole expression
   under a Quick destination (J) is the build's 16.16 shift: its low 32
   bits are those of the Long shifted and wrapped to a Quick. */
static unsigned whole_shift(struct ctx *c, struct exprtyping_node *n, unsigned want, unsigned wt, unsigned lt,
                            unsigned rt)
{
    unsigned op = n->op, T;
    int lc = isconst(n->l), rc = isconst(n->r);

    if (want == ET_FLOAT || lt == ET_FLOAT || rt == ET_FLOAT || lt == ET_STRING || rt == ET_STRING)
        return refuse(c);
    if (want == ET_QUICK && (n->exc & ETX_SHIFTWRAP))
        T = ET_QUICK;
    else {
        /* the build's type: the whole one wt and the left operand's (not
           the count's); a Quick count at least a Word (quicktoword: its
           whole part without the overflow check of a Byte) */
        T = tmax(wt >= ET_BYTE && wt <= ET_LONG ? wt : 0, whole_of(lt));
        if (rt == ET_QUICK && T < ET_WORD)
            T = ET_WORD;
    }
    record(c, n, ETY_PLAIN, lc ? ETY_CONST : lt, T, 0, rc ? ETY_CONST : rt, T, 0, handler_result(op, T));
    mark(c, n, handler_result(op, T), ETF_TYPE);
    return handler_result(op, T);
}

/* the binary n (no comparison) after its operands (operands), lt and rt
   their types; wrap as ctx.wrap at n, wt its whole type */
static __attribute__((noinline)) unsigned typed_bin(struct ctx *c, struct exprtyping_node *n, unsigned want,
                                                    unsigned wrap, unsigned wt, unsigned lt, unsigned rt)
{
    unsigned T, op = n->op;
    int lc, rc, fast;

    stackcheck();

    if (lt == ET_STRING || rt == ET_STRING)
        return refuse(c);
    lc = isconst(n->l);
    rc = isconst(n->r);
    if (is_shift(op))
        return whole_shift(c, n, want, wt, lt, rt);
    /* a constant too large for a Quick under a wanted Quick is a Long, as
       today, and the operation one under a Long */
    if (wt == ET_QUICK
        && ((lc && !rq_fits(const_value(n->l), ET_QUICK)) || (rc && !rq_fits(const_value(n->r), ET_QUICK))))
        wt = ET_LONG;
    if (op == ETO_ADD || op == ETO_SUB || op == ETO_MUL || op == ETO_DIV) {
        if (wt == ET_FLOAT || lt == ET_FLOAT || rt == ET_FLOAT || n->cls == ET_FLOAT)
            T = ET_FLOAT;
        else if (wt == ET_QUICK)
            T = ET_QUICK;
        else if (lt == ET_QUICK || rt == ET_QUICK) {
            /* a fractional operand of an operation that is no fractional
               one (beside a Float comparison): a Quick under a wanted Long
               or beside a Long by today's routines of #1178 (mixedop:
               mixmult, lqdiv, longdiv), the result a Long */
            if (wt == ET_LONG || lt == ET_LONG || rt == ET_LONG) {
                record(c, n, ETY_MIXED, lc ? ETY_CONST : lt, lt == ET_QUICK ? ET_QUICK : ET_LONG, lt == ET_QUICK,
                       rc ? ETY_CONST : rt, rt == ET_QUICK ? ET_QUICK : ET_LONG, rt == ET_QUICK, ET_LONG);
                mark(c, n, ET_LONG, ETF_TYPE);
                return ET_LONG;
            }
            T = ET_QUICK;
        } else {
            T = tmax(wt, tmax(lt, rt));
            /* a * of two Byte or Word
               operands under a Long destination is muls.w (its product a
               Long, exact), not the Long product of the destination's
               width */
            if (op == ETO_MUL && wt == ET_LONG && lt >= ET_BYTE && lt <= ET_WORD && rt >= ET_BYTE && rt <= ET_WORD)
                T = ET_WORD;
        }
    } else if (op == ETO_POW) {
        /* dopow: each operand straight to Float (task 3.1) */
        record(c, n, ETY_PLAIN, lc ? ETY_CONST : lt, ET_FLOAT, 0, rc ? ETY_CONST : rt, ET_FLOAT, 0, ET_FLOAT);
        mark(c, n, ET_FLOAT, ETF_TYPE);
        return ET_FLOAT;
    } else {
        /* the bit operators and Mod */
        if (op == ETO_MOD && n->cls == ET_FLOAT)
            T = ET_FLOAT;       /* a Mod of Float class (D) the exact Float Mod */
        else if ((lt == ET_LONG && rt == ET_QUICK) || (lt == ET_QUICK && rt == ET_LONG))
            T = ET_LONG;        /* the Quick rounded down, as a Long and a Quick add */
        else
            T = tmax(wt, tmax(lt, rt));
        if (T == ET_QUICK && wt == ET_LONG)
            T = ET_LONG;        /* the Quick rounded down, as under today's Long */
        /* AND, OR and EOR of two Byte or
           Word operands under a Long destination in a Word (the bits of the
           sign-extended operands are those of the Word's, extended once
           at the end) */
        if ((op == ETO_AND || op == ETO_OR || op == ETO_EOR || op == ETO_AMP || op == ETO_BAR) && wt == ET_LONG
            && lt >= ET_BYTE && lt <= ET_WORD && rt >= ET_BYTE && rt <= ET_WORD)
            T = ET_WORD;
        if ((is_bit(op) || is_shift(op)) && T == ET_FLOAT)
            return refuse(c);
        if (op == ETO_MOD && (T == ET_QUICK || T == ET_FLOAT)
            && ((lt >= ET_QUICK && lt <= ET_FLOAT) || (rt >= ET_QUICK && rt <= ET_FLOAT))) {
            /* an operand with a fraction makes Mod exact (the floor Mod),
               in the Quick or Float it is computed in (result that type,
               not today's handler's Word or Long) */
            record(c, n, ETY_PLAIN, lc ? ETY_CONST : lt, T, 0, rc ? ETY_CONST : rt, T, 0, T);
            mark(c, n, T, ETF_TYPE);
            return T;
        }
    }
    T = wb_type(c, n, T, lt, rt, wrap, &fast);
    record(c, n, ETY_PLAIN, lc ? ETY_CONST : lt, T, 0, rc ? ETY_CONST : rt, T, 0, handler_result(op, T));
    if (!c->dry)
        n->o.fast = (unsigned char)fast;
    mark(c, n, handler_result(op, T), ETF_TYPE);
    return handler_result(op, T);
}

/* n by the operand typing under want, beside an operand of type beside (a
   constant subtree only); role: the constant's BIT_*.  The walk goes down
   the left operands whose typing comes first (a minus sign, NOT, a
   comparison or operator whose left operand is typed first) and comes up
   with each node's type from the one below it (typed_post); a node's part
   before its left operand is typed_pre, what its part after needs is kept
   in n->fr meanwhile */
enum { TP_NEG = 1, TP_NOT, TP_CMP, TP_BIN };

/* the part of the node n after its left operand, of type lt */
static unsigned typed_post(struct ctx *c, struct exprtyping_node *n, unsigned lt)
{
    unsigned k = n->fr[0], want = n->fr[1], wrap = n->fr[2], wt = n->fr[3], T, rt = 0;
    int fast;

    switch (k) {
    case TP_NEG:
        if (c->refused || lt == ET_STRING)
            return refuse(c);
        /* the whole-width rule: one step wider than its operand, the
           operand converted first (wide) */
        T = wb_type(c, n, lt, lt, 0, wrap, &fast);
        if (!c->dry)
            n->wide = (unsigned char)(T != lt);
        mark(c, n, T, ETF_TYPE);
        return T;
    case TP_NOT:
        if (c->refused)
            return 0;
        /* NOT in the higher of wt and its operand's type; a Quick under a
           Long wt rounded down, as today */
        T = lt;
        if (T == ET_QUICK && wt == ET_LONG)
            T = ET_LONG;
        else if (wt > T && wt != ET_STRING)
            T = wt;
        if (T >= ET_FLOAT)
            return refuse(c);
        T = wb_type(c, n, T, lt, 0, wrap, &fast);
        mark(c, n, T, ETF_TYPE);
        return T;
    case TP_CMP:
        if (!c->refused) {
            c->bittaker = 0;
            rt = typed(c, n->r, 0, isconst(n->r) ? lt : 0, BIT_NONE);
        }
        return typed_compare_end(c, n, lt, rt);
    default: {
        /* operands' right operand */
        int rc = isconst(n->r), shift = is_shift(n->op), bit = is_bit(n->op) && !shift;

        if (c->refused)
            return 0;
        c->bittaker = bit || shift;
        c->wrap = wb_modular(ETN_BIN, n->op) ? wrap : 0;
        rt = typed(c, n->r, want, rc ? lt : 0, rc ? (shift ? BIT_COUNT : bit ? BIT_OPERAND : BIT_NONE) : BIT_NONE);
        if (c->refused)
            return 0;
        return typed_bin(c, n, want, wrap, wt, lt, rt);
    }
    }
}

/* the part of the node n before its left operand: TRUE when n is done
   (*res its type), FALSE when its left operand is the walk's next node,
   typed under *want, *beside and *role */
static int typed_pre(struct ctx *c, struct exprtyping_node *n, unsigned *pwant, unsigned *pbeside, int *prole,
                     unsigned *res)
{
    unsigned want = *pwant, beside = *pbeside, T, wrap = c->wrap, wt, k, lw = want, lb = 0;
    int role = *prole, lr = BIT_NONE;

    /* the type an operation's code may take beyond its operands' (wt; task
       3.1): none but the whole type a destination that wraps reaches it
       with (wb_type: the narrow code of design.md "Optimizations that keep
       the value") */
    wt = wrap == 8 ? ET_BYTE : wrap == 16 ? ET_WORD : wrap == 32 ? ET_LONG : 0;
    c->wrap = 0;
    *res = 0;
    if (c->refused)
        return 1;
    if (folded(n)) {
        /* a bit operator or shift of constants that is the expression under
           a wanted Float: its whole value converted at the end (Q-B: 3 AND 3
           3.0, 3 LSL 2 12.0), a constant with a point as its operand
           refused as in its variable form (1.5 LSL 2 as 1.5 LSL b) */
        if (want == ET_FLOAT && !c->fmtfloat && n == c->top && n->kind == ETN_BIN
            && (is_bit(n->op) || is_shift(n->op)) && float_point(n))
            *res = refuse(c);
        else
            *res = const_type(c, n, want, beside, role);
        return 1;
    }
    if (want == ET_FLOAT
        && (n->kind == ETN_NOT
            || (n->kind == ETN_BIN && (is_bit(n->op) || is_shift(n->op))))) {
        /* a Float format reached from a comparison or an expression with a
           Float is no wanted Float for a bit operator, shift or NOT: typed
           by its own operands and taken by the operation that takes it
           (tasks 3.1, 4.6).  Under a wanted Float (rf.f=b AND 1) it is
           typed so too: its whole result converts at the end (task 4.1; a
           Float operand is refused); a shift too (task 4.4, "A shift under
           a Float destination"), its left operand whole or a Quick, a 48.16
           result taken as a Float */
        int save = c->fmtfloat, sh = n->kind == ETN_BIN && is_shift(n->op);

        /* under a wanted Float a constant with a point as an operand stays
           refused (also the shifted one, as under the bit operators: the
           decision of 2026-11-28); a shift count is whole by its value
           (const_type, the decision of 2026-11-29, Q-B) */
        if (!save && float_point(n)) {
            *res = refuse(c);
            return 1;
        }
        if (sh)
            c->bittaker = 0;    /* a 48.16 shift taken as a Float (frac_operand) */
        c->fmtfloat = 0;
        T = typed(c, n, 0, beside, role);
        c->fmtfloat = save;
        *res = c->refused || T == ET_STRING ? refuse(c) : T;
        return 1;
    }
    if (q_shift(n)) {
        /* a shift of Quick class by frac_shift (task 4.4), taken as
           frac_operand says (a wanted Float does not reach it: the shift is
           typed without it, above) */
        *res = want == ET_FLOAT ? refuse(c) : frac_operand(c, n, want);
        return 1;
    }
    if (q48_class(n)) {
        /* an operation of Quick class in 48.16 wherever it is (task 4.2;
           beside a Float taken as a Float, by a bit operator, shift or NOT
           as frac_operand says); a constant with a point in it is read by
           its class (task 3.3), so no Float value is in it */
        unsigned w = want == ET_FLOAT ? 0 : want;

        if (want != ET_STRING && !is_floaty(n)) {
            *res = frac_operand(c, n, w);
            return 1;
        }
    } else if (is_cmp(n) && (has_quick(n) || has_qcls(n))) {
        /* a comparison of the fractional world inside the operand typing */
        if (want != ET_FLOAT && want != ET_STRING && !is_floaty(n)) {
            *res = frac_operand(c, n, want);
            return 1;
        }
    }
    switch (n->kind) {
    case ETN_VAR:
        mark(c, n, n->type, ETF_TYPE);
        *res = n->type;
        return 1;
    case ETN_NEG:
        c->wrap = wrap;
        k = TP_NEG;
        lb = beside;
        break;
    case ETN_NOT:
        c->bittaker = 1;
        c->wrap = wrap;
        k = TP_NOT;
        lr = isconst(n->l) ? BIT_OPERAND : BIT_NONE;
        break;
    default:
        if (exprtype_iscompare(n->op)) {
            if (is_floaty(n) || (isconst(n->l) && !isconst(n->r))) {
                *res = typed_compare(c, n);
                return 1;
            }
            c->bittaker = 0;
            k = TP_CMP;
            lw = 0;
        } else {
            /* operands(): a constant after the other operand */
            int lc = isconst(n->l), rc = isconst(n->r), shift = is_shift(n->op), bit = is_bit(n->op) && !shift;

            if (lc && !rc) {
                unsigned lt, rt;

                *res = operands(c, n, want, wrap, &lt, &rt) ? 0 : typed_bin(c, n, want, wrap, wt, lt, rt);
                return 1;
            }
            c->bittaker = bit || shift;
            c->wrap = wb_modular(ETN_BIN, n->op) || n->op == ETO_LSL || n->op == ETO_ASL ? wrap : 0;
            k = TP_BIN;
            lr = shift && lc ? BIT_SHIFTED : BIT_NONE;
        }
        break;
    }
    n->fr[0] = (unsigned char)k;
    n->fr[1] = (unsigned char)want;
    n->fr[2] = (unsigned char)wrap;
    n->fr[3] = (unsigned char)wt;
    *pwant = lw;
    *pbeside = lb;
    *prole = lr;
    return 0;
}

/* the type of the subtree top by the operand typing under want, beside the
   type of a sibling and in role: down the left operands (typed_pre), up
   again by the links the way down set (typed_post); a right operand is
   typed by recursion inside typed_post */
static unsigned typed(struct ctx *c, struct exprtyping_node *top, unsigned want, unsigned beside, int role)
{
    struct exprtyping_node *n = top;
    unsigned t;

    stackcheck();
    while (!typed_pre(c, n, &want, &beside, &role, &t)) {
        n->l->up = n;
        n = n->l;
    }
    while (n != top) {
        n = n->up;
        t = typed_post(c, n, t);
    }
    return t;
}

/* ------------------------------------------------------------ the root */

/* the exact range of the value of n as 16.16 (lo, hi: the value times
   65536) where it is known from n alone: a Byte or Word variable, a
   comparison (-1 or 0), a folded constant exact in 16.16; *whole: every
   value whole */
static int q16_range(const struct exprtyping_node *n, int64_t *lo, int64_t *hi, int *whole)
{
    if (folded(n)) {
        struct rq a = const_value(n);
        int64_t m;

        if (!a.ok || exprarith_mulovf(a.n, (int64_t)65536, &m) || m % a.d)
            return 0;
        *lo = *hi = m / a.d;
        *whole = a.d == 1;
        return 1;
    }
    *whole = 1;
    if (is_cmp(n) || (n->kind == ETN_VAR && n->boolv)) {
        *lo = -65536;
        *hi = 0;
        return 1;
    }
    if (n->kind == ETN_VAR && (n->type == ET_BYTE || n->type == ET_WORD)) {
        *lo = n->type == ET_BYTE ? -128 * 65536 : -32768 * 65536;
        *hi = n->type == ET_BYTE ? 127 * 65536 : 32767 * 65536;
        return 1;
    }
    return 0;
}

/* a 48.16 + - or * at the top whose operands' ranges are known
   (q16_range) and whose every value is exact in 16.16 (a product with a
   whole operand) and in the Quick range is the 16.16 operation: the same
   value without the pair, the run-time fit or the saturation */
static int q16_narrow(struct exprtyping_node *n)
{
    int64_t a0, a1, b0, b1, c[4], lo, hi;
    int aw, bw, i;

    if (n->kind != ETN_BIN || n->o.path != ETY_Q48 || (n->op != ETO_ADD && n->op != ETO_SUB && n->op != ETO_MUL)
        || !q16_range(n->l, &a0, &a1, &aw) || !q16_range(n->r, &b0, &b1, &bw))
        return 0;
    if (n->op == ETO_MUL) {
        if (!aw && !bw)
            return 0;
        /* a whole operand: the product of the raw values divided by 65536 exactly */
        c[0] = a0 * b0 / 65536;
        c[1] = a0 * b1 / 65536;
        c[2] = a1 * b0 / 65536;
        c[3] = a1 * b1 / 65536;
    } else {
        c[0] = c[1] = n->op == ETO_ADD ? a0 + b0 : a0 - b1;
        c[2] = c[3] = n->op == ETO_ADD ? a1 + b1 : a1 - b0;
    }
    lo = hi = c[0];
    for (i = 1; i < 4; i++) {
        lo = c[i] < lo ? c[i] : lo;
        hi = c[i] > hi ? c[i] : hi;
    }
    if (lo < INT32_MIN || hi > INT32_MAX)
        return 0;
    n->o.path = ETY_Q16;
    n->o.las = n->o.ras = ET_QUICK;
    n->o.lwide = n->o.rwide = 0;
    n->o.result = ET_QUICK;
    n->o.fast = 0;
    n->t = ET_QUICK;
    n->fmt = ETF_Q16;
    return 1;
}

/* the fast path of a 48.16 operation: both operands narrow, their 48.16
   value the sign extension of a 16.16 one (a Quick, a Byte or Word value,
   a comparison's Word, a constant in the Quick range, a 16.16 result) */
static int narrow(const struct exprtyping_node *n)
{
    if (isconst(n)) {
        struct rq a = const_value(n);

        return a.ok && rq_fits(a, ET_QUICK);
    }
    if (!n->typed)
        return 0;
    if (n->fmt == ETF_Q16)
        return 1;
    if (n->fmt == ETF_Q48)
        return 0;
    return n->t == ET_BYTE || n->t == ET_WORD || n->t == ET_QUICK;
}

/* (o.fast reads no operand's o.fast: the order of the nodes is free) */
static void fastpaths(struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        switch (n->kind) {
        case ETN_BIN:
            fastpaths(n->r);
            if (n->typed && n->o.path == ETY_Q48)
                n->o.fast = (unsigned char)(narrow(n->l) && narrow(n->r));
            break;
        case ETN_NEG:
        case ETN_NOT: break;
        default: return;
        }
    }
}

static void clear(struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        n->typed = 0;
        n->t = n->fmt = n->own = n->wide = 0;
        n->o.path = 0;
        n->o.fast = 0;
        n->wbn = 0;
        if (n->kind == ETN_BIN)
            clear(n->r);
        else if (n->kind != ETN_NEG && n->kind != ETN_NOT)
            return;
    }
}

int exprtyping_type(struct exprtyping_node *root, unsigned want, struct exprtyping_result *res)
{
    struct ctx c = { 0 };
    unsigned t = 0;

    clear(root);
    res->refused = 0;
    res->fmt = ETF_TYPE;
    res->consumer = ETC_TYPE;
    res->conv = 0;
    c.top = root;
    if (!root->cls) {
        /* not classed: exprtyping_classify refused it (the user's decision
           of 2026-11-29, Q-A: what the classes refuse is refused) */
        res->refused = 1;
        res->t = 0;
        return 1;
    }
    if (want != ET_STRING
        && ((q48_class(root) && !is_floaty(root))
            || (q_shift(root) && !(want == ET_FLOAT && float_point(root))))) {
        /* an operation of Quick class at the top, computed in 48.16 (task
           4.2; Mod in 16.16 where that is value-identical, task 4.7), its
           value taken by the destination; a shift of Quick class (task 4.4)
           in 16.16 or 48.16 as frac_shift decides */
        unsigned from, f = frac_value(&c, root, want == ET_FLOAT ? 0 : want, 0, &from);

        if (f == FW_48 && !c.refused && !c.dry && (!want || want == ET_QUICK) && q16_narrow(root))
            f = FW_16;
        res->fmt = f == FW_48 ? ETF_Q48 : ETF_Q16;
        if (c.refused)
            ;
        else if (want == ET_QUICK || !want) {
            t = ET_QUICK;
            res->consumer = f != FW_48 ? ETC_KEEP : want ? ETC_SAT : ETC_FIT;
        } else if (want == ET_FLOAT) {
            t = f == FW_48 ? ET_FLOAT : ET_QUICK;
            res->consumer = f == FW_48 ? ETC_TOFLOAT : ETC_TYPE;
        } else {
            t = ET_LONG;
            res->consumer = ETC_FLOOR;  /* rounded down (spec: the conversion to a whole destination) */
        }
    } else if ((has_quick(root) || (is_cmp(root) && !folded(root) && has_qcls(root))) && want != ET_FLOAT
               && !is_floaty(root)
               && !(root->cls != ET_QUICK
                    && (root->kind == ETN_NEG || (root->kind == ETN_BIN && is_arith(root->op))))) {
        /* an expression with a Quick and no Float (a whole operation at the
           top is no fractional one): the fractional world, its value taken
           once by the consumer */
        int cmp = is_cmp(root);
        unsigned from, f = frac_value(&c, root, want, 0, &from);

        res->fmt = f == FW_48 ? ETF_Q48 : f == FW_16 ? ETF_Q16 : ETF_TYPE;
        if (c.refused)
            ;
        else if (cmp) {
            t = ET_WORD;
            res->consumer = ETC_BOOL;
        } else if (want == ET_QUICK || (!want && f == FW_16)) {
            t = ET_QUICK;
            res->consumer = ETC_KEEP;
        } else if (!want && f == FW_WHOLE) {
            /* a bit operator, shift or NOT at the top: its whole value (a
               Long beyond the Quick range stays a Long) */
            t = root->t;
            res->consumer = t == ET_LONG ? ETC_FIT : ETC_KEEP;
        } else if (!want) {
            t = ET_QUICK;       /* or a Long, at run time */
            res->consumer = ETC_FIT;
        } else {
            t = ET_LONG;
            res->consumer = ETC_FLOOR;  /* rounded down */
        }
    } else {
        c.wrap = wb_width(want);    /* a whole destination wraps */
        t = typed(&c, root, want, 0, BIT_NONE);
    }
    if (!c.refused && folded(root) && !is_literal(root))
        t = fold_type(root, want, t);
    if (!c.refused && want && t != want) {
        if (t == ET_STRING || want == ET_STRING)
            c.refused = 1;
        else
            res->conv = (unsigned char)want;
    }
    res->refused = (unsigned char)c.refused;
    res->t = (unsigned char)(c.refused ? 0 : t);
    if (!c.refused)
        fastpaths(root);
    return c.refused;
}

/* ===================================== the operand-only classes (TSR) */

/* The classes of the rules of the OpenSpec change type-system-rework (spec
   delta compiler/expression-types, design.md "Decisions" 1 and 2; tasks
   3.1, 3.2): every node typed from its operator and its operands only, a
   whole number one step wider than its operands (the unary minus and NOT
   too, NOT of a Quick a Long), an operation with a Quick 48.16, with a
   Float Float; the destination only at the root and for the named
   exceptions, which reach a node from the root: the whole-division
   exception (C1: at the top or through + - * / and the unary minus under
   a Quick or Float destination), a whole / beside a Quick-class operand
   (C3: at the arithmetic operators, Mod, ^ and the comparisons, also
   through a unary minus; not at the bit operators and shifts, not beside a
   Float), the top operation under a Float destination (D: an arithmetic
   one with a Quick operand, a constant with a point there read as a
   Float), the shift exception (E: a right shift of a whole operand at the
   top or through + - under a Quick destination, with 16 fraction bits) and
   the left-shift wrap (J).  A whole constant is its smallest type (no
   DEFTYPE; a minus before it the unary minus); a constant with a point a
   Quick when it is exact in 16.16 or a Quick is the other operand of its
   operator (also under a unary minus), else a Float.  The oracle is the
   matrix model's rule set EM_RULES_TSR (tools/lib/exprmatrix/model.c,
   tsr_class; programs/blitz2/tests/host/test_exprtyping.cpp compares
   every node). */

enum { CK_W = 1, CK_Q = ET_QUICK, CK_F = ET_FLOAT, CK_P = 6 };   /* CK_P: a constant with a point, not decided */

/* how a node is reached from the root */
enum { CR_ROOT = 1, CR_C1 = 2, CR_E = 4 };

/* what a node is told about the other operand of its operator (else CK_W,
   CK_Q, CK_F: the other operand's class) */
enum { CS_NONE = 0, CS_PROBE = 8, CS_SHIFTL = 9, CS_FTOP = 10, CS_Q48 = 11 };

struct cls {
    unsigned char k, n;         /* the class; a whole number's width in bits */
    unsigned char refused;
    unsigned char lsib, rsib, lreach, rreach;   /* what the operands are told */
    unsigned char ftop;         /* D applies */
    unsigned char div;          /* a whole / that keeps its fraction beside a Quick when told so */
    unsigned char exc;          /* ETX_*: the exception that gives another type here */
};

static int cls_arith(unsigned op)
{
    return op == ETO_ADD || op == ETO_SUB || op == ETO_MUL || op == ETO_DIV || op == ETO_MOD;
}

static unsigned cls_wider(unsigned n)
{
    return n == 8 ? 16 : 32;
}

/* a constant with a point that its operands may read as a Quick (not
   flt), also under unary minuses; else NULL */
static const struct exprtyping_node *cls_pc(const struct exprtyping_node *n)
{
    while (n->kind == ETN_NEG)
        n = n->l;
    return n->kind == ETN_CONST && n->point && !n->flt ? n : NULL;
}

/* the literal's value (no sign) is below 32768: it fits a Quick */
static int cls_pcfits(const struct exprtyping_node *n)
{
    int64_t lim;

    if (n->qset)
        return n->q < (int64_t)32768 * 65536;
    return n->num >= 0 && n->den > 0 && !exprarith_mulovf(n->den, (int64_t)32768, &lim) && n->num < lim;
}

/* exact in 16.16 and in the Quick range: the written value (inexact: not
   exact, though blitz2's FFP value in num/den may be: 13333.2) */
static int cls_pcexact(const struct exprtyping_node *n)
{
    int64_t s;

    if (n->qset)
        return !n->inexact && cls_pcfits(n);
    return !n->inexact && cls_pcfits(n) && !exprarith_mulovf(n->num, (int64_t)65536, &s) && !(s % n->den);
}

/* a constant with a point (n, NULL: none) that is a Quick-class operand
   beside one: below 32768, or with its written value (q) a 48.16
   constant beyond the Quick range (#1250) */
static int cls_pcq(const struct exprtyping_node *n)
{
    return n && (n->qset || cls_pcfits(n));
}

/* a whole literal beyond the Long range with its written value (q), also
   under unary minuses: a 48.16 constant beside a Quick-class operand
   (#1250); else NULL */
static const struct exprtyping_node *cls_big(const struct exprtyping_node *n)
{
    while (n->kind == ETN_NEG)
        n = n->l;
    return n->kind == ETN_CONST && !n->point && n->qset ? n : NULL;
}

/* the width of a whole constant: the smallest type of its 32 bits */
static unsigned cls_width(const struct exprtyping_node *n)
{
    int64_t v = (int32_t)(uint32_t)(uint64_t)(n->den > 1 ? n->num / n->den : n->num);

    return v >= -128 && v <= 127 ? 8 : v >= -32768 && v <= 32767 ? 16 : 32;
}

static void cls_of(unsigned dest, const struct exprtyping_node *n, unsigned reach, unsigned sib, struct cls *o);

/* how the class walk reaches the left operand of n, which it reaches as
   reach and sib (a minus sign, NOT, a shift, another binary operator) */
static void cls_largs(const struct exprtyping_node *n, unsigned reach, unsigned sib, unsigned *lreach,
                      unsigned *lsib)
{
    if (n->kind == ETN_NEG) {
        *lreach = reach & CR_C1;
        *lsib = cls_pc(n->l) || sib == CK_Q || sib == CS_Q48 ? sib : CS_NONE;
    } else if (n->kind == ETN_NOT) {
        *lreach = 0;
        *lsib = CS_NONE;
    } else if (is_shift(n->op)) {
        *lreach = 0;
        *lsib = CS_SHIFTL;
    } else {
        unsigned r = 0;

        if ((reach & CR_C1) && cls_arith(n->op) && n->op != ETO_MOD)
            r |= CR_C1;
        if ((reach & CR_E) && (n->op == ETO_ADD || n->op == ETO_SUB))
            r |= CR_E;
        *lreach = r;
        *lsib = CS_PROBE;
    }
}

/* the class of n reached as reach and sib, a and b the classes of its
   operands (a minus sign, NOT: a; a binary operator: a and b, the right
   one reached as cls_of says; a leaf: neither) */
static __attribute__((noinline)) void cls_node(unsigned dest, const struct exprtyping_node *n, unsigned reach,
                                               unsigned sib, const struct cls *ap, const struct cls *bp,
                                               struct cls *o)
{
    struct cls a = *ap, b = *bp;
    unsigned op;

    memset(o, 0, sizeof *o);
    switch (n->kind) {
    case ETN_VAR:
        if (n->type == ET_QUICK || n->type == ET_FLOAT)
            o->k = n->type;
        else if (n->type == ET_BYTE || n->type == ET_WORD || n->type == ET_LONG) {
            o->k = CK_W;
            o->n = n->type == ET_BYTE ? 8 : n->type == ET_WORD ? 16 : 32;
        } else
            o->refused = 1;
        return;
    case ETN_CONST:
        if (n->flt)
            o->k = CK_F;        /* Pi: a Float beside every operand */
        else if (!n->point && n->qset && sib == CS_Q48)
            o->k = CK_Q;        /* beyond the Long range beside a Quick: 48.16 (#1250) */
        else if (!n->point) {
            o->k = CK_W;
            o->n = (unsigned char)cls_width(n);
        } else if (sib == CS_FTOP)
            o->k = CK_F;        /* D: the Float of the written value */
        else if (cls_pcexact(n) || (sib == CK_Q && cls_pcfits(n)) || (sib == CS_Q48 && cls_pcq(n)))
            o->k = CK_Q;
        else
            o->k = sib == CS_PROBE ? CK_P : CK_F;
        return;
    case ETN_NEG:
        /* C1 reaches through it, D and E do not; a constant with a point
           and a whole / under it are read as without it (C3 too) */
        o->lreach = (unsigned char)(reach & CR_C1);
        o->lsib = (unsigned char)(cls_pc(n->l) || sib == CK_Q || sib == CS_Q48 ? sib : CS_NONE);
        o->refused = a.refused;
        o->k = a.k;
        o->div = a.div;
        if (a.k == CK_W)
            o->n = (unsigned char)cls_wider(a.n);
        return;
    case ETN_NOT:
        /* a whole operand, a Quick rounded down; a Float refused; one step
           wider, of a Quick a Long */
        o->refused = a.refused || a.k == CK_F;
        o->k = CK_W;
        o->n = (unsigned char)(a.k == CK_W ? cls_wider(a.n) : 32);
        return;
    default: break;
    }
    op = n->op;
    if (is_shift(op)) {
        const struct exprtyping_node *c = n->r;
        int left = op == ETO_LSL || op == ETO_ASL;

        /* the type of its left operand; the count whole, a constant with a
           point refused */
        o->lsib = CS_SHIFTL;
        while (c->kind == ETN_NEG)
            c = c->l;
        o->refused = a.refused || b.refused || a.k == CK_F || b.k == CK_F || (c->kind == ETN_CONST && c->point);
        if (a.k == CK_Q) {
            o->k = CK_Q;
            if (left && dest == ET_QUICK && (reach & CR_ROOT))
                o->exc = ETX_SHIFTWRAP;         /* J of a Quick (I6 B) */
        } else if (!left && dest == ET_QUICK && (reach & CR_E)) {
            o->k = CK_Q;                        /* the shift exception (E) */
            o->exc = ETX_SHIFTFRAC;
        } else {
            /* a whole left operand as a Long (shpoke; Fixed (#1244): also
               for LSR and ASR) */
            o->k = CK_W;
            o->n = 32;
            if (left && dest == ET_QUICK && (reach & CR_ROOT))
                o->exc = ETX_SHIFTWRAP;         /* J (I5 A) */
        }
        return;
    }
    {
        unsigned r = 0, ka, kb;
        int q48;
        int bit = is_bit(op);

        if ((reach & CR_C1) && cls_arith(op) && op != ETO_MOD)
            r |= CR_C1;
        if ((reach & CR_E) && (op == ETO_ADD || op == ETO_SUB))
            r |= CR_E;
        o->lreach = o->rreach = (unsigned char)r;
        o->refused = a.refused || b.refused;
        ka = a.k;
        kb = b.k;
        /* a constant with a point beside a Quick-class operand a Quick;
           beyond the Quick range a 48.16 constant only as an operand of
           + - * / Mod or a comparison (#1250; under a bit operator it
           stays a Float, which the operator refuses) */
        q48 = cls_arith(op) || exprtype_iscompare(op);
        if (ka == CK_P)
            ka = kb == CK_Q && (q48 ? cls_pcq : cls_pcfits)(cls_pc(n->l)) ? CK_Q : CK_F;
        if (kb == CK_P)
            kb = ka == CK_Q && (q48 ? cls_pcq : cls_pcfits)(cls_pc(n->r)) ? CK_Q : CK_F;
        /* a whole literal beyond the Long range beside a Quick-class
           operand of + - * / Mod or a comparison: a 48.16 constant (#1250) */
        if (q48) {
            if (kb == CK_Q && cls_big(n->l))
                ka = CK_Q;
            if (ka == CK_Q && cls_big(n->r))
                kb = CK_Q;
        }
        /* C3: a whole / beside a Quick-class operand, not at a bit operator */
        if (!bit) {
            if (a.div && kb == CK_Q)
                ka = CK_Q;
            if (b.div && ka == CK_Q)
                kb = CK_Q;
        }
        o->lsib = (unsigned char)kb;
        o->rsib = (unsigned char)ka;
        /* a literal beside a Quick-class operand of + - * / Mod or a
           comparison is told so: it may be a 48.16 constant (#1250) */
        if (q48 && kb == CK_Q && (cls_pc(n->l) || cls_big(n->l)))
            o->lsib = CS_Q48;
        if (q48 && ka == CK_Q && (cls_pc(n->r) || cls_big(n->r)))
            o->rsib = CS_Q48;
        if (a.div && ka == CK_W)
            o->lsib = CS_NONE;
        if (b.div && kb == CK_W)
            o->rsib = CS_NONE;
        /* D: the arithmetic top operation with a Quick under a Float */
        if (dest == ET_FLOAT && (reach & CR_ROOT) && (cls_arith(op) || op == ETO_POW) && (ka == CK_Q || kb == CK_Q)) {
            o->ftop = 1;
            if (op == ETO_POW ? (cls_pc(n->l) && ka == CK_Q) || (cls_pc(n->r) && kb == CK_Q)
                              : ka != CK_F && kb != CK_F)
                o->exc = ETX_FLOATTOP;
            if (cls_pc(n->l))
                o->lsib = CS_FTOP;
            if (cls_pc(n->r))
                o->rsib = CS_FTOP;
        }
        if (op == ETO_POW) {
            o->k = CK_F;
            return;
        }
        if (exprtype_iscompare(op)) {
            o->k = CK_W;        /* the boolean a Word */
            o->n = 16;
            return;
        }
        if (bit) {
            o->refused |= ka == CK_F || kb == CK_F;
            o->k = CK_W;
            o->n = (unsigned char)cls_wider(tmax(ka == CK_W ? a.n : 32, kb == CK_W ? b.n : 32));
            return;
        }
        if (o->ftop || ka == CK_F || kb == CK_F)
            o->k = CK_F;
        else if (ka == CK_Q || kb == CK_Q)
            o->k = CK_Q;
        else if (op == ETO_DIV && (reach & CR_C1) && (dest == ET_QUICK || dest == ET_FLOAT)) {
            o->k = (unsigned char)dest; /* the whole-division exception (C1) */
            o->exc = ETX_DIVFRAC;
        } else if (op == ETO_DIV && sib == CK_Q) {
            o->k = CK_Q;                /* C3, told by the parent */
            o->exc = ETX_DIVQUICK;
        } else {
            o->k = CK_W;
            o->n = (unsigned char)cls_wider(tmax(a.n, b.n));
            o->div = op == ETO_DIV;
        }
    }
}

/* the classification of exprtyping_classify (its nodes' class memo of
   that classification, cgen; never 0) */
static unsigned short cls_gen;

/* the class of n reached as reach and sib, known from this
   classification: into *o */
static int cls_known(const struct exprtyping_node *n, unsigned reach, unsigned sib, struct cls *o)
{
    if (n->cgen != cls_gen || n->cargs[0] != reach || n->cargs[1] != sib)
        return 0;
    memcpy(o, n->cmemo, sizeof *o);
    return 1;
}

/* the class *o of k reached as reach and sib, kept in k for this
   classification (cls_known) */
static void cls_keep(const struct exprtyping_node *k, unsigned reach, unsigned sib, const struct cls *o)
{
    struct exprtyping_node *n = (struct exprtyping_node *)k;

    n->cgen = cls_gen;
    n->cargs[0] = (unsigned char)reach;
    n->cargs[1] = (unsigned char)sib;
    memcpy(n->cmemo, o, sizeof *o);
}

_Static_assert(sizeof(struct cls) <= sizeof(((struct exprtyping_node *)0)->cmemo), "exprtyping.h: cmemo");

/* the class of n reached as reach and sib: down its left operands (each
   reached as cls_largs says) to one whose class is known or a leaf, up
   with each node's class from the one below it (its right operand by
   recursion).  Each node's class is kept for the classification
   (cls_keep): cls_mark asks for every node, and each node's operands are
   reached as before */
static void cls_of(unsigned dest, const struct exprtyping_node *top, unsigned reach, unsigned sib, struct cls *o)
{
    struct exprtyping_node *n = (struct exprtyping_node *)top;
    struct cls a, b;

    stackcheck();
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    while (!cls_known(n, reach, sib, o)) {
        if (n->kind != ETN_NEG && n->kind != ETN_NOT && n->kind != ETN_BIN) {
            cls_node(dest, n, reach, sib, &a, &b, o);
            cls_keep(n, reach, sib, o);
            break;
        }
        n->fr[0] = (unsigned char)reach;
        n->fr[1] = (unsigned char)sib;
        cls_largs(n, reach, sib, &reach, &sib);
        n->l->up = n;
        n = n->l;
    }
    while (n != top) {
        n = n->up;
        a = *o;
        if (n->kind == ETN_BIN) {
            /* the right operand: a shift's count as no operand, else as
               the left one */
            unsigned rr = 0, rs = CS_NONE;

            if (!is_shift(n->op))
                cls_largs(n, n->fr[0], n->fr[1], &rr, &rs);
            cls_of(dest, n->r, rr, rs, &b);
        }
        cls_node(dest, n, n->fr[0], n->fr[1], &a, &b, o);
        cls_keep(n, n->fr[0], n->fr[1], o);
    }
}

/* the class of every node of n into n->cls, n->exc; *warn the exceptions.
   A node's class is set before its operands' (no class reads another's);
   the right operands by recursion, the left ones the loop */
static int cls_mark(unsigned dest, struct exprtyping_node *n, unsigned reach, unsigned sib, unsigned *warn)
{
    struct cls c;

    stackcheck();
    for (;; n = n->l) {
        cls_of(dest, n, reach, sib, &c);
        if (c.refused)
            return 1;
        n->cls = (unsigned char)(c.k == CK_W ? (c.n == 8 ? ET_BYTE : c.n == 16 ? ET_WORD : ET_LONG) : c.k);
        n->exc = c.exc;
        /* the left-shift wrap of a whole left operand is the conversion of a
           whole value to a Quick (it wraps, Q12 of 2026-11-29): the mark
           selects the code, it warns only for a Quick left operand (Q15) */
        *warn |= c.k == CK_Q ? c.exc : c.exc & ~(unsigned)ETX_SHIFTWRAP;
        switch (n->kind) {
        case ETN_NEG:
            reach = c.lreach;
            sib = c.lsib;
            break;
        case ETN_NOT:
            reach = 0;
            sib = CS_NONE;
            break;
        case ETN_BIN:
            if (is_shift(n->op)) {
                if (cls_mark(dest, n->r, 0, CS_NONE, warn))
                    return 1;
                reach = 0;
                sib = CS_SHIFTL;
            } else {
                if (cls_mark(dest, n->r, c.rreach, c.rsib, warn))
                    return 1;
                reach = c.lreach;
                sib = c.lsib;
            }
            break;
        default: return 0;
        }
    }
}

/* no class in n (a refused tree: exprtyping_type refuses it) */
static void cls_clear(struct exprtyping_node *n)
{
    stackcheck();
    for (;; n = n->l) {
        n->cls = n->exc = 0;
        if (n->kind == ETN_BIN)
            cls_clear(n->r);
        else if (n->kind != ETN_NEG && n->kind != ETN_NOT)
            return;
    }
}

int exprtyping_classify(struct exprtyping_node *root, unsigned want, unsigned *warn)
{
    *warn = 0;
    if (!++cls_gen)
        cls_gen = 1;
    /* a literal as the Case of a 48.16 Select is read as beside a
       Quick-class operand (#1250) */
    if (cls_mark(want, root, CR_ROOT | CR_C1 | CR_E, root->case48 && is_literal(root) ? CS_Q48 : CS_NONE, warn)) {
        cls_clear(root);
        *warn = 0;
        return 1;
    }
    return 0;
}
