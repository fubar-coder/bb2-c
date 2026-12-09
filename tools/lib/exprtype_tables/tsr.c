/*
 * tsr.c - the page docs/blitz2/expression-type-tables.md by the rules of
 * the OpenSpec change type-system-rework (exprtype_tables.h,
 * ett_page_tsr): the class of every operation of two values from the
 * expression matrix's model (tools/lib/exprmatrix, EM_RULES_TSR: the
 * classes of its nodes, em_exprval.sig), those of the bit test operators,
 * which the model does not have, from the compiler's classes
 * (programs/blitz2/src/exprtyping.c, exprtyping_classify).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "exprtype_tables.h"
#include "exprmatrix.h"
#include "exprtyping.h"
#include "text.h"

/* ------------------------------------------------------------ the cells */

/* the operator as the model's parser reads it (NULL: the model has none) */
static const char *emtext(unsigned op)
{
    switch (op) {
    case ETO_ADD: return "+";
    case ETO_SUB: return "-";
    case ETO_MUL: return "*";
    case ETO_DIV: return "/";
    case ETO_AMP: return "&";
    case ETO_BAR: return "|";
    case ETO_AND: return "AND";
    case ETO_OR: return "OR";
    case ETO_EOR: return "EOR";
    case ETO_LSL: return "LSL";
    case ETO_ASL: return "ASL";
    case ETO_LSR: return "LSR";
    case ETO_ASR: return "ASR";
    case ETO_MOD: return "MOD";
    case ETO_POW: return "^";
    case ETO_EQ: return "=";
    case ETO_NE: return "<>";
    case ETO_LT: return "<";
    case ETO_LE: return "<=";
    case ETO_GT: return ">";
    case ETO_GE: return ">=";
    default: return NULL;
    }
}

/* the context of the model of a destination */
static enum em_ctx ctxof(unsigned want)
{
    switch (want) {
    case ET_BYTE: return EM_DB;
    case ET_WORD: return EM_DW;
    case ET_LONG: return EM_DL;
    case ET_QUICK: return EM_DQ;
    case ET_FLOAT: return EM_DF;
    default: return EM_PRINT;
    }
}

/* the suffix of a variable of type t */
static char suffix(unsigned t)
{
    static const char s[] = "-bwlqf";

    return t <= ET_FLOAT ? s[t] : '?';
}

/* the class of the entry e of the model's sig (B W L Q F and the places of
   the exceptions, model.c's tsr_sig) */
static void sigclass(const char *e, size_t n, struct ett_class *out)
{
    memset(out, 0, sizeof *out);
    if (!n)
        return;
    switch (e[0]) {
    case 'B': out->cls = ET_BYTE; break;
    case 'W': out->cls = ET_WORD; break;
    case 'L': out->cls = ET_LONG; break;
    case 'Q': out->cls = ET_QUICK; break;
    case 'F': out->cls = ET_FLOAT; break;
    default: return;
    }
    for (size_t i = 1; i < n; i++)
        switch (e[i]) {
        case 'd': out->exc |= ETX_DIVFRAC; break;
        case 'c': out->exc |= ETX_DIVQUICK; break;
        case 't': out->exc |= ETX_FLOATTOP; break;
        case 's': out->exc |= ETX_SHIFTFRAC; break;
        case 'j': out->exc |= ETX_SHIFTWRAP; break;
        default: break;
        }
}

/* the classes of the model of text (vars its variables) under want: the
   entry k of its sig, counted from the end (0 the root); -1 out of memory
   or a text the parser refuses */
static int model_class(const char *text, const char *vars, unsigned want, size_t k, struct ett_class *out)
{
    struct em_expr *x = NULL;
    struct em_exprval v;
    char *err = NULL;
    const char *end, *start;
    int rc = em_expr_parse(text, vars, &x, &err);

    free(err);
    if (rc)
        return -1;
    em_expr_eval(x, ctxof(want), EM_RULES_TSR, &v);
    em_expr_free(x);
    memset(out, 0, sizeof *out);
    if (!strcmp(v.sig, "!"))
        return 0;               /* refused */
    end = v.sig + strlen(v.sig);
    for (;;) {
        start = end;
        while (start > v.sig && start[-1] != ' ')
            start--;
        if (!k--)
            break;
        if (start == v.sig)
            return -1;
        end = start - 1;
    }
    sigclass(start, (size_t)(end - start), out);
    return 0;
}

int ett_tsr_cell(int src, unsigned op, unsigned want, unsigned l, unsigned r, struct ett_class *out)
{
    memset(out, 0, sizeof *out);
    if (src == ETT_COMPILER) {
        struct exprtyping_node a, b, n;
        unsigned warn;

        memset(&a, 0, sizeof a);
        memset(&b, 0, sizeof b);
        memset(&n, 0, sizeof n);
        a.kind = b.kind = ETN_VAR;
        a.type = (unsigned char)l;
        b.type = (unsigned char)r;
        n.kind = ETN_BIN;
        n.op = (unsigned char)op;
        n.l = &a;
        n.r = &b;
        if (!exprtyping_classify(&n, want, &warn)) {
            out->cls = n.cls;
            out->exc = n.exc;
        }
        return 0;
    }
    {
        const char *o = emtext(op);
        char text[32], vars[32];

        if (!o)
            return -1;
        /* a shift count and an exponent of 2, else operands of 1 */
        snprintf(text, sizeof text, "x %s y", o);
        snprintf(vars, sizeof vars, "x.%c=1 y.%c=%d", suffix(l), suffix(r),
                 op == ETO_POW || (op >= ETO_LSL && op <= ETO_ASR) ? 2 : 1);
        return model_class(text, vars, want, 0, out);
    }
}

unsigned ett_tsr_const(unsigned partner, const char *text)
{
    struct ett_class c;
    char t[48], vars[16];

    snprintf(t, sizeof t, "x+%s", text);
    snprintf(vars, sizeof vars, "x.%c=1", suffix(partner));
    if (model_class(t, vars, ET_NONE, 1, &c))
        return 0;
    return c.cls;
}

/* ------------------------------------------------------------- the page */

static const unsigned numtypes[] = { ET_BYTE, ET_WORD, ET_LONG, ET_QUICK, ET_FLOAT };
static const unsigned desttypes[] = { ET_NONE, ET_BYTE, ET_WORD, ET_LONG, ET_QUICK, ET_FLOAT };
#define NNUM (sizeof numtypes / sizeof numtypes[0])
#define NDEST (sizeof desttypes / sizeof desttypes[0])

struct gen {
    struct sb *s;
    int fail;                   /* a class the source does not have */
    char what[160];
};

/* the operator as code */
static void opcode(struct sb *s, unsigned op)
{
    sb_puts(s, "`");
    sb_puts(s, ett_oname(op));
    sb_puts(s, "`");
}

static int cell(struct gen *g, unsigned op, unsigned want, unsigned l, unsigned r, struct ett_class *c)
{
    int src = op >= ETO_BITTST && op <= ETO_BITCHG ? ETT_COMPILER : ETT_MODEL;

    if (g->fail)
        return -1;
    if (ett_tsr_cell(src, op, want, l, r, c)) {
        g->fail = 1;
        snprintf(g->what, sizeof g->what, "no class for %s %s %s under %s", ett_tname(l), ett_oname(op),
                 ett_tname(r), ett_tname(want));
        return -1;
    }
    return 0;
}

/* the names of the exceptions, as their warnings (spec compiler/warnings) */
static void celltext(struct sb *s, const struct ett_class *c)
{
    static const struct {
        unsigned char exc;
        const char *name;
    } names[] = {
        { ETX_DIVFRAC, "divfrac" },     { ETX_DIVQUICK, "divquick" },   { ETX_FLOATTOP, "floattop" },
        { ETX_SHIFTFRAC, "shiftfrac" }, { ETX_SHIFTWRAP, "shiftwrap" },
    };

    if (!c->cls) {
        sb_puts(s, "illegal");
        return;
    }
    sb_puts(s, ett_tname(c->cls));
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++)
        /* the wrap of a whole left shift does not warn (Q15 of 2026-11-29) */
        if ((c->exc & names[i].exc) && (names[i].exc != ETX_SHIFTWRAP || c->cls == ET_QUICK)) {
            sb_puts(s, " ");
            sb_puts(s, names[i].name);
        }
}

/* the operator with the operands swapped (a comparison mirrored); ETO_END:
   the operands are not interchangeable */
static unsigned swapop(unsigned op)
{
    switch (op) {
    case ETO_ADD:
    case ETO_MUL:
    case ETO_AMP:
    case ETO_BAR:
    case ETO_AND:
    case ETO_OR:
    case ETO_EOR:
    case ETO_EQ:
    case ETO_NE:
        return op;
    case ETO_LT: return ETO_GT;
    case ETO_GT: return ETO_LT;
    case ETO_LE: return ETO_GE;
    case ETO_GE: return ETO_LE;
    default: return ETO_END;
    }
}

static const char *const desthead =
    "| left | right | \xe2\x80\x93 | B | W | L | Q | F |\n|---|---|---|---|---|---|---|---|\n";

/* the table of op (without its heading) and the cells that differ from
   the swapped operation */
static void opbody(struct gen *g, struct sb *s, unsigned op, unsigned group, unsigned *rows, unsigned *cells,
                   unsigned *nswap)
{
    struct ett_class c, w;
    unsigned sop = swapop(op);
    struct sb list = { 0 };

    sb_puts(s, desthead);
    for (size_t i = 0; i < NNUM; i++)
        for (size_t j = 0; j < NNUM; j++) {
            unsigned l = numtypes[i], r = numtypes[j];

            sb_printf(s, "| %s | %s |", ett_tname(l), ett_tname(r));
            for (size_t k = 0; k < NDEST; k++) {
                unsigned t = desttypes[k];

                if (cell(g, op, t, l, r, &c))
                    goto out;
                sb_puts(s, " ");
                celltext(s, &c);
                if (sop != ETO_END) {
                    if (cell(g, sop, t, r, l, &w))
                        goto out;
                    if (c.cls != w.cls || c.exc != w.exc) {
                        sb_puts(s, " \xe2\x80\xa0");   /* a dagger */
                        (*nswap)++;
                        if (i <= j) {   /* i > j: listed with its pair */
                            sb_printf(&list, "* left %s, right %s, destination %s: `", ett_tname(l),
                                      ett_tname(r), t ? ett_tname(t) : "\xe2\x80\x93");
                            celltext(&list, &c);
                            sb_puts(&list, "`; swapped: `");
                            celltext(&list, &w);
                            sb_puts(&list, "`\n");
                        }
                    }
                }
                sb_puts(s, " |");
                (*cells)++;
            }
            sb_puts(s, "\n");
            (*rows)++;
        }
    sb_puts(s, "\n");
    if (sop != ETO_END) {
        const char *how = group == ETG_COMPARE ? "the comparison with its operands swapped and mirrored (`b>a` for "
                                                 "`a<b`, `b=a` for `a=b`)"
                                               : "the operation with its operands swapped (`b OP a` for `a OP b`)";

        if (!list.n)
            sb_printf(s, "Everywhere %s gives the same cell.\n\n", how);
        else {
            sb_printf(s, "The cells marked \xe2\x80\xa0 differ from %s:\n\n", how);
            sb_add(s, list.p, list.n);
            sb_puts(s, "\n");
        }
    }
out:
    if (list.oom)
        s->oom = 1;
    free(list.p);
}

/* the tables of the operators of a group: the operators with the same
   table share it */
static void group(struct gen *g, unsigned grp, const unsigned *ops, unsigned nops, struct ett_stats *st)
{
    struct {
        unsigned ops[ETO_COUNT];
        unsigned nops;
        char *body;
    } sets[ETO_COUNT];
    unsigned nsets = 0;

    for (unsigned i = 0; i < nops && !g->fail; i++) {
        struct sb b = { 0 };
        unsigned rows = 0, cells = 0, nswap = 0, k;

        opbody(g, &b, ops[i], grp, &rows, &cells, &nswap);
        if (b.oom || !b.p) {
            g->s->oom = 1;
            free(b.p);
            break;
        }
        for (k = 0; k < nsets; k++)
            if (!strcmp(sets[k].body, b.p))
                break;
        if (k < nsets) {
            sets[k].ops[sets[k].nops++] = ops[i];
            free(b.p);
            continue;
        }
        sets[nsets].ops[0] = ops[i];
        sets[nsets].nops = 1;
        sets[nsets].body = b.p;
        nsets++;
        st->tables[grp]++;
        st->rows[grp] += rows;
        st->cells[grp] += cells;
        st->swapped[grp] += nswap;
    }
    for (unsigned k = 0; k < nsets; k++) {
        sb_puts(g->s, "### ");
        for (unsigned i = 0; i < sets[k].nops; i++) {
            if (i)
                sb_puts(g->s, ", ");
            opcode(g->s, sets[k].ops[i]);
        }
        sb_puts(g->s, "\n\n");
        sb_puts(g->s, sets[k].body);
        free(sets[k].body);
    }
}

static const char *const intro =
    "# Expression type tables\n"
    "\n"
    "<!-- Generated by tools/exprtables (exprtables page) from the rules of the\n"
    "     type system (the expression matrix's model, tools/lib/exprmatrix,\n"
    "     EM_RULES_TSR) and, for the bit test operators, the classes of\n"
    "     programs/blitz2/src/exprtyping.c; do not edit.  After a change of the\n"
    "     rules, build the target expression_type_tables_update and commit this\n"
    "     file. -->\n"
    "\n"
    "These tables list the type rules of an expression in `blitz2`: for one\n"
    "operation of two values, the class it is computed in, for every operator,\n"
    "operand type and destination. The rules and the reasons for them are explained\n"
    "in [The type of an expression in blitz2](expression-types.md); this page only\n"
    "lists them. It is generated by `tools/exprtables` from the expression matrix's\n"
    "model of the rules (`EM_RULES_TSR`), the bit test operators from the classes\n"
    "of the compiler (`programs/blitz2/src/exprtyping.c`); the host tests\n"
    "`blitz2_exprtyping` and `exprtables` check that the compiler's classes agree\n"
    "with the model, and the build checks that the page is up to date.\n"
    "\n"
    "## How to read the tables\n"
    "\n"
    "Every operation is typed from its operator and the classes of its operands\n"
    "only. The destination (the variable assigned to, a typed parameter, Long for an\n"
    "array index, none for `If`, `While`, `Until`, `Print` and `Select`) converts\n"
    "only the finished value, except for the named exceptions, which are marked in\n"
    "the cells.\n"
    "\n"
    "Each table is for one operator, or for several that behave the same. A row is\n"
    "an operation `a OP b` of two values of the types *left* and *right* (a variable,\n"
    "a function value, or an operation of that class); a column is the destination.\n"
    "A cell is the class of the operation:\n"
    "\n"
    "* `B`, `W`, `L`: a whole number of 8, 16 or 32 bits.\n"
    "* `Q`: the Quick class, computed exactly in 48.16 (a whole number with 16 bits\n"
    "  of fraction); a product or quotient is cut down to 1/65536.\n"
    "* `F`: a Float.\n"
    "* `illegal`: the compiler refuses the operation (\"Illegal Operator for Type\").\n"
    "* \xe2\x80\xa0 marks a cell that differs when the operands are swapped (listed below\n"
    "  each table).\n"
    "\n"
    "The operands are converted to the class of their operation first, unless the\n"
    "notes of an operator say otherwise. A cell with the name of an exception has\n"
    "another class than the other rules give, and the compiler warns there with\n"
    "that name:\n"
    "\n"
    "* `divfrac`: the whole-division exception: a whole `/` at the top, or reached\n"
    "  from it through `+`, `-`, `*`, `/` and the unary minus, under a Quick or Float\n"
    "  destination keeps its fraction.\n"
    "* `divquick`: a whole `/` beside an operand of the Quick class keeps its\n"
    "  fraction (not an operation of two values, so in no cell).\n"
    "* `floattop`: the top operation with a Quick operand under a Float destination\n"
    "  is computed in Float.\n"
    "* `shiftfrac`: the shift exception: a whole right shift at the top, or reached\n"
    "  from it through `+` and `-`, under a Quick destination keeps 16 bits of\n"
    "  fraction.\n"
    "* `shiftwrap`: a left shift of a Quick at the top under a Quick destination is\n"
    "  converted to the Quick wrapped, not saturated (a whole one wraps as any\n"
    "  whole value converted to a Quick).\n"
    "\n"
    "The value of the whole expression is then converted to the destination: to a\n"
    "whole number rounded down and wrapped; to a Quick a whole number wrapped (the\n"
    "whole number modulo 65536 is the integer part), a Quick or Float value rounded\n"
    "down and saturated;\n"
    "with no destination a 48.16 value is a Quick, a Long or a Float. A constant\n"
    "takes its class by its own rule (\"Constants\", below), so an operation with a\n"
    "constant operand follows the row of that class. String operands (`+` and the\n"
    "comparisons take them) are not shown.\n"
    "\n";

/* the class of each kind of constant beside an operand of each type */
static void constants(struct gen *g, struct sb *s)
{
    static const struct {
        const char *text, *what;
    } k[] = {
        { "5", "a whole number of Byte size" },
        { "300", "a whole number of Word size" },
        { "100000", "a whole number of Long size" },
        { "1.5", "a fraction exact in 16.16" },
        { "0.1", "a fraction not exact in 16.16" },
        { "40000.5", "a fraction beyond the Quick range" },
        { "2.0", "a whole value written with a point" },
    };

    sb_puts(s, "## Constants\n\n"
               "A whole constant is of its smallest type; a constant with a point is of the\n"
               "Quick class when its written value is exact in 16.16 or the other operand of\n"
               "its operator is of the Quick class, else a Float. The table gives the class of\n"
               "a constant as the operand of `+` beside an operand of the type *other* (the\n"
               "columns). A constant that is the whole expression is read in the type of the\n"
               "destination when the program is compiled; under a Float destination a constant\n"
               "with a point that is an operand of the top operation with a Quick operand is\n"
               "read as a Float (`floattop`). A negative constant is the constant with a minus\n"
               "before it.\n\n"
               "| constant | kind | B | W | L | Q | F |\n|---|---|---|---|---|---|---|\n");
    for (size_t i = 0; i < sizeof k / sizeof k[0] && !g->fail; i++) {
        sb_printf(s, "| `%s` | %s |", k[i].text, k[i].what);
        for (size_t j = 0; j < NNUM; j++) {
            unsigned c = ett_tsr_const(numtypes[j], k[i].text);

            if (!c) {
                g->fail = 1;
                snprintf(g->what, sizeof g->what, "no class for the constant %s beside %s", k[i].text,
                         ett_tname(numtypes[j]));
                return;
            }
            sb_printf(s, " %s |", ett_tname(c));
        }
        sb_puts(s, "\n");
    }
    sb_puts(s, "\n");
}

char *ett_page_tsr(struct ett_stats *stats, char **error)
{
    static const unsigned arith[] = { ETO_ADD, ETO_SUB, ETO_MUL, ETO_DIV };
    static const unsigned bit[] = { ETO_AMP, ETO_BAR, ETO_AND, ETO_OR, ETO_EOR };
    static const unsigned shift[] = { ETO_LSL, ETO_ASL, ETO_LSR, ETO_ASR };
    static const unsigned mod[] = { ETO_MOD };
    static const unsigned pow[] = { ETO_POW };
    static const unsigned cmp[] = { ETO_EQ, ETO_NE, ETO_LT, ETO_LE, ETO_GT, ETO_GE };
    static const unsigned bitt[] = { ETO_BITTST, ETO_BITSET, ETO_BITCLR, ETO_BITCHG };
    struct sb s = { 0 };
    struct ett_stats st;
    struct gen g = { &s, 0, "" };

    memset(&st, 0, sizeof st);
    *error = NULL;
    sb_puts(&s, intro);

    sb_puts(&s, "## Arithmetic\n\n"
                "An operation of two whole numbers is one step wider than the wider of them:\n"
                "Byte to Word, Word to Long, a Long stays a Long (and wraps). A whole `/` rounds\n"
                "towards zero.\n\n");
    group(&g, ETG_ARITH, arith, 4, &st);

    sb_puts(&s, "## Bit operators\n\n"
                "`&` and `AND`, `|` and `OR` are the same operators; `EOR` is the exclusive or.\n"
                "They take whole operands: a Quick operand by its whole part (rounded down), as a\n"
                "Long; a Float is refused. The result is one step wider than the wider operand.\n\n");
    group(&g, ETG_BIT, bit, 5, &st);

    sb_puts(&s, "## Shifts\n\n"
                "The right operand is the count, a whole number (a Quick count rounded down); a\n"
                "Float operand is refused. A shift keeps the class of its left operand, `LSL`\n"
                "and `ASL` of a whole number are a Long; a Quick is shifted in 48.16, its\n"
                "fraction included.\n\n");
    group(&g, ETG_SHIFT, shift, 4, &st);

    sb_puts(&s, "## Mod\n\n"
                "`Mod` is the floor Mod: a remainder that is not 0 has the sign of the divisor\n"
                "(`-7 Mod 2` is 1). With an operand of the Quick class or a Float it is exact,\n"
                "with the fraction.\n\n");
    group(&g, ETG_MOD, mod, 1, &st);

    sb_puts(&s, "## Power\n\n"
                "`^` is computed in Float.\n\n");
    group(&g, ETG_POW, pow, 1, &st);

    sb_puts(&s, "## Comparisons\n\n"
                "A comparison gives a Word, its boolean (-1 or 0). With a Float operand it\n"
                "compares in Float, else it compares the full values of its operands exactly (a\n"
                "Long with a Quick, a Quick sum beyond the Quick range).\n\n");
    group(&g, ETG_COMPARE, cmp, 6, &st);
    sb_puts(&s, "An `=` and `<>` comparison of one Byte value (a variable, array element, field,\n"
                "function value or `Peek.b`) with one constant from 128 to 255, also one written\n"
                "with a point (`144.0`), takes the constant as the byte it stands for,\n"
                "sign-extended as the Byte is (#978): `a.b=$90 : If a=$90` is true.\n"
                "The same holds for one Word value and a constant from 32768 to 65535 (#1298:\n"
                "`w.w=$9000 : If w=$9000` is true); no table shows it, as it changes no type.\n\n");

    sb_puts(&s, "## Bit test and set\n\n"
                "The right operand is the number of the bit; the operands are taken as by the\n"
                "bit operators.\n\n");
    group(&g, ETG_BITTEST, bitt, 4, &st);

    sb_puts(&s, "## Elements\n\n"
                "A variable or a function value is of the class of its type; a Byte value is\n"
                "always extended to a Word in its register, which is no change of class.\n\n");
    constants(&g, &s);

    sb_puts(&s, "## The issues\n"
                "\n"
                "* #1235: the type system of these tables: every operation is typed by its\n"
                "  operands, the destination only converts the finished value, with the named\n"
                "  exceptions ([The type of an expression in blitz2](expression-types.md)).\n"
                "* #978: an equality comparison of a byte value with a constant from 128 to 255\n"
                "  takes the constant as the byte it stands for ([deviations](deviations.md)).\n"
                "* #1298: the same for a word value and a constant from 32768 to 65535\n"
                "  ([deviations](deviations.md)).\n");

    if (g.fail || s.oom) {
        free(s.p);
        *error = malloc(sizeof g.what + 32);
        if (*error)
            snprintf(*error, sizeof g.what + 32, "%s", g.fail ? g.what : "out of memory");
        return NULL;
    }
    if (stats)
        *stats = st;
    return s.p;
}
