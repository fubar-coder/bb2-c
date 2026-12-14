// test_exprtyping - the typing pass (programs/blitz2/src/exprtyping.c;
// changes expr-tree-5-operand-typing and type-system-rework): the classes
// of the rules of type-system-rework (exprtyping_classify, tasks 3.1, 3.2)
// against the expression matrix's model (tools/lib/exprmatrix/model.c,
// EM_RULES_TSR, an implementation of its own) node by node (the model's
// sig under EM_R_TSR) for every cell of the matrix
// (tests/corpus/tests-exprmatrix/matrix.txt), the chains of the analysis
// (~/.local/share/bb2-c-work/expr-tree-5-analysis/report.md), every chain
// of two operators, the spec's scenarios and, with EXPRTYPING_CD_CASES set,
// the CD's expressions; the decisions of exprtyping_type under the classes
// (the whole-number operations, the Quick operations in 48.16, the shifts,
// the comparisons, the reading and the fold of constants, the fast path of
// a 48.16 operation, the floor Mod) and what is refused (the user's
// decisions of 2026-11-29, Q-A and Q-B).
// By D-059 (tests cover the code paths, not every combination) the chains
// of two operators take the operand triples where the typing rule differs
// (every combination of a whole number, a Quick and a Float, and each other
// kind of operand in each place) instead of every triple, and the pairs of
// constants a spread of them; the line and branch coverage of exprtyping.c
// is the same as with the former sweeps.
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "exprarith.h"
#include "exprmatrix.h"
#include "exprtyping.h"
}

namespace {

unsigned want_of(enum em_ctx ctx)
{
    static const unsigned t[] = { ET_BYTE, ET_WORD, ET_LONG, ET_QUICK, ET_FLOAT, ET_LONG, ET_WORD,
                                  ET_QUICK, ET_FLOAT, ET_NONE, ET_LONG, ET_LONG, ET_NONE };
    return t[ctx];
}

// ------------------------------------------------------------ the tree

// an expression as a tree of exprtyping nodes, parsed as the model parses
// it (em_expr_parse: blitz2's precedences, brackets without a node of
// their own, NOT over the rest, a minus before an element its NEG)
struct tree {
    std::vector<exprtyping_node> nodes;
    std::map<std::string, unsigned> vars;
    exprtyping_node *root = nullptr;
    const char *p = nullptr;
    std::string err;

    tree(const std::string &text, const std::string &varlist)
    {
        nodes.reserve(512);
        std::istringstream vs(varlist);
        std::string v;
        while (vs >> v) {
            size_t eq = v.find('='), dot = v.find('.');
            unsigned t = ET_QUICK;

            if (dot != std::string::npos && dot < eq)
                t = type(v[dot + 1]);
            vars[v.substr(0, std::min(dot, eq))] = t;
        }
        p = text.c_str();
        root = expr(0);
        skip();
        if (root && *p)
            fail("an operator expected");
        if (!err.empty())
            root = nullptr;
    }
    static unsigned type(char c)
    {
        switch (c | 0x20) {
        case 'b': return ET_BYTE;
        case 'w': return ET_WORD;
        case 'l': return ET_LONG;
        case 'q': return ET_QUICK;
        default: return ET_FLOAT;
        }
    }
    exprtyping_node *fail(const char *m)
    {
        if (err.empty())
            err = std::string(m) + " at \"" + p + "\"";
        return nullptr;
    }
    exprtyping_node *node(unsigned kind)
    {
        if (nodes.size() == nodes.capacity())
            return fail("too many nodes");
        nodes.push_back(exprtyping_node{});
        nodes.back().kind = (unsigned char)kind;
        return &nodes.back();
    }
    void skip()
    {
        while (*p == ' ')
            p++;
    }
    static bool idc(char c)
    {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    }
    bool kw(const char *k)
    {
        size_t n = std::strlen(k);

        for (size_t i = 0; i < n; i++)
            if ((p[i] | 0x20) != (k[i] | 0x20))
                return false;
        if (idc(p[n]))
            return false;
        p += n;
        return true;
    }
    int binop(unsigned *op, bool peek)
    {
        static const struct {
            const char *t;
            unsigned op;
            int prec;
            bool kw;
        } ops[] = {
            { "AND", ETO_AND, 1000, true }, { "OR", ETO_OR, 1000, true },   { "EOR", ETO_EOR, 1000, true },
            { "MOD", ETO_MOD, 5000, true }, { "LSL", ETO_LSL, 6000, true }, { "ASL", ETO_ASL, 6000, true },
            { "LSR", ETO_LSR, 6000, true }, { "ASR", ETO_ASR, 6000, true }, { "<>", ETO_NE, 2000, false },
            { "><", ETO_NE, 2000, false },  { "<=", ETO_LE, 2000, false },  { "=<", ETO_LE, 2000, false },
            { ">=", ETO_GE, 2000, false },  { "=>", ETO_GE, 2000, false },  { "=", ETO_EQ, 2000, false },
            { "<", ETO_LT, 2000, false },   { ">", ETO_GT, 2000, false },   { "+", ETO_ADD, 3000, false },
            { "-", ETO_SUB, 3000, false },  { "*", ETO_MUL, 4000, false },  { "/", ETO_DIV, 4000, false },
            { "&", ETO_AMP, 5000, false },  { "|", ETO_BAR, 5000, false },  { "^", ETO_POW, 7000, false },
            // the bit-number operators: the tests use them only with two
            // plain operands, their precedence is not modelled
            { "BITTST", ETO_BITTST, 1000, true }, { "BITSET", ETO_BITSET, 1000, true },
            { "BITCLR", ETO_BITCLR, 1000, true }, { "BITCHG", ETO_BITCHG, 1000, true },
        };
        const char *save;

        skip();
        save = p;
        for (const auto &o : ops) {
            bool hit = o.kw ? kw(o.t) : !std::strncmp(p, o.t, std::strlen(o.t));

            if (hit) {
                if (!o.kw)
                    p += std::strlen(o.t);
                *op = o.op;
                if (peek)
                    p = save;
                return o.prec;
            }
        }
        return 0;
    }
    exprtyping_node *number()
    {
        exprtyping_node *n = node(ETN_CONST);
        int64_t num = 0, den = 1;

        if (!n)
            return nullptr;
        if (*p == '$' || *p == '%') {
            char *end;
            int32_t s = (int32_t)(uint32_t)std::strtoul(p + 1, &end, *p == '$' ? 16 : 2);

            p = end;
            n->den = 1;
            n->pattern = 1;     // the notation (#1321, quickwrap)
            if (s < 0) {
                exprtyping_node *m = node(ETN_NEG);

                n = &nodes[nodes.size() - 2];
                n->num = -(int64_t)s;
                m->l = n;
                return m;
            }
            n->num = s;
            return n;
        }
        while ((*p >= '0' && *p <= '9') || *p == '.') {
            if (*p == '.')
                n->point = 1;
            else {
                num = num * 10 + (*p - '0');
                if (n->point)
                    den *= 10;
            }
            p++;
        }
        n->num = num;
        n->den = den;
        return n;
    }
    exprtyping_node *element()
    {
        exprtyping_node *n;

        skip();
        if (*p == '-') {
            p++;
            n = node(ETN_NEG);
            size_t at = nodes.size() - 1;
            exprtyping_node *l = element();
            if (!n || !l)
                return nullptr;
            nodes[at].l = l;
            return &nodes[at];
        }
        if (kw("NOT")) {
            n = node(ETN_NOT);
            size_t at = nodes.size() - 1;
            exprtyping_node *l = expr(0);
            if (!n || !l)
                return nullptr;
            nodes[at].l = l;
            return &nodes[at];
        }
        if (*p == '(') {
            p++;
            n = expr(0);
            skip();
            if (!n)
                return nullptr;
            if (*p != ')')
                return fail("')' expected");
            p++;
            return n;
        }
        if ((*p >= '0' && *p <= '9') || *p == '.' || *p == '$' || *p == '%')
            return number();
        if (idc(*p)) {
            std::string name;
            unsigned t = 0;

            while (idc(*p))
                name += *p++;
            if (*p == '.' && std::strchr("bwlqfBWLQF", p[1]) && p[1] && !idc(p[2])) {
                t = type(p[1]);
                p += 2;
            }
            auto it = vars.find(name);
            if (it == vars.end())
                return fail("no variable");
            n = node(ETN_VAR);
            if (n)
                n->type = (unsigned char)(t ? t : it->second);
            return n;
        }
        return fail("an element expected");
    }
    exprtyping_node *expr(int minprec)
    {
        exprtyping_node *l = element();
        unsigned op;
        int prec;

        while (l && (prec = binop(&op, true)) > minprec) {
            binop(&op, false);
            exprtyping_node *n = node(ETN_BIN);
            if (!n)
                return nullptr;
            size_t at = nodes.size() - 1;
            nodes[at].op = (unsigned char)op;
            nodes[at].l = l;
            exprtyping_node *r = expr(prec);
            if (!r)
                return nullptr;
            nodes[at].r = r;
            l = &nodes[at];
        }
        return l;
    }
};

// ------------------------------------------------------- the rendering

const char *opkey(unsigned op)
{
    switch (op) {
    case ETO_ADD: return "add";
    case ETO_SUB: return "sub";
    case ETO_MUL: return "mul";
    case ETO_DIV: return "div";
    case ETO_AMP:
    case ETO_AND: return "and";
    case ETO_BAR:
    case ETO_OR: return "or";
    case ETO_EOR: return "eor";
    case ETO_LSL: return "lsl";
    case ETO_ASL: return "asl";
    case ETO_LSR: return "lsr";
    case ETO_ASR: return "asr";
    case ETO_MOD: return "mod";
    case ETO_POW: return "pow";
    case ETO_EQ: return "eq";
    case ETO_NE: return "ne";
    case ETO_LT: return "lt";
    case ETO_LE: return "le";
    case ETO_GT: return "gt";
    default: return "ge";
    }
}

char tlet(unsigned t, unsigned wide)
{
    if (wide)
        return '~';
    if (t == ETY_CONST)
        return 'k';
    return "-BWLQFAS"[t <= 7 ? t : 0];
}

// the typing of every operation in post order, as the model's sig ("OP
// LFROM>LAS RFROM>RAS PATH RESULT;"); an operation of two constants is
// folded, no operation
void render(const exprtyping_node *n, std::string &out)
{
    if (n->kind == ETN_NEG || n->kind == ETN_NOT)
        render(n->l, out);
    if (n->kind != ETN_BIN)
        return;
    render(n->l, out);
    render(n->r, out);
    if (!n->typed || (n->o.lfrom == ETY_CONST && n->o.rfrom == ETY_CONST))
        return;
    char b[48];
    std::snprintf(b, sizeof b, "%s %c>%c %c>%c %c %c;", opkey(n->op), tlet(n->o.lfrom, 0), tlet(n->o.las, n->o.lwide),
                  tlet(n->o.rfrom, 0), tlet(n->o.ras, n->o.rwide), n->o.path, tlet(n->o.result, 0));
    out += b;
}

std::string readfile(const char *path)
{
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;

    s << f.rdbuf();
    return s.str();
}

// the text of a cell (its operands as variables of their kind or the
// set's constants, a shift's and ^'s right operand the set's count)
std::string cell_text(const em_matrix &m, const em_cell &c)
{
    const em_set &s = m.sets[c.set];
    auto operand = [&](enum em_kind k, bool count) {
        static const char *const names[] = { "b.b", "w.w", "l.l", "q.q", "f.f" };

        if (k <= EM_F)
            return std::string(names[k]);
        return std::string(count ? s.count[k] : s.value[k]);
    };
    if (c.right < 0)
        return std::string(c.op == EM_NEG ? "-" : "NOT ") + operand(c.left, false);
    bool count = c.op == EM_POW || (c.op >= EM_LSL && c.op <= EM_ASR);
    std::string r = operand((enum em_kind)c.right, count);
    return operand(c.left, false) + " " + em_op_text(c.op) + " " + r;
}

const char *const CELLVARS = "b.b=1 w.w=1 l.l=1 q=1 f.f=1";

// the chains: (text, values of the variables); the values in the Quick
// range where the model types a 48.16 value by its size (c7regf: a Quick
// when it fits)
struct chain {
    const char *text, *vars;
};

const chain PAIRS[][2] = {
    // conflicts 12-15 of the analysis: both orders of the operands
    { { "(l+q+p) AND 255", "l.l=10 q=1.5 p=1.5" }, { "(q+p+l) AND 255", "l.l=10 q=1.5 p=1.5" } },
    { { "(l+q+p) LSL 1", "l.l=10 q=1.5 p=1.5" }, { "(q+p+l) LSL 1", "l.l=10 q=1.5 p=1.5" } },
    { { "NOT (l+q+p)", "l.l=10 q=1.5 p=1.5" }, { "NOT (q+p+l)", "l.l=10 q=1.5 p=1.5" } },
    { { "l+q+f", "l.l=10 q=1.5 f.f=0.5" }, { "f+q+l", "l.l=10 q=1.5 f.f=0.5" } },
    { { "w+v+q", "w.w=20000 v.w=20000 q=0.5" }, { "q+w+v", "w.w=20000 v.w=20000 q=0.5" } },
    { { "w+1+q", "w.w=32767 q=0.5" }, { "q+w+1", "w.w=32767 q=0.5" } },
    { { "q*q2*l", "q=300 q2=300 l.l=2" }, { "l*q*q2", "q=300 q2=300 l.l=2" } },
    { { "base+q*4", "base.l=2097152 q=1.5" }, { "q*4+base", "base.l=2097152 q=1.5" } },
    { { "q+w/2", "q=0.5 w.w=3" }, { "w/2+q", "q=0.5 w.w=3" } },
    { { "w+v+q*2", "q=1.5 w.w=3 v.w=4" }, { "q*2+w+v", "q=1.5 w.w=3 v.w=4" } },
    { { "l+q*2>12", "l.l=10 q=1.5" }, { "q*2+l>12", "l.l=10 q=1.5" } },
    { { "q AND l", "l.l=65536 q=-1" }, { "l AND q", "l.l=65536 q=-1" } },
    { { "b AND 1.5", "b.b=3" }, { "1.5 AND b", "b.b=3" } },
};

const chain CHAINS[] = {
    // the idioms of conflicts 1-4
    { "i/2*2", "i=7" },
    { "q/2+0", "q=-3" },
    { "q/2", "q=-3" },
    { "q MOD 2", "q=-7" },
    // conflicts 5-11 and 16
    { "l*0.1", "l.l=100" },
    { "l*0.001", "l.l=1000000" },
    { "w*0.1", "w.w=100" },
    { "q*1.1", "q=10" },
    { "l*0.5", "l.l=-3" },
    { "1.5-l", "l.l=3" },
    { "l+0.5", "l.l=-3" },
    { "l/1.5", "l.l=-10" },
    { "l*q", "l.l=100000 q=0.25" },
    { "(l+q)*p", "l.l=100 q=0.25 p=2" },
    { "q*40000", "q=1.5" },
    { "l*(a>b)", "l.l=100000 a=2 b=1" },
    { "(a>b)*100000", "a=2 b=1" },
    { "(q LSL 3)+8-w/2", "q=10 w.w=91" },
    { "q ASL 4", "q=1.5" },
    { "x+1>y", "x=1 y=2" },
    { "x+1", "x=1" },
    { "i*300", "i=300" },
    { "q+20000", "q=20000" },
    { "l*1.1", "l.l=10" },
    // #1183's count cases and the spec's scenarios
    { "w+v>c", "w.w=20000 v.w=20000 c.w=0" },
    { "w-(-v)>c", "w.w=20000 v.w=20000 c.w=0" },
    { "q*1000>50000", "q=100" },
    { "l1+1>40000", "l1.l=40000" },
    { "l1/3>3.2", "l1.l=10" },
    { "l1/3.0>3.2", "l1.l=10" },
    { "l1/3.0", "l1.l=10" },
    { "b1+b2>150", "b1.b=100 b2.b=100" },
    { "100000001>l3", "l3.l=100000000" },
    { "q*2>2.4", "q=1.25" },
    { "q+q>2.4", "q=1.25" },
    { "-q<-1.25", "q=1.5" },
    { "1+1+1+q", "q=1.5" },
    { "l+q+p", "l.l=10 q=1.5 p=1.5" },
    { "q+l-l", "l.l=10 q=1.5" },
    { "base<i*4+base", "base.l=100000 i=3" },
    // the four rule points of "expr-tree-5 group 3 findings"
    { "(q+40000) AND b", "q=1.5 b.b=3" },
    { "(l+q) LSL 1", "l.l=100000 q=1.5" },
    { "NOT (l+q)", "l.l=100000 q=1.5" },
    { "(l+q)*f", "l.l=100000 q=1.5 f.f=2" },
    { "b MOD 1.5", "b.b=4" },
    { "f MOD g", "f.f=7.5 g.f=2" },
    { "w MOD 0.5", "w.w=7" },
    { "1.5 AND 3", "" },
    { "(1.5 AND 3)+b", "b.b=1" },
    { "(1.5 AND 3)+0.5", "" },
    { "2.5 OR 1.5", "" },
    { "l*q/l2", "l.l=2000000000 q=2 l2.l=4" },
    // the readings of "expr-tree-5 group 3: three readings of the four rule
    // points": constant comparisons folded, a comparison's result whole
    { "1.5 AND (3=1)", "" },
    { "1.5 AND 3=3", "" },
    { "(3=1)+q", "q=1.5" },
    { "(b>0.5)+(q*2)", "b.b=1 q=1.5" },
    { "(b>0.5)+(q*2)+l", "b.b=1 q=1.5 l.l=100000" },
    { "(f>0.5) AND (l+q)", "f.f=1 q=1.5 l.l=100000" },
    { "q=0.1", "q=0.1" },
    { "q MOD 2", "q=7.5" },
    { "w/2>q", "w.w=3 q=1.2" },
    { "w/2*2<>x", "w.w=3 x=3" },
    { "w/2*2=q", "w.w=3 q=2" },
    { "w/2*2=w", "w.w=3" },
    // fixed point 3: Quick as a whole number
    { "Not h", "h=-1" },
    { "(q AND 1)=1", "q=3" },
    { "h AND g", "h=-1 g=-1" },
    { "flag=(a>b)", "flag=-1 a=2 b=1" },
    { "(flag=-1)*5", "flag=-1" },
    { "x-(a>b)", "x=10 a=2 b=1" },
    { "x*(y>0)+1", "x=3 y=1" },
    { "(x AND 3)=q", "x=7 q=3" },
    { "q MOD 2=1", "q=7" },
    // constants with a point, bit operators, shifts
    { "b/2.0", "b.b=3" },
    { "q*3.0", "q=1.5" },
    { "q+3.0", "q=1.5" },
    { "b AND 2.0", "b.b=3" },
    { "b AND -1.5", "b.b=7" },
    { "NOT 1.5", "" },
    { "w OR 2.5", "w.w=4" },
    { "2.5 EOR l", "l.l=7" },
    { "b LSL 2.0", "b.b=3" },
    { "q LSL 2.5", "q=1.5" },
    { "b LSL (1+1.0)", "b.b=3" },
    { "x LSL qh", "x.w=3 qh=2.5" },
    { "l LSR qh", "l.l=100000 qh=2.5" },
    { "x LSL (qh*2)", "x.w=3 qh=2.5" },
    { "1.5 LSL 2", "" },
    { "1.5 LSR 1", "" },
    { "-1.5 ASR 1", "" },
    { "(1.5 LSL 2)+1", "" },
    { "1.5 LSL qh", "qh=2.5" },
    // a bit operator in a comparison with a Float
    { "(b AND 1)>f", "b.b=3 f.f=0.5" },
    { "(b AND 1)=2.5", "b.b=3" },
    { "2.0=(b AND 1)", "b.b=3" },
    { "(l LSL 1)>2.5", "l.l=3" },
    { "(NOT b)<1.5", "b.b=3" },
    { "(b AND 1)+0.5>1", "b.b=3" },
    { "(b>0.5)+q", "b.b=1 q=1.5" },
    // division by 0 in the wanted type's format, Mod by 0
    { "l/q", "l.l=100 q=0" },
    { "(l+q)/p", "l.l=100 q=0.5 p=0" },
    { "l MOD q", "l.l=100000 q=0" },
    { "q MOD p", "q=7.5 p=0.5" },
    // a Mod of constants with a fraction exact, as with variables (#1223)
    { "5.25 MOD 2", "" },
    { "-5.25 MOD 2", "" },
    { "5.25 MOD -2", "" },
    { "5 MOD 1.5", "" },
    { "6.0 MOD 4", "" },
    { "7.5 MOD 2.5", "" },
    { "100000.5 MOD 3", "" },
    { "1+5.25 MOD 2", "q=1" },
    { "3 LSL (1.5 MOD 3)", "" },
    // such a Mod in a larger constant expression, as with variables (#1224)
    { "-1-5.25 MOD 2", "" },
    { "-5.25 MOD -2+1", "" },
    { "0-5 MOD 1.5", "" },
    { "(-5.25 MOD 2)*-1", "" },
    { "(5.25 MOD 2)-(7.5 MOD 2)", "" },
    { "3-5.25 MOD 2", "" },
    { "-0.5-5.25 MOD 2", "" },
    { "1-(5.25 MOD 2)/3", "" },
    { "-5.25 MOD 2-100000", "" },
    { "(7 MOD 3)-(5.25 MOD 2)", "" },
    { "1-(7 MOD 3)*(5.25 MOD 2)", "" },
    { "(1 LSL 2)-(5.25 MOD 2)*4", "" },
    { "(2>1)-5.25 MOD 2", "" },
    // a whole-number operation right of a fraction, up to its Quick or
    // Float (#1227)
    { "0.5+6 MOD 4", "" },
    { "0.5-6 MOD 4", "" },
    { "0.5*6 MOD 4", "" },
    { "-1.5*6.0 MOD 4", "" },
    { "0.5+2*(6 MOD 4)", "" },
    { "0.5+(6 MOD 4)*2", "" },
    { "0.5/(6 MOD 4)", "" },
    { "0.5 MOD (6 MOD 4)", "" },
    { "0.5+(3>2)", "" },
    { "0.5+(40000-39999)", "" },
    { "0.5+(100000+1)-100000", "" },
    { "0.5 MOD ((-6 MOD 4)-2)", "" },
    { "0.5/((6 MOD 4)-2)", "" },
    // a whole Mod of constants by today's sign rule, the constant's type by
    // that value (#1228)
    { "w+(-1 MOD 40000)", "w.w=30000" },
    { "(-1 MOD 40000)+b", "b.b=100" },
    { "q+(-1 MOD 40000)", "q=0.5" },
    { "b+(-1 MOD 200)", "b.b=100" },
    { "c*(-1 MOD 200)", "c.b=2" },
    { "-6 MOD 4", "" },
    { "6 MOD -4", "" },
    // Float beside a Quick, ^
    { "q*f+l", "q=1.5 f.f=2 l.l=3" },
    { "(q+l)*f", "q=1.5 f.f=2 l.l=3" },
    { "q^2+l", "q=1.5 l.l=3" },
    { "(q*2+l)+f", "q=1.5 f.f=2 l.l=3" },
};

// ------------------------------------- the operand-only classes (TSR)

const uint64_t TSR = EM_RULES_TSR;

// the classes of every node in post order, as the model's sig under
// EM_R_TSR (model.c, tsr_sig): B W L a whole number of 8, 16, 32 bits, Q
// 48.16, F Float, then the exception places d c t s j; "!" refused
void render_cls(const exprtyping_node *n, std::string &out)
{
    if (n->kind == ETN_NEG || n->kind == ETN_NOT)
        render_cls(n->l, out);
    else if (n->kind == ETN_BIN) {
        render_cls(n->l, out);
        render_cls(n->r, out);
    }
    if (!out.empty())
        out += ' ';
    out += "-BWLQF"[n->cls <= ET_FLOAT ? n->cls : 0];
    if (n->exc & ETX_DIVFRAC)
        out += 'd';
    if (n->exc & ETX_DIVQUICK)
        out += 'c';
    if (n->exc & ETX_FLOATTOP)
        out += 't';
    if (n->exc & ETX_SHIFTFRAC)
        out += 's';
    if (n->exc & ETX_SHIFTWRAP)
        out += 'j';
}

std::string mine_cls(exprtyping_node *root, unsigned want, unsigned *warn = nullptr)
{
    unsigned w;
    std::string out;

    if (exprtyping_classify(root, want, &w))
        return "!";
    render_cls(root, out);
    if (warn)
        *warn = w;
    return out;
}

std::string theirs_cls(const struct em_expr *x, enum em_ctx ctx)
{
    em_exprval v;

    em_expr_eval(x, ctx, TSR, &v);
    return v.sig;
}

const enum em_ctx TSR_CONTEXTS[] = { EM_DB, EM_DW, EM_DL, EM_DQ, EM_DF, EM_PL, EM_PW,
                                     EM_PQ, EM_PF, EM_IF, EM_PRINT, EM_I1, EM_I2 };

// the differences of the classes of one expression in every context
std::vector<std::string> compare_cls(const std::string &text, const std::string &vars,
                                     const std::vector<enum em_ctx> &ctxs = { std::begin(TSR_CONTEXTS),
                                                                             std::end(TSR_CONTEXTS) })
{
    std::vector<std::string> d;
    tree t(text, vars);
    struct em_expr *x = nullptr;
    char *err = nullptr;

    if (em_expr_parse(text.c_str(), vars.c_str(), &x, &err) || !t.root) {
        d.push_back(text + ": not parsed (" + (err ? err : "") + t.err + ")");
        std::free(err);
        return d;
    }
    for (enum em_ctx ctx : ctxs) {
        std::string a = mine_cls(t.root, want_of(ctx)), b = theirs_cls(x, ctx);

        if (a != b)
            d.push_back(text + " (" + vars + ") " + em_ctx_name(ctx) + ": the pass [" + a + "], the model [" + b
                        + "]");
    }
    em_expr_free(x);
    return d;
}

} // namespace

TEST_CASE("exprtyping: every cell of the matrix as the model classes it (TSR)", "[exprtyping][tsr]")
{
    std::string text = readfile(EXPRMATRIX_TXT);
    em_matrix m{};
    char *errors = nullptr;
    size_t compared = 0, refused = 0, wide = 0, exc = 0;
    std::vector<std::string> d;

    REQUIRE(!text.empty());
    REQUIRE(em_parse(text.data(), text.size(), EXPRMATRIX_TXT, &m, &errors) == 0);
    for (size_t i = 0; i < m.ncells; i++) {
        const em_cell &c = m.cells[i];
        struct em_expr *x = nullptr;

        if (em_cell_expr(&m, &c, &x))
            continue;
        tree t(cell_text(m, c), CELLVARS);
        if (!t.root) {
            d.push_back(std::string(c.key) + ": not parsed: " + t.err);
            em_expr_free(x);
            continue;
        }
        std::string a = mine_cls(t.root, want_of(c.ctx)), b = theirs_cls(x, c.ctx);
        em_expr_free(x);
        compared++;
        refused += b == "!";
        wide += b.find('Q') != std::string::npos;
        exc += b.find_first_of("dctsj") != std::string::npos;
        if (a != b)
            d.push_back(std::string(c.key) + " " + cell_text(m, c) + ": the pass [" + a + "], the model [" + b + "]");
    }
    for (size_t i = 0; i < d.size() && i < 25; i++)
        FAIL_CHECK(d[i]);
    CHECK(d.empty());
    CHECK(compared > 30000);
    CHECK(refused > 1000);
    CHECK(wide > 1000);
    CHECK(exc > 100);
    em_free(&m);
}

TEST_CASE("exprtyping: the chains of the analysis as the model classes them (TSR)", "[exprtyping][tsr]")
{
    std::vector<std::string> d;

    for (const auto &c : CHAINS)
        for (const auto &s : compare_cls(c.text, c.vars))
            d.push_back(s);
    for (const auto &p : PAIRS)
        for (const auto &c : p)
            for (const auto &s : compare_cls(c.text, c.vars))
                d.push_back(s);
    for (size_t i = 0; i < d.size() && i < 25; i++)
        FAIL_CHECK(d[i]);
    CHECK(d.empty());
}

TEST_CASE("exprtyping: every chain of two operators as the model classes it (TSR)", "[exprtyping][tsr]")
{
    // a OP1 b OP2 c, a OP1 (b OP2 c) and a OP1 -(b OP2 c), the operand kinds
    // and constants of every reading (a point constant exact, not exact,
    // beyond the Quick range; a whole division), under a whole, a Quick and
    // a Float destination and none (the classes differ only there)
    static const char *const ops[] = { "+", "-", "*", "/", " MOD ", " AND ", " LSL ", " LSR ",
                                       "=", "<", "^" };
    static const char *const kinds[] = { "b", "w", "l", "q", "f", "-q", "3", "-8", "40000",
                                         "1.5", "0.1", "-0.1", "30000.3", "(w/d)" };
    // D-059: not every triple of the 14 kinds (2744 per operator pair and
    // shape) but the triples where the rule differs: every combination of a
    // whole number, a Quick and a Float variable, and each other kind
    // (a byte, a Long, the signs, the constants of every reading) in each
    // of the three places with two of those three variables around it
    static const char *const core[] = { "w", "q", "f" };
    std::vector<std::array<const char *, 3>> triples;

    for (const char *a : core)
        for (const char *b : core)
            for (const char *c : core)
                triples.push_back({ a, b, c });
    for (size_t i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
        const char *k = kinds[i];

        if (!std::strcmp(k, "w") || !std::strcmp(k, "q") || !std::strcmp(k, "f"))
            continue;
        triples.push_back({ k, core[i % 3], core[(i + 1) % 3] });
        triples.push_back({ core[(i + 1) % 3], k, core[i % 3] });
        triples.push_back({ core[i % 3], core[(i + 2) % 3], k });
    }
    const char *vars = "b.b=3 w.w=30000 l.l=100000 q=1.5 f.f=2.5 d.w=2";
    const std::vector<enum em_ctx> few = { EM_DL, EM_DQ, EM_DF, EM_PRINT };
    std::vector<std::string> d;
    size_t n = 0;

    for (const char *o1 : ops)
        for (const char *o2 : ops)
            for (const auto &tr : triples) {
                const char *a = tr[0], *b = tr[1], *c = tr[2];

                for (int br = 0; br < 3; br++) {
                    std::string t = br == 1   ? std::string(a) + o1 + "(" + b + o2 + c + ")"
                                    : br == 2 ? std::string(a) + o1 + "-(" + b + o2 + c + ")"
                                              : std::string(a) + o1 + b + o2 + c;
                    for (const auto &s : compare_cls(t, vars, few))
                        d.push_back(s);
                    n++;
                }
            }
    for (size_t i = 0; i < d.size() && i < 40; i++)
        FAIL_CHECK(d[i]);
    INFO(d.size(), " of ", n * few.size());
    CHECK(d.empty());
}

TEST_CASE("exprtyping: the classes and exception places of the spec", "[exprtyping][tsr]")
{
    // the spec delta's scenarios (compiler/expression-types, compiler/
    // warnings): the class of every node and the exceptions that warn
    struct {
        const char *text, *vars;
        unsigned want;
        const char *cls;
        unsigned warn;
    } cases[] = {
        { "w/9", "w.w=200", ET_QUICK, "W B Qd", ETX_DIVFRAC },
        { "4/2", "", ET_QUICK, "B B Qd", ETX_DIVFRAC },        // also with an equal value
        { "w/9", "w.w=200", ET_LONG, "W B L", 0 },
        { "w+v", "w.w=1 v.w=1", ET_NONE, "W W L", 0 },
        { "b+c", "b.b=100 c.b=100", ET_NONE, "B B W", 0 },
        { "-q", "q=1", ET_QUICK, "Q Q", 0 },
        { "1 LSR 7", "", ET_QUICK, "B B Qs", ETX_SHIFTFRAC },
        { "qa+3 LSR 3", "qa=1", ET_QUICK, "Q B B Qs Q", ETX_SHIFTFRAC },
        { "-(1 LSR 7)", "", ET_QUICK, "B B L L", 0 },          // E not through a unary minus
        { "1 LSL 16", "", ET_QUICK, "B B Lj", 0 },            // J of a whole operand: no warning (Q15)
        { "q LSL 2", "q=1", ET_QUICK, "Q B Qj", ETX_SHIFTWRAP },
        { "(v LSL 4)+p", "v.w=1 p=1", ET_QUICK, "W B L Q Q", 0 },
        { "q/100", "q=1", ET_FLOAT, "Q B Ft", ETX_FLOATTOP },
        { "q*0.002", "q=1", ET_FLOAT, "Q F Ft", ETX_FLOATTOP },
        { "q=0.1", "q=1", ET_FLOAT, "Q Q W", 0 },              // D not at a comparison (D2)
        { "-(q/100)", "q=1", ET_FLOAT, "Q B Q Q", 0 },         // D not through a unary minus
        { "q+w/2", "q=1 w.w=1", ET_NONE, "Q W B Qc Q", ETX_DIVQUICK },
        { "q+-(w/2)", "q=1 w.w=1", ET_NONE, "Q W B Qc Q Q", ETX_DIVQUICK },
        { "f+w/2", "f.f=1 w.w=1", ET_NONE, "F W B L F", 0 },
        { "q AND w/2", "q=1 w.w=1", ET_LONG, "Q W B L L", 0 },
        { "q+w/3", "q=1 w.w=1", ET_FLOAT, "Q W B Fd F", ETX_DIVFRAC },
        { "(a/b)/c", "a.w=1 b.w=1 c.w=1", ET_QUICK, "W W Qd W Q", ETX_DIVFRAC },
        { "(7/2=3)", "", ET_QUICK, "B B W B W", 0 },
        { "-8 LSR 1", "", ET_NONE, "B W B L", 0 },    // as a Long (#1244)
        { "NOT q", "q=1", ET_NONE, "Q L", 0 },
        { "0.1", "", ET_QUICK, "F", 0 },
        { "q+0.1", "q=1", ET_QUICK, "Q Q Q", 0 },
        { "l*0.1", "l.l=1", ET_LONG, "L F F", 0 },
        { "l*0.5", "l.l=1", ET_LONG, "L Q Q", 0 },
        { "q+(-0.1)", "q=1", ET_QUICK, "Q Q Q Q", 0 },
        { "q2+30000.3", "q2=1", ET_QUICK, "Q Q Q", 0 },
        { "l AND f", "l.l=1 f.f=1", ET_LONG, "!", 0 },
        { "x LSL 2.0", "x.w=1", ET_WORD, "W Q L", 0 },           // a count with a point a Quick (2026-12-08)
        { "-0.1 LSL 2", "", ET_LONG, "!", 0 },
        { "1.5 LSL 2", "", ET_BYTE, "Q B Q", 0 },
    };

    for (const auto &c : cases) {
        tree t(c.text, c.vars);
        unsigned warn = 0;

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        CHECK(mine_cls(t.root, c.want, &warn) == c.cls);
        CHECK(warn == c.warn);
        for (const auto &s : compare_cls(c.text, c.vars))
            FAIL_CHECK(s);
    }
}

// the types the whole-number operations are computed in after the classes
// (exprtyping_classify, then exprtyping_type: the whole-width rule of task
// 4.1), in post order: "OP:T" for an operation (T its las; "f" the inline
// DIVS.W of two values in the Word range), "neg:T" for a minus sign ("w":
// wider than its operand)
void render_whole(const exprtyping_node *n, std::string &out)
{
    if (exprtyping_isconst(n))
        return;
    if (n->kind == ETN_NEG || n->kind == ETN_NOT)
        render_whole(n->l, out);
    if (n->kind == ETN_BIN) {
        render_whole(n->l, out);
        render_whole(n->r, out);
    }
    if (n->kind != ETN_BIN && n->kind != ETN_NEG)
        return;
    if (!out.empty())
        out += ' ';
    if (n->kind == ETN_NEG) {
        out += std::string("neg:") + tlet(n->t, 0) + (n->wide ? "w" : "");
        return;
    }
    out += std::string(opkey(n->op)) + ":" + tlet(n->o.las, 0) + (n->o.path == ETY_PLAIN && n->o.fast ? "f" : "");
}

std::string mine_whole(exprtyping_node *root, unsigned want)
{
    unsigned w;
    exprtyping_result r;
    std::string out;

    if (exprtyping_classify(root, want, &w) || exprtyping_type(root, want, &r))
        return "!";
    render_whole(root, out);
    return out;
}

TEST_CASE("exprtyping: whole-number operations one step wider (task 4.1)", "[exprtyping][tsr]")
{
    // the spec delta's "A whole-number operation is one step wider than
    // its operands" and "Optimizations keep the value": the Long code
    // where the operand typing's code does not hold the value, the narrow
    // code under a destination that wraps and within a range bound
    struct {
        const char *text, *vars;
        unsigned want;
        const char *code;
    } cases[] = {
        { "w+v", "w.w=1 v.w=1", ET_NONE, "add:L" },              // NPrint w+v: 40000
        { "w+v", "w.w=1 v.w=1", ET_WORD, "add:W" },              // y.w=w+v wraps
        { "w+v", "w.w=1 v.w=1", ET_LONG, "add:L" },
        { "w+v", "w.w=1 v.w=1", ET_QUICK, "add:L" },             // not in 16.16
        { "w+v", "w.w=1 v.w=1", ET_FLOAT, "add:L" },             // whole, then converted (3.1)
        { "b+c", "b.b=1 c.b=1", ET_NONE, "add:B" },              // add.w: now a Word
        { "b+c", "b.b=1 c.b=1", ET_BYTE, "add:B" },
        { "b-c", "b.b=1 c.b=1", ET_NONE, "sub:W" },
        { "b1+b2+b3", "b1.b=1 b2.b=1 b3.b=1", ET_NONE, "add:B add:W" },   // at most 381
        { "b1+b2+b3", "b1.b=1 b2.b=1 b3.b=1", ET_BYTE, "add:B add:W" },
        { "(w+v)/2", "w.w=1 v.w=1", ET_WORD, "add:L div:L" },    // no wrap below a /
        { "(w+v) LSR 1", "w.w=1 v.w=1", ET_WORD, "add:L lsr:L" },
        { "(w+v) LSL 1", "w.w=1 v.w=1", ET_WORD, "add:W lsl:L" },   // the shift as before (4.4)
        { "b+(3 LSL b)", "b.b=1", ET_QUICK, "lsl:B add:L" },       // the shifted constant its own type (3.1)
        { "(b ASR 1)/c", "b.b=1 c.b=1", ET_LONG, "asr:B div:L" },   // no wanted type below a / (3.1)
        { "w/v", "w.w=1 v.w=1", ET_NONE, "div:Lf" },             // -32768 / -1
        { "w/4", "w.w=1", ET_NONE, "div:W" },                    // a divisor of at least 2
        { "(q+1) AND 1", "q=1", ET_QUICK, "add:Q and:L" },       // a 48.16 operand (4.2), rounded down
        { "w/v", "w.w=1 v.w=1", ET_WORD, "div:W" },
        { "b/c", "b.b=1 c.b=1", ET_NONE, "div:W" },
        { "w*v", "w.w=1 v.w=1", ET_NONE, "mul:W" },              // muls.w: the Long
        { "w*v", "w.w=1 v.w=1", ET_FLOAT, "mul:W" },
        { "l*l", "l.l=1", ET_FLOAT, "mul:L" },                   // wraps, not in Float
        { "-w", "w.w=1", ET_NONE, "neg:Lw" },
        { "-w", "w.w=1", ET_WORD, "neg:W" },
        { "-w", "w.w=1", ET_LONG, "neg:Lw" },
        { "-b", "b.b=1", ET_NONE, "neg:Ww" },
        { "-l", "l.l=1", ET_NONE, "neg:L" },
        { "w Mod v", "w.w=1 v.w=1", ET_NONE, "mod:W" },          // Mod keeps its type (4.7)
        { "(w+v) Mod 7", "w.w=1 v.w=1", ET_WORD, "add:L mod:L" },
        { "w+v>0", "w.w=1 v.w=1", ET_NONE, "add:L gt:L" },
        { "(w+v) AND u", "w.w=1 v.w=1 u.w=1", ET_QUICK, "add:L and:L" },
        { "w/9", "w.w=200", ET_QUICK, "div:Q" },                 // the exception (C1) as before
    };

    for (const auto &c : cases) {
        tree t(c.text, c.vars);

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        CHECK(mine_whole(t.root, c.want) == c.code);
    }
}

// the paths of the operations after the classes (task 4.2), in post order:
// "OP:P" for an operation (P its path: 3 48.16, p today's handler of the
// type of its las, 1 16.16, c/x a comparison), "neg:3" for a minus sign in
// 48.16, and the consumer of the value after "=" (s saturated to a Quick,
// f rounded down, z a Quick or a Long at run time, F to a Float, t its
// type, q the 16.16 value)
void render_q48(const exprtyping_node *n, std::string &out)
{
    if (exprtyping_isconst(n))
        return;
    if (n->kind == ETN_NEG || n->kind == ETN_NOT)
        render_q48(n->l, out);
    if (n->kind == ETN_BIN) {
        render_q48(n->l, out);
        render_q48(n->r, out);
    }
    if (n->kind != ETN_BIN && n->kind != ETN_NEG)
        return;
    if (!out.empty())
        out += ' ';
    if (n->kind == ETN_NEG) {
        out += n->fmt == ETF_Q48 ? std::string("neg:3") : std::string("neg:") + tlet(n->t, 0);
        return;
    }
    out += std::string(opkey(n->op)) + ":";
    if (n->o.path == ETY_PLAIN)
        out += tlet(n->o.las, 0);
    else
        out += (char)n->o.path;
}

std::string mine_q48(exprtyping_node *root, unsigned want)
{
    unsigned w;
    exprtyping_result r;
    std::string out;

    if (exprtyping_classify(root, want, &w) || exprtyping_type(root, want, &r))
        return "!";
    render_q48(root, out);
    switch (r.consumer) {
    case ETC_SAT: return out + " =s";
    case ETC_FLOOR: return out + " =f";
    case ETC_FIT: return out + " =z";
    case ETC_TOFLOAT: return out + " =F";
    case ETC_KEEP: return out + " =q";
    case ETC_BOOL: return out + " =c";
    default: return out + " =t";
    }
}

TEST_CASE("exprtyping: every Quick operation in 48.16 (task 4.2)", "[exprtyping][tsr]")
{
    // the spec delta's "An operation with a Quick is computed in 48.16",
    // "The conversion to a Quick saturates", the
    // whole-division exception and C3 (their quotients 48.16), "The top
    // operation under a Float destination runs in Float"
    struct {
        const char *text, *vars;
        unsigned want;
        const char *code;
    } cases[] = {
        { "q+p", "q=1 p=1", ET_QUICK, "add:3 =s" },
        { "q+p", "q=1 p=1", ET_LONG, "add:3 =f" },
        { "q+p", "q=1 p=1", ET_WORD, "add:3 =f" },
        { "q+p", "q=1 p=1", ET_NONE, "add:3 =z" },
        { "q+p", "q=1 p=1", ET_FLOAT, "add:F =t" },                 // D: the top in Float
        { "q*p*r", "q=1 p=1 r=1", ET_QUICK, "mul:3 mul:3 =s" },
        { "q*p*r", "q=1 p=1 r=1", ET_FLOAT, "mul:3 mul:F =t" },     // q*p 48.16, then D
        { "q/2", "q=1", ET_LONG, "div:3 =f" },                       // rounded down, not towards zero
        { "q/2", "q=1", ET_BYTE, "div:3 =f" },
        { "-q", "q=1", ET_QUICK, "neg:3 =s" },
        { "-q", "q=1", ET_NONE, "neg:3 =z" },
        { "-(q/100)", "q=1", ET_FLOAT, "div:3 neg:3 =F" },           // not D: a unary minus
        { "i*300", "i=1", ET_NONE, "mul:3 =z" },
        { "q+20000", "q=1", ET_NONE, "add:3 =z" },
        { "w/9", "w.w=1", ET_QUICK, "div:3 =s" },                    // C1
        { "15-(w/16)", "w.w=1", ET_QUICK, "div:3 sub:3 =s" },
        { "w/9", "w.w=1", ET_FLOAT, "div:F =t" },                    // C1 under a Float
        { "q+w/2", "q=1 w.w=1", ET_NONE, "div:3 add:3 =z" },         // C3
        { "q/100+f", "q=1 f.f=1", ET_FLOAT, "div:3 add:F =t" },      // the 48.16 quotient as a Float
        { "q*p+f", "q=1 p=1 f.f=1", ET_QUICK, "mul:3 add:F =t" },
        { "w+v", "w.w=1 v.w=1", ET_QUICK, "add:L =t" },              // whole, then saturated
        { "q+(w+v)", "q=1 w.w=1 v.w=1", ET_QUICK, "add:L add:3 =s" },   // the whole operand whole
        { "(q+p) AND 1", "q=1 p=1", ET_LONG, "add:3 and:L =f" },    // its Long as it is
        { "q+p>r", "q=1 p=1 r=1", ET_NONE, "add:3 gt:x =c" },
        { "q*0.5", "q=1", ET_LONG, "mul:3 =f" },                     // 0.5 exact: a Quick (3.3)
        { "q*0.1", "q=1", ET_LONG, "mul:3 =f" },                     // 0.1 beside a Quick: a Quick
        { "l*0.5", "l.l=1", ET_LONG, "mul:3 =f" },                   // exact beside a Long: a Quick
        { "l*0.1", "l.l=1", ET_LONG, "mul:F =t" },                   // not exact beside a Long: a Float
        { "q Mod 2", "q=1", ET_QUICK, "mod:1 =q" },                  // both operands exact in 16.16
        { "q AND w/2", "q=1 w.w=1", ET_LONG, "div:L and:L =f" },     // C3 not at a bit operator
        { "q2<w2/2", "q2=1 w2.w=1", ET_NONE, "div:3 lt:x =c" },
        { "q+-(w/2)", "q=1 w.w=1", ET_NONE, "div:3 neg:3 add:3 =z" },
        { "q+w/3", "q=1 w.w=1", ET_FLOAT, "div:F add:F =t" },         // C1 and D
        { "q Mod 2", "q=1", ET_LONG, "mod:1 =f" },                   // the destination does not choose (3.1)
        { "q Mod l", "q=1 l.l=1", ET_QUICK, "mod:3 =s" },            // a Long operand: 48.16
        { "q Mod (w+v)", "q=1 w.w=1 v.w=1", ET_NONE, "add:L mod:3 =z" },  // w+v a Long
        { "q Mod (l<2)", "q=1 l.l=1", ET_NONE, "lt:c mod:1 =q" },    // a comparison a Word
        { "l Mod q", "l.l=1 q=1", ET_FLOAT, "mod:F =t" },            // D: the exact Float Mod (3.1)
        { "b Mod 1.5", "b.b=1", ET_QUICK, "mod:1 =q" },             // no Quick variable in it
    };

    for (const auto &c : cases) {
        tree t(c.text, c.vars);

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        CHECK(mine_q48(t.root, c.want) == c.code);
    }
}

TEST_CASE("exprtyping: the shifts by the classes (task 4.4)", "[exprtyping][tsr]")
{
    // the spec delta's "A shift keeps the type of its left operand", "A
    // shift at the top under a Quick destination", "A left shift at the top
    // under a Quick destination wraps", "Bit operators take whole
    // operands" (a 48.16 operand rounded down): "s" the pass's own shift
    // (48.16), a letter the build's shift in that type (a whole left
    // operand shifted as a Long, #1244)
    struct {
        const char *text, *vars;
        unsigned want;
        const char *code;
    } cases[] = {
        { "q LSL 2", "q=1", ET_LONG, "lsl:s =f" },                  // 48.16, rounded down
        { "q LSL 2", "q=1", ET_NONE, "lsl:s =z" },
        { "q LSL 2", "q=1", ET_QUICK, "lsl:Q =q" },                 // J: the low 32 bits
        { "q LSL 2", "q=1", ET_WORD, "lsl:Q =f" },                  // the low 32 bits reach a Word
        { "q LSR 1", "q=1", ET_LONG, "lsr:Q =f" },                  // on the 16.16 bits
        { "q ASR 1", "q=1", ET_LONG, "asr:Q =f" },                  // a 16.16 operand: exact
        { "(q+p) ASR 1", "q=1 p=1", ET_LONG, "add:3 asr:s =f" },     // a 48.16 operand
        { "(q+p) LSR 1", "q=1 p=1", ET_QUICK, "add:3 lsr:Q =q" },    // its low 32 bits
        { "w LSR 3", "w.w=1", ET_WORD, "lsr:W =t" },                // as a Long (#1244)
        { "b LSR 1", "b.b=1", ET_NONE, "lsr:B =t" },
        { "w ASR 3", "w.w=1", ET_WORD, "asr:W =t" },                // the Long's low bits
        { "w LSL 4", "w.w=1", ET_NONE, "lsl:W =t" },                // as a Long
        { "l LSR 3", "l.l=1", ET_LONG, "lsr:L =t" },
        { "x LSR h", "x.w=1 h=1", ET_NONE, "lsr:W =z" },            // a Quick count rounded down
        { "x LSL h", "x.w=1 h=1", ET_NONE, "lsl:W =z" },
        { "x LSL (q+p)", "x.w=1 q=1 p=1", ET_NONE, "add:3 lsl:W =z" },  // a 48.16 count's whole part
        { "l LSR 3", "l.l=1", ET_QUICK, "lsr:s =s" },               // E of a Long: 48.16
        { "b LSR 3", "b.b=1", ET_QUICK, "lsr:Q =q" },               // E of a Byte: 16.16
        { "(v LSL 4)+p", "v.w=1 p=1", ET_QUICK, "lsl:W add:3 =s" },  // a Long in the sum
        { "-(b LSR 1)", "b.b=1", ET_QUICK, "lsr:B neg:L =t" },       // no E through a unary minus
        { "(q+p) AND 1", "q=1 p=1", ET_QUICK, "add:3 and:L =q" },    // the 48.16 operand rounded down
        { "(q+p) AND 1", "q=1 p=1", ET_NONE, "add:3 and:L =z" },
        { "q ASL 1", "q=1", ET_FLOAT, "asl:s =F" },                 // under a Float: 48.16, its Float
        { "q LSR 1", "q=1", ET_FLOAT, "lsr:Q =t" },                 // the 16.16 shift, converted
        { "b LSR 1", "b.b=1", ET_FLOAT, "lsr:B =t" },               // the whole result converted
        { "(q LSL 1)+f", "q=1 f.f=1", ET_FLOAT, "lsl:s add:F =t" },  // the 48.16 shift as a Float
        { "f LSR 1", "f.f=1", ET_FLOAT, "!" },                      // a Float left operand refused
        { "1.5 LSL b", "b.b=1", ET_FLOAT, "lsl:s =F" },             // a constant with a point a Quick (2026-12-08)
    };

    for (const auto &c : cases) {
        tree t(c.text, c.vars);

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        CHECK(mine_q48(t.root, c.want) == c.code);
    }
}

// the typing of the operations after the classes (render) and the consumer
// of the value after "=" (as mine_q48)
std::string mine_cmp(exprtyping_node *root, unsigned want)
{
    unsigned w;
    exprtyping_result r;
    std::string out;

    if (exprtyping_classify(root, want, &w) || exprtyping_type(root, want, &r))
        return "!";
    render(root, out);
    return out + (r.consumer == ETC_BOOL ? " =c" : " =t");
}

TEST_CASE("exprtyping: the comparisons by the classes (task 4.6)", "[exprtyping][tsr]")
{
    // the spec delta's "Comparisons compare the full value": each operand
    // by its own class, no destination reaching it (D2: not D at a
    // comparison; C1 not through it), compared exactly ("x": a 48.16 side,
    // "~", against the other in its own format; a Long against a Quick) or
    // in the wider type ("c"); a whole operand beside a Float is the whole
    // value converted (its Float code only where it is exact: the whole
    // quotient l/3 a Long), the result a Word (Q5)
    struct {
        const char *text, *vars;
        unsigned want;
        const char *code;
    } cases[] = {
        { "l/3>3.2", "l.l=1", ET_LONG, "div L>L k>L p L;gt L>F k>F c W; =t" },     // 3, not 3.3333
        { "l/3>3.2", "l.l=1", ET_FLOAT, "div L>L k>L p L;gt L>F k>F c W; =t" },    // no C1, no D
        { "l/3>3.2", "l.l=1", ET_QUICK, "div L>L k>L p L;gt L>F k>F c W; =t" },
        { "l/3>3.2", "l.l=1", ET_NONE, "div L>L k>L p L;gt L>F k>F c W; =t" },
        { "l/3.0>3.2", "l.l=1", ET_LONG, "div L>~ k>~ 3 L;gt Q>~ k>k x W; =c" },   // 3.0 exact, 3.2 beside it (3.3)
        { "q+q>40000", "q=1", ET_NONE, "add Q>~ Q>~ 3 L;gt Q>~ k>k x W; =c" },     // 48.16, exact
        { "q+q>40000", "q=1", ET_LONG, "add Q>~ Q>~ 3 L;gt Q>~ k>k x W; =c" },
        { "l/3>f/3", "l.l=1 f.f=1", ET_LONG, "div L>L k>L p L;div F>F k>F p F;gt L>F F>F c W; =t" },
        { "w+v>f", "w.w=1 v.w=1 f.f=1", ET_LONG, "add W>L W>L p L;gt L>F F>F c W; =t" },  // the whole sum, then to Float (3.1)
        { "l*l>f", "l.l=1 f.f=1", ET_LONG, "mul L>L L>L p L;gt L>F F>F c W; =t" },        // the Long's wrap
        { "p+p=f", "p=1 f.f=1", ET_LONG, "add Q>~ Q>~ 3 L;eq F>F F>F c W; =t" },   // the 48.16 sum as a Float
        { "l>q", "l.l=1 q=1", ET_LONG, "gt L>L Q>Q x W; =c" },                      // a Long against a Quick
        { "q<w/2", "q=1 w.w=1", ET_LONG, "div W>~ k>~ 3 L;lt Q>Q Q>~ x W; =c" },    // C3
        { "w/2<1.5", "w.w=1", ET_LONG, "div W>~ k>~ 3 L;lt Q>~ k>k x W; =c" },      // C3 beside the Quick 1.5
        { "w+v>c", "w.w=1 v.w=1 c.w=1", ET_WORD, "add W>L W>L p L;gt L>L W>L c W; =t" },  // a Long sum
        { "b+c>150", "b.b=1 c.b=1", ET_NONE, "add B>B B>B p W;gt W>W k>W c W; =t" },  // by its operands, not a Long (3.1)
        { "0.1+3=q", "q=1", ET_NONE, "eq k>F Q>F c W; =t" },        // 3.1 of Float class: compared in Float (3.1)
        { "q+f+(Not b)", "q=1 f.f=1 b.b=1", ET_QUICK, "add Q>F F>F p F;add F>F B>F p F; =t" },  // as under a Float (3.1)
    };

    for (const auto &c : cases) {
        tree t(c.text, c.vars);

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        CHECK(mine_cmp(t.root, c.want) == c.code);
    }
}

TEST_CASE("exprtyping: a constant with a point is judged on its written value (task 3.3)", "[exprtyping][tsr]")
{
    // blitz2 gives a literal with a point its FFP value as num/den and marks
    // inexact when the written value is not exact in 16.16: 13333.2's FFP
    // value 13653197/1024 is, the written value is not (a Float beside the
    // whole l/3); the same value unmarked is a Quick
    tree t("l/3>13333.2", "l.l=1");
    unsigned warn = 0;

    REQUIRE(t.root);
    REQUIRE(t.root->r->kind == ETN_CONST);
    t.root->r->num = 13653197;
    t.root->r->den = 1024;
    CHECK(exprtyping_classify(t.root, ET_NONE, &warn) == 0);
    CHECK(t.root->r->cls == ET_QUICK);
    t.root->r->inexact = 1;
    CHECK(exprtyping_classify(t.root, ET_NONE, &warn) == 0);
    CHECK(t.root->r->cls == ET_FLOAT);
    CHECK(mine_cmp(t.root, ET_NONE) == "div L>L k>L p L;gt L>F k>F c W; =t");
}

TEST_CASE("exprtyping: Pi is a Float beside a Quick (single-expression-emitter task 2.6)", "[exprtyping][tsr]")
{
    // blitz2 gives Pi its FFP value $C90FDA42 (6588397/2^21) as a constant
    // with a point and marks it flt: a constant with a point beside the
    // Quick q is a Quick, Pi stays a Float and makes the product a Float
    tree t("q*3.14", "q.q=1");
    unsigned warn = 0;

    REQUIRE(t.root);
    REQUIRE(t.root->r->kind == ETN_CONST);
    t.root->r->num = 6588397;
    t.root->r->den = 2097152;
    t.root->r->inexact = 1;
    CHECK(exprtyping_classify(t.root, ET_NONE, &warn) == 0);
    CHECK(t.root->r->cls == ET_QUICK);
    CHECK(t.root->cls == ET_QUICK);
    t.root->r->flt = 1;
    CHECK(exprtyping_classify(t.root, ET_NONE, &warn) == 0);
    CHECK(t.root->r->cls == ET_FLOAT);
    CHECK(t.root->cls == ET_FLOAT);
}

// ------------------------- the fold by the classes (TSR, task 3.4)

namespace {

// the exact decimal text of num/den (den > 0): exact for a denominator of
// twos and fives (every 48.16 value), else 26 digits in all (the model's
// reading of a value text)
std::string decimal(int64_t num, int64_t den)
{
    std::string s = num < 0 ? "-" : "";
    unsigned __int128 n = num < 0 ? (unsigned __int128)0 - (unsigned __int128)num : (unsigned __int128)num;
    unsigned __int128 d = (unsigned __int128)den;
    unsigned __int128 w = n / d;
    std::string whole;

    n %= d;
    do {
        whole.insert(whole.begin(), (char)('0' + (int)(w % 10)));
        w /= 10;
    } while (w);
    s += whole;
    if (n) {
        s += '.';
        for (int i = 0; i < 26 - (int)whole.size() && n; i++) {
            n *= 10;
            s += (char)('0' + (int)(n / d));
            n %= d;
        }
    }
    return s;
}

char cls_letter(unsigned cls)
{
    return "?bwlqf"[cls <= ET_FLOAT ? cls : 0];
}

// one operand of the constant form: its text in the constant form (a
// negative value a minus sign before the literal, in brackets) and its
// variable's name
struct fold_operand {
    std::string value;          // the value's text, a decimal number
    std::string name;
};

bool fold_numeric(const std::string &v)
{
    size_t i = v[0] == '-' ? 1 : 0;

    if (i >= v.size())
        return false;
    for (; i < v.size(); i++)
        if (!((v[i] >= '0' && v[i] <= '9') || v[i] == '.'))
            return false;
    return true;
}

std::string fold_const(const fold_operand &o)
{
    return o.value[0] == '-' ? "(-" + o.value.substr(1) + ")" : o.value;
}

std::string fold_var(const fold_operand &o)
{
    return o.value[0] == '-' ? "(-" + o.name + ")" : o.name;
}

// the literal of an operand of the constant form's tree (below its minus sign)
const exprtyping_node *fold_leaf(const exprtyping_node *n)
{
    while (n->kind == ETN_NEG)
        n = n->l;
    return n;
}

struct fold_count {
    size_t compared = 0, skipped = 0;
};

// a literal with a point as blitz2 holds it: its FFP value (24 bits of
// mantissa, rounded to nearest; p5elemdone's num/den is the FFP value)
void fold_ffp(exprtyping_node *n)
{
    if (n->kind == ETN_BIN) {
        fold_ffp(n->l);
        fold_ffp(n->r);
        return;
    }
    if (n->kind == ETN_NEG || n->kind == ETN_NOT) {
        fold_ffp(n->l);
        return;
    }
    if (n->kind != ETN_CONST || !n->point || !n->num)
        return;
    __int128 num = n->num, den = n->den;
    int k = 0;              // the value is m / 2^k

    // the written value not exact in 16.16 (p5elemdone's inexact) and
    // cut down to 1/65536, its value in Quick class (#1250)
    n->inexact = (unsigned char)((num * 65536) % den != 0);
    n->q = (int64_t)(num * 65536 / den);
    n->qset = 1;

    while (num * 2 < den * ((__int128)1 << 24)) {   // below 2^23 * 2^-k: one bit more
        num *= 2;
        k++;
    }
    while (num >= den * ((__int128)1 << 24)) {
        den *= 2;
        k--;
    }
    __int128 m = (num * 2 + den) / (den * 2);      // rounded, half up
    if (m == (__int128)1 << 24) {
        m >>= 1;
        k--;
    }
    while (k > 0 && !(m & 1)) {
        m >>= 1;
        k--;
    }
    n->num = (int64_t)(k < 0 ? m << -k : m);
    n->den = k > 0 ? (int64_t)1 << k : 1;
}

// the constant form "L OP R" (or "-L") of the operands under ctx folded by
// the classes (exprtyping_constvalue after exprtyping_classify), the value
// taken as the model takes a variable of the root's class that holds it,
// against the model's value of the variable form (each constant a
// variable of its class: a whole constant of its smallest type, a constant
// with a point a Quick or a Float as the classes read it): "" or the
// difference
std::string fold_compare(const char *op, const fold_operand *l, const fold_operand *r, enum em_ctx ctx,
                         fold_count &n)
{
    unsigned want = want_of(ctx), warn;
    std::string ctext = r ? fold_const(*l) + " " + op + " " + fold_const(*r) : "-" + fold_const(*l);
    tree t(ctext, "");
    int64_t num, den;

    // a constant divisor 0 is the compile error "Division by Zero" (#1044);
    // the variable form divides by a run-time 0 (its value: the originals')
    if (r && (!std::strcmp(op, "/") || !std::strcmp(op, "MOD")) && std::strtod(r->value.c_str(), nullptr) == 0) {
        n.skipped++;
        return "";
    }
    if (t.root)
        fold_ffp(t.root);
    if (!t.root || exprtyping_classify(t.root, want, &warn) || !exprtyping_isconst(t.root)
        || exprtyping_constvalue(t.root, &num, &den)) {
        n.skipped++;
        return "";
    }
    // a shift of a constant with a point is not folded (the shifted
    // constant is a Quick); a Float keeps the build's FFP fold (the code
    // run, so its value is the variable form's; the classes' exact value
    // is not rounded to FFP after each operation)
    if ((t.root->kind == ETN_BIN && t.root->op >= ETO_LSL && t.root->op <= ETO_ASR && fold_leaf(t.root->l)->point)
        || t.root->cls == ET_FLOAT) {
        n.skipped++;
        return "";
    }
    // the variable form: each literal a variable of its class holding the
    // value the class reads (a Quick the written value cut down, #1250); a
    // 48.16 constant beyond the Quick range has no variable form
    auto qval = [](const exprtyping_node *k) {
        return k->qset ? k->q : (int64_t)((__int128)k->num * 65536 / k->den);
    };
    auto readv = [&qval](const exprtyping_node *k) {
        if (k->cls == ET_QUICK)
            return decimal(qval(k), 65536);
        return decimal(k->num, k->den);
    };
    auto novar = [&qval](const exprtyping_node *k) {
        return k->cls == ET_QUICK && (qval(k) > INT32_MAX || qval(k) < INT32_MIN);
    };
    const exprtyping_node *lk = fold_leaf(t.root->l);

    if (novar(lk) || (r && novar(fold_leaf(t.root->r)))) {
        n.skipped++;
        return "";
    }
    std::string vtext = r ? fold_var(*l) + " " + op + " " + fold_var(*r) : "-" + fold_var(*l);
    std::string vars = l->name + "." + cls_letter(lk->cls) + "=" + readv(lk);
    if (r) {
        const exprtyping_node *rk = fold_leaf(t.root->r);

        vars += " " + r->name + "." + cls_letter(rk->cls) + "=" + readv(rk);
    }
    // the folded value in a variable of the root's class
    std::string ftext = "z", fvars;
    unsigned cls = t.root->cls;

    if (cls >= ET_BYTE && cls <= ET_LONG) {
        fvars = std::string("z.") + cls_letter(cls) + "=" + decimal(num, den);
        if (t.root->exc & ETX_SHIFTWRAP)
            ftext = "z LSL 0";      // J: the left shift at the top converts wrapped
    } else if (cls == ET_QUICK) {
        __int128 q = (__int128)num * 65536 / den;

        if ((__int128)num * 65536 % den) {
            n.skipped++;
            return "";
        }
        if (q >= INT32_MIN && q <= INT32_MAX)
            fvars = "z.q=" + decimal(num, den);
        else if (q >= 2 * (__int128)INT32_MIN && q <= 2 * (__int128)INT32_MAX) {
            // beyond 32 bits: the sum of two Quicks, in 48.16; a + or - or a
            // minus sign at the top wraps to a Quick as the sum does (H(a)),
            // any other root saturates (times 1: a product)
            int64_t a = (int64_t)(q / 2), b = (int64_t)(q - a);
            bool chain = t.root->kind == ETN_NEG
                         || (t.root->kind == ETN_BIN && (t.root->op == ETO_ADD || t.root->op == ETO_SUB));

            ftext = chain ? "z+y" : "(z+y)*1";
            fvars = "z.q=" + decimal(a, 65536) + " y.q=" + decimal(b, 65536);
        } else {
            n.skipped++;
            return "";
        }
    } else
        fvars = "z.f=" + decimal(num, den);
    struct em_expr *vx = nullptr, *fx = nullptr;
    char *err = nullptr;
    em_exprval vv, fv;

    if (em_expr_parse(vtext.c_str(), vars.c_str(), &vx, &err) || em_expr_parse(ftext.c_str(), fvars.c_str(), &fx, &err)) {
        std::string e = ctext + ": not parsed (" + (err ? err : "") + ") [" + vars + "] [" + fvars + "]";

        std::free(err);
        em_expr_free(vx);
        return e;
    }
    em_expr_eval(vx, ctx, TSR, &vv);
    em_expr_eval(fx, ctx, TSR, &fv);
    em_expr_free(vx);
    em_expr_free(fx);
    if (vv.v.text[0] == '!' || vv.v.text[0] == '?') {
        n.skipped++;
        return "";
    }
    n.compared++;
    if (!std::strcmp(vv.v.text, fv.v.text))
        return "";
    return ctext + " " + em_ctx_name(ctx) + ": folded " + decimal(num, den) + " (" + cls_letter(cls) + ") gives "
           + fv.v.text + ", the variable form " + vtext + " (" + vars + ") " + vv.v.text;
}

const enum em_ctx FOLD_CONTEXTS[] = { EM_DB, EM_DW, EM_DL, EM_DQ, EM_DF, EM_PL, EM_PW, EM_PQ, EM_PF, EM_IF, EM_PRINT };

} // namespace

TEST_CASE("exprtyping: every cell's constant form folds to its variable form (TSR, task 3.4)", "[exprtyping][tsr]")
{
    // every cell of the matrix with each operand (a variable or a
    // constant) written as a constant of its set's value; a Float result
    // is compared as the model takes a Float variable of the exact value
    // (the fold keeps the FFP fold of before: exact, rounded where the
    // code takes it)
    std::string text = readfile(EXPRMATRIX_TXT);
    em_matrix m{};
    char *errors = nullptr;
    fold_count n;
    std::vector<std::string> d;

    REQUIRE(em_parse(text.data(), text.size(), EXPRMATRIX_TXT, &m, &errors) == 0);
    for (size_t i = 0; i < m.ncells; i++) {
        const em_cell &c = m.cells[i];
        const em_set &s = m.sets[c.set];
        bool count = c.op == EM_POW || (c.op >= EM_LSL && c.op <= EM_ASR);

        if (c.ctx == EM_I1 || c.ctx == EM_I2 || c.op == EM_NOT || c.op == EM_POW || c.left == EM_S || c.right == EM_S
            || !s.value[c.left] || (c.right >= 0 && !(count ? s.count[c.right] : s.value[c.right]))) {
            n.skipped++;
            continue;
        }
        fold_operand l{ s.value[c.left], "v" }, r{ c.right >= 0 ? (count ? s.count[c.right] : s.value[c.right]) : "",
                                                    "u" };
        if (!fold_numeric(l.value) || (c.right >= 0 && !fold_numeric(r.value))) {
            n.skipped++;
            continue;
        }
        std::string e = fold_compare(em_op_text(c.op), &l, c.right >= 0 ? &r : nullptr, c.ctx, n);
        if (!e.empty())
            d.push_back(std::string(c.key) + " " + e);
    }
    for (size_t i = 0; i < d.size() && i < 25; i++)
        FAIL_CHECK(d[i]);
    CHECK(d.empty());
    CHECK(n.compared > 5000);
    em_free(&m);
}

TEST_CASE("exprtyping: constants of every class fold to their variable form (TSR, task 3.4)", "[exprtyping][tsr]")
{
    // every binary operator of the matrix on pairs of constants of every
    // class (whole constants of each width, with a sign, fractions exact
    // in 16.16 and not, beyond the Quick range) in every context
    static const char *const ops[] = { "+", "-", "*", "/", "MOD", "AND", "OR", "EOR", "LSL", "LSR", "ASL", "ASR",
                                       "=", "<>", "<", "<=", ">", ">=" };
    // D-059: a spread of the constants (the whole numbers of every width and
    // sign, the points exact, not exact, below 1 and beyond a Word), every
    // pair of them with every operator
    static const char *const k[] = { "3", "-8", "127", "200", "32767", "-32768", "40000", "-100000", "2147483647",
                                     "1.25", "-0.1", "1.3", "-5.25", "0.5", "30000.3", "40000.5", "0" };
    fold_count n;
    std::vector<std::string> d;

    for (const char *o : ops)
        for (const char *a : k)
            for (const char *b : k)
                for (enum em_ctx ctx : FOLD_CONTEXTS) {
                    fold_operand l{ a, "v" }, r{ b, "u" };
                    std::string e = fold_compare(o, &l, &r, ctx, n);

                    if (!e.empty())
                        d.push_back(e);
                }
    for (const char *a : k)
        for (enum em_ctx ctx : FOLD_CONTEXTS) {
            fold_operand l{ a, "v" };
            std::string e = fold_compare("-", &l, nullptr, ctx, n);

            if (!e.empty())
                d.push_back(e);
        }
    for (size_t i = 0; i < d.size() && i < 25; i++)
        FAIL_CHECK(d[i]);
    CHECK(d.empty());
    CHECK(n.compared > 30000);
}

TEST_CASE("exprtyping: the issues' constant expressions fold to their variable form (task 3.4)", "[exprtyping][tsr]")
{
    // the value of the constant form (exprtyping_constvalue of the classed
    // tree, before the conversion to the destination) for the cases of
    // #1225, #1229, #1230, #1233 and #1236: the value of its variable form
    struct fcase {
        const char *expr;
        unsigned want;
        int64_t num, den;
    };
    static const fcase cases[] = {
        { "1-1.25/3", ET_LONG, 19115, 32768 },      // #1225: 1-27306/65536 (Q1), 0 under a Long
        { "(7/-3) MOD 3", ET_LONG, 1, 1 },          // #1229: the whole quotient -2
        { "100 MOD (7/3)", ET_LONG, 0, 1 },         // #1229
        { "(7/-3) MOD 3", ET_QUICK, 1, 1 },         // #1229: the exception does not reach through Mod
        { "(0.1=0.1)", ET_QUICK, -1, 1 },           // #1230: both a Float
        { "(1.3<1.3)", ET_QUICK, 0, 1 },            // #1230
        { "(-8 ASR 40)", ET_NONE, -1, 1 },          // #1233: the count modulo 64, ASR of a negative -1
        { "(-8 LSR 1)", ET_NONE, 2147483644, 1 },   // #1244: -8 a Word, LSR as a Long
        { "(-8 LSR 40)", ET_NONE, 0, 1 },           // #1233
        { "3 LSR 3", ET_NONE, 0, 1 },               // #1236: the whole shift
        { "3 LSR 3", ET_QUICK, 3, 8 },              // #1236: the shift exception
        { "-(1 LSR 7)", ET_QUICK, 0, 1 },           // not through a unary minus
        { "20000+20000", ET_NONE, 40000, 1 },       // a Word sum a Long
        { "1.5 LSL 2", ET_BYTE, 6, 1 },             // a shifted constant with a point: its Quick variable's
        { "(1.5 LSL 2)+3", ET_LONG, 9, 1 },         // folded up to the root
        { "1.5 LSR 1", ET_QUICK, 3, 4 },
    };

    for (const auto &c : cases) {
        tree t(c.expr, "");
        unsigned warn;
        int64_t num, den;

        REQUIRE(t.root);
        REQUIRE(exprtyping_classify(t.root, c.want, &warn) == 0);
        REQUIRE(exprtyping_constvalue(t.root, &num, &den) == 0);
        if (num != c.num || den != c.den)
            FAIL_CHECK(std::string(c.expr) + ": " + std::to_string(num) + "/" + std::to_string(den));
    }
}

TEST_CASE("exprtyping: a run of an even number of minus signs keeps its operand's value", "[exprtyping][tsr]")
{
    // blitz2 builds a run of minus signs as one NEG node (negate: - -1.5
    // one node over 1.5, even); this parser builds one node per sign, so
    // the run is the parsed node with its flag even set (the NEG at the
    // root, or the left operand's)
    struct ecase {
        const char *expr;
        int left;               // the NEG is the root's left operand
        unsigned want;
        int64_t num, den;
    };
    static const ecase cases[] = {
        { "-1.5", 0, ET_LONG, 3, 2 },       // - -1.5 under a Long (rounded down: 1)
        { "-1.5", 0, ET_NONE, 3, 2 },       // NPrint - -1.5
        { "-1.5", 0, ET_WORD, 3, 2 },
        { "-1.5", 0, ET_QUICK, 3, 2 },
        { "-1.5", 0, ET_FLOAT, 3, 2 },
        { "-128", 0, ET_NONE, 128, 1 },     // - -128: 128 a Word, the run a Long
        { "-1.25*2", 1, ET_LONG, 5, 2 },    // - -1.25*2
    };

    for (const auto &c : cases) {
        tree t(c.expr, "");
        unsigned warn;
        int64_t num, den;

        REQUIRE(t.root);
        exprtyping_node *neg = c.left ? t.root->l : t.root;
        REQUIRE(neg->kind == ETN_NEG);
        neg->even = 1;
        REQUIRE(exprtyping_classify(t.root, c.want, &warn) == 0);
        REQUIRE(exprtyping_constvalue(t.root, &num, &den) == 0);
        if (num != c.num || den != c.den)
            FAIL_CHECK(std::string("- ") + c.expr + ": " + std::to_string(num) + "/" + std::to_string(den));
    }
}

TEST_CASE("exprtyping: the pass ends on every cell of the matrix under the classes", "[exprtyping][tsr]")
{
    std::string text = readfile(EXPRMATRIX_TXT);
    em_matrix m{};
    char *errors = nullptr;
    size_t n = 0;

    REQUIRE(em_parse(text.data(), text.size(), EXPRMATRIX_TXT, &m, &errors) == 0);
    for (size_t i = 0; i < m.ncells; i++) {
        const em_cell &c = m.cells[i];
        tree t(cell_text(m, c), CELLVARS);

        if (!t.root)
            continue;
        mine_q48(t.root, want_of(c.ctx));
        n++;
    }
    CHECK(n > 30000);
    em_free(&m);
}

// the expressions of the CD (task 1.3's dump cd.cases, one per line: "ID
// CONTEXT EXPRESSION VARIABLES" separated by tabs; derived from the CD's
// sources and so not in the repository): every one in every context, when
// the environment names the file (EXPRTYPING_CD_CASES)
TEST_CASE("exprtyping: the expressions of the CD as the model classes them (TSR)", "[exprtyping][tsr][cd]")
{
    const char *path = std::getenv("EXPRTYPING_CD_CASES");
    std::set<std::string> seen;
    std::vector<std::string> d;
    size_t n = 0;

    if (!path || !*path)
        return;
    std::ifstream f(path);
    REQUIRE(f.good());
    std::string line;
    while (std::getline(f, line)) {
        std::vector<std::string> col;
        std::istringstream ls(line);
        std::string c;

        while (std::getline(ls, c, '\t'))
            col.push_back(c);
        if (col.size() < 3)
            continue;
        std::string vars = col.size() > 3 ? col[3] : "";
        if (!seen.insert(col[2] + "|" + vars).second)
            continue;
        tree t(col[2], vars);
        struct em_expr *x = nullptr;
        char *err = nullptr;
        if (!t.root || em_expr_parse(col[2].c_str(), vars.c_str(), &x, &err)) {
            std::free(err);
            em_expr_free(x);
            continue; // a form the trees of this test do not read
        }
        em_expr_free(x);
        n++;
        for (const auto &s : compare_cls(col[2], vars))
            d.push_back(s);
    }
    for (size_t i = 0; i < d.size() && i < 40; i++)
        FAIL_CHECK(d[i]);
    INFO(d.size(), " differences in ", n, " expressions");
    CHECK(d.empty());
    CHECK(n > 1000);
}

TEST_CASE("exprtyping: the fast path of a 48.16 operation", "[exprtyping][tsr]")
{
    // an operation is on the fast path when both operands are narrow: the
    // largest values of their formats are narrow by exprarith's test
    auto widest = [](const exprtyping_node *n) -> int64_t {
        if (exprtyping_isconst(n)) {
            // the folded values of these tests are whole constants or n.5
            const exprtyping_node *k = n->kind == ETN_NEG ? n->l : n;
            int64_t v = k->num * 65536 / k->den;
            return n->kind == ETN_NEG ? -v : v;
        }
        if (n->fmt == ETF_Q48)
            return exprarith_whole_q48(INT32_MAX);
        if (n->fmt == ETF_Q16 || n->t == ET_QUICK)
            return exprarith_q16_q48(INT32_MIN);
        switch (n->t) {
        case ET_BYTE: return exprarith_whole_q48(-128);
        case ET_WORD: return exprarith_whole_q48(-32768);
        default: return exprarith_whole_q48(INT32_MAX);
        }
    };
    size_t fast = 0, slow = 0;
    static const chain cases[] = {
        { "l*q", "l.l=3 q=1.5" },     { "w*q", "w.w=3 q=1.5" },       { "l+q+p", "l.l=3 q=1.5 p=1" },
        { "q*q2*l", "q=1 q2=1 l.l=1" }, { "b+q", "b.b=1 q=1" },        { "q*40000", "q=1" },
        { "(a>b)*q", "a=1 b=2 q=1" },  { "q/2", "q=1" },               { "100000+q", "q=1" },
    };

    for (const auto &c : cases)
        for (unsigned want : { ET_LONG, ET_WORD, ET_QUICK, ET_NONE }) {
            tree t(c.text, c.vars);
            exprtyping_result r;
            unsigned w;

            REQUIRE(t.root);
            if (exprtyping_classify(t.root, want, &w) || exprtyping_type(t.root, want, &r))
                continue;
            for (const auto &n : t.nodes) {
                if (n.kind != ETN_BIN || !n.typed || n.o.path != ETY_Q48)
                    continue;
                bool narrow = exprarith_narrow(widest(n.l)) && exprarith_narrow(widest(n.r));

                INFO(c.text, " ", want);
                CHECK((n.o.fast != 0) == narrow);
                (n.o.fast ? fast : slow)++;
            }
        }
    CHECK(fast > 0);
    CHECK(slow > 0);
}

TEST_CASE("exprtyping: Mod is the floor Mod", "[exprtyping][tsr]")
{
    // #1197 (task 4.7 of type-system-rework, "Q2 Floor"): a - b*floor(a/b),
    // the remainder with the divisor's sign, whole and with fractions
    // (today's rule: 1, -4, -4, 1, -2)
    struct {
        const char *text;
        int64_t num, den;
    } cases[] = {
        { "7 MOD -3", -2, 1 }, { "-7 MOD -3", -1, 1 }, { "-7 MOD 3", 2, 1 }, { "-6 MOD -3", 0, 1 },
        { "-5.25 MOD -2", -5, 4 }, { "5.25 MOD -2", -3, 4 }, { "-5.25 MOD 2", 3, 4 }, { "1000 MOD -1.5", -1, 2 },
    };

    for (const auto &c : cases) {
        tree t(c.text, "");
        int64_t num = 0, den = 0;
        unsigned w;

        INFO(c.text);
        REQUIRE(t.root);
        REQUIRE(exprtyping_classify(t.root, ET_LONG, &w) == 0);
        CHECK(!exprtyping_constvalue(t.root, &num, &den));
        CHECK(num == c.num);
        CHECK(den == c.den);
    }
}

TEST_CASE("exprtyping: what the classes refuse is refused, point constants as Quick variables", "[exprtyping][tsr]")
{
    // the user's decisions of 2026-11-29 (type-system-rework 3.1/3.2): Q-A,
    // what the classes refuse is refused (a constant with a point that is
    // a Float by the classes at a bit operator, NOT, a shift or as its
    // count, a Float variable); Q-B (a1), a bit operator or shift of whole
    // constants under a Float destination compiles like its variable form.
    // The decision of 2026-12-08 ("Wie Quick-Variable"): a constant with a
    // point that is a Quick, or a constant expression with a fraction, as a
    // shift count or bit operand is the Quick variable of its value, also
    // under a Float destination, and so is a count with such a constant
    // inside (q LSR (1.5*q): "Ja, Quick, zur Laufzeit abgerundet")
    struct {
        const char *text;
        unsigned want;
        bool refused;
    } cases[] = {
        { "w AND 30000.3", ET_BYTE, true },        { "NOT 0.1", ET_LONG, true },
        { "0.1 LSL 2", ET_BYTE, true },            { "b AND 0.1", ET_LONG, true },
        { "0.1 LSL b", ET_NONE, true },            { "b LSL 0.1", ET_NONE, true },
        { "l AND f", ET_FLOAT, true },             { "3 AND 3", ET_FLOAT, false },
        { "3 LSL 2", ET_FLOAT, false },            { "b AND 1", ET_FLOAT, false },
        { "l ASR (3/1.5)", ET_LONG, false },       { "l LSL -(40000=1.5)", ET_LONG, false },
        { "3 LSL 2.5", ET_QUICK, false },          { "l ASR (3/2.0)", ET_LONG, false },
        { "3 LSL (1.5 MOD 3)", ET_WORD, false },   { "l ASR 2.0", ET_LONG, false },
        { "b LSL 1.5", ET_NONE, false },           { "1.5 LSL 2", ET_FLOAT, false },
        { "1.5 AND b", ET_FLOAT, false },          { "q AND 1.5", ET_FLOAT, false },
        { "NOT 1.5", ET_FLOAT, false },            { "1.5 LSL b", ET_FLOAT, false },
        { "b LSR 1.5", ET_FLOAT, false },          { "l ASR (3/2.0)", ET_FLOAT, false },
        { "w AND (q+0.5)", ET_FLOAT, false },      { "q LSR (1.5*q)", ET_FLOAT, false },
        { "b BITSET 1.5", ET_FLOAT, false },       { "1.5 BITTST b", ET_BYTE, false },
    };

    for (const auto &c : cases) {
        tree t(c.text, "b.b=3 w.w=5 l.l=100000 q=1.5 f.f=1.5");
        exprtyping_result r;
        unsigned w;

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        bool refused = exprtyping_classify(t.root, c.want, &w) != 0;
        refused = exprtyping_type(t.root, c.want, &r) != 0 || refused;
        CHECK(refused == c.refused);
    }
    // the value: 3 AND 3 and 3 LSL 2 under a Float destination are the
    // Floats 3.0 and 12.0 (the constant read in Float); the count (3/1.5)
    // is 2
    for (const char *text : { "3 AND 3", "3 LSL 2" }) {
        tree t(text, "");
        exprtyping_result r;
        unsigned w;
        int64_t num, den;

        REQUIRE(exprtyping_classify(t.root, ET_FLOAT, &w) == 0);
        REQUIRE(exprtyping_type(t.root, ET_FLOAT, &r) == 0);
        CHECK(r.t == ET_FLOAT);
        CHECK(!exprtyping_constvalue(t.root, &num, &den));
        CHECK(num == (text[2] == 'A' ? 3 : 12));
        CHECK(den == 1);
    }
}

// exprtyping_constfrac (the warning constfrac; spec delta compiler/
// warnings, "A fraction cut from a constant warns"; the user's decisions of
// 2026-12-08: "Wie Quick-Variable. ABER: Wenn der Nachkommateil nicht 0
// ist, dann soll eine Warnung ausgegeben werden", "Nur wo etwas wegfällt",
// "Ja, auch Ausdrücke"): a constant with a fraction cut as a bit operand,
// a bit number or a shift count warns; a fraction of 0, the shifted
// operand, a comparison's operands and a value known only at run time do
// not
TEST_CASE("exprtyping: a fraction cut from a constant", "[exprtyping][tsr]")
{
    struct {
        const char *text;
        unsigned want;
        int warns;
    } cases[] = {
        { "b LSL 1.5", ET_LONG, 1 },        { "b AND 2.5", ET_LONG, 1 },       { "3 LSL 2.5", ET_QUICK, 1 },
        { "l ASR (3/2.0)", ET_LONG, 1 },    { "w AND 1.5", ET_FLOAT, 1 },      { "NOT 1.5", ET_FLOAT, 1 },
        { "1.5 AND 3", ET_BYTE, 1 },        { "(1.5 AND 3)+b", ET_LONG, 1 },   { "b AND -1.5", ET_LONG, 1 },
        { "w OR 2.5", ET_WORD, 1 },         { "2.5 EOR l", ET_LONG, 1 },       { "b & 1.5", ET_LONG, 1 },
        { "b BITSET 1.5", ET_BYTE, 1 },     { "1.5 BITSET 1", ET_BYTE, 1 },    { "b BITTST 2.5", ET_NONE, 1 },
        { "b BITCLR 2.5", ET_BYTE, 1 },     { "b BITCHG 1.5", ET_BYTE, 1 },    { "l ASR (3/2.0)", ET_FLOAT, 1 },
        { "b LSL 2.0", ET_LONG, 0 },        { "b AND 2.0", ET_NONE, 0 },       { "1.5 LSL b", ET_LONG, 0 },
        { "1.5 LSL 2", ET_FLOAT, 0 },       { "b AND q", ET_LONG, 0 },         { "w AND (q+0.5)", ET_FLOAT, 0 },
        { "q LSR (1.5*q)", ET_FLOAT, 0 },   { "b AND (1.5>0.5)", ET_BYTE, 0 }, { "l ASR (3/1.5)", ET_LONG, 0 },
        { "b BITSET 2.0", ET_BYTE, 0 },     { "b+1.5", ET_QUICK, 0 },          { "(1.5 LSL 2) AND 3", ET_BYTE, 0 },
        { "0.1 LSL b", ET_NONE, 0 },        { "b AND 30000.3", ET_BYTE, 0 },
    };

    for (const auto &c : cases) {
        tree t(c.text, "b.b=3 w.w=5 l.l=100000 q=1.5");
        unsigned w;

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        exprtyping_classify(t.root, c.want, &w);    // a refused tree: no class, no warning
        CHECK(exprtyping_constfrac(t.root) == c.warns);
    }
}

namespace {

// a literal with a point as the reader keeps it beside its FFP value:
// its written decimal value, the parser's num/den before fold_ffp
void fold_dec(exprtyping_node *n)
{
    if (n->kind == ETN_BIN || n->kind == ETN_NEG || n->kind == ETN_NOT) {
        fold_dec(n->l);
        if (n->kind == ETN_BIN)
            fold_dec(n->r);
        return;
    }
    if (n->kind != ETN_CONST || !n->point)
        return;
    n->dnum = n->num;
    n->dden = n->den;
    n->dset = 1;
}

} // namespace

// #1350 (the user's decision of 2026-12-10, option (a)): a constant bit
// operand, NOT operand, bit number or shift count with a fraction whose
// whole part is beyond the Long range, or whose 48.16 value is -2^47
// (0.5 LSL 48), is no longer refused: the walk refuses only a tree without
// classes.  It is a whole operand (its low 32 bits taken by the code,
// eval.c p5encode), with constfrac where a fraction is cut, and decwrap
// beside it where a calculation with a point also loses its bits beyond 32
// (the follow-up decision of 2026-12-10: not for a whole value or one whose
// whole part is inside the Long range; with a $ or % number in it too, the
// decision of 2026-12-11, "decwrap beside constfrac also with a `$`/`%`
// number")
TEST_CASE("exprtyping: a constant bit operand beyond the Long range is not refused", "[exprtyping][tsr]")
{
    struct {
        const char *text;
        unsigned want;
        int warns;
        int wraps;      // decwrap beside constfrac (exprtyping_constfracwrap)
    } cases[] = {
        { "l AND (1073741824.5*4.5)", ET_LONG, 1, 1 },
        { "l AND (1073741824.5*4.5)", ET_FLOAT, 1, 1 },
        { "l AND (1073741824.5*4.5)", ET_NONE, 1, 1 },
        { "(1073741824.5*4.5) AND l", ET_LONG, 1, 1 },
        { "l AND (30000.5*30000.5*30000.5)", ET_LONG, 1, 1 },
        { "NOT ($80000000-1.5)", ET_LONG, 1, 1 },
        { "l LSL (1073741824.5*4.5)", ET_LONG, 1, 1 },
        { "q LSL (1073741824.5*4.5)", ET_QUICK, 1, 1 },
        { "l BITSET (1073741824.5*4.5)", ET_LONG, 1, 1 },
        { "w AND (1073741824.5*4.5)", ET_WORD, 1, 1 },
        { "NOT (-1073741824.5*2.5)", ET_LONG, 1, 1 },
        { "l AND (1073741824.5*2.0)", ET_LONG, 0, 0 },
        { "l AND (1073741824.5*1.5)", ET_LONG, 1, 0 },
        { "l AND ($80000001*1.5)", ET_LONG, 1, 1 },
        { "l AND ($80000000+1)", ET_LONG, 0, 0 },
        { "NOT (%10000000000000000000000000000000-1.5)", ET_LONG, 1, 1 },
        { "l AND ($7FFFFFFF-1.5)", ET_LONG, 1, 0 },
        { "l AND (0.5 LSL 48)", ET_LONG, 0, 0 },
        { "NOT (0.5 LSL 48)", ET_LONG, 0, 0 },
        { "l AND ((0.5 LSL 47)+(0.5 LSL 47))", ET_LONG, 0, 0 },
        { "l LSR (0.5 LSL 48)", ET_LONG, 0, 0 },
        { "(1.5 LSL 30000.5)|q", ET_NONE, 1, 0 },
    };

    for (const auto &c : cases) {
        tree t(c.text, "b.b=3 w.w=5 l.l=100000 q=1.5");
        exprtyping_result r;
        unsigned w;

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        fold_dec(t.root);
        fold_ffp(t.root);
        REQUIRE(exprtyping_classify(t.root, c.want, &w) == 0);
        CHECK(exprtyping_type(t.root, c.want, &r) == 0);
        CHECK(!r.refused);
        CHECK(r.t != 0);
        CHECK(exprtyping_constfrac(t.root) == c.warns);
        CHECK(exprtyping_constfracwrap(t.root) == c.wraps);
    }
}

// #1364 (the user's decision of 2026-12-10, "#1364: a warning and the
// variable form's value, not an error"): a constant left shift of Quick
// class whose value is beyond -(2^47-1) to 2^47-1 taken as a value has the
// value of its variable form (0.5 LSL 48: its 48.16 value wrapped to
// -2^63, -2^47) and warns shiftwrap (exprtyping_constshiftwrap); not as a
// bit operand or count, not inside the range, not where the left-shift wrap
// at the top under a Quick destination warns already
TEST_CASE("exprtyping: a constant left shift beyond the 48.16 range", "[exprtyping][tsr]")
{
    struct {
        const char *text;
        unsigned want;
        int wraps;      // exprtyping_constshiftwrap
        int64_t num;    // the value of the whole tree (den 1); 0 with wraps 0: not checked
    } cases[] = {
        { "0.5 LSL 48", ET_LONG, 1, -((int64_t)1 << 47) },
        { "0.5 LSL 48", ET_FLOAT, 1, -((int64_t)1 << 47) },
        { "0.5 LSL 48", ET_NONE, 1, -((int64_t)1 << 47) },
        { "0.5 ASL 48", ET_LONG, 1, -((int64_t)1 << 47) },
        { "1.5 LSL 47", ET_LONG, 1, -((int64_t)1 << 46) },
        { "l+(0.5 LSL 48)", ET_LONG, 1, 0 },
        { "(1.5 LSL 47)+1", ET_LONG, 1, -((int64_t)1 << 46) + 1 },
        { "-(1.5 LSL 47)", ET_FLOAT, 1, (int64_t)1 << 46 },
        { "-(0.5 LSL 48)", ET_FLOAT, 1, -((int64_t)1 << 47) },     // the user, 2026-12-11: "Zu 3: Beheben"
        { "-(-(0.5 LSL 48))", ET_LONG, 1, -((int64_t)1 << 47) },
        { "l+(-(0.5 LSL 48))", ET_LONG, 1, 0 },
        { "0.5 LSL 48", ET_QUICK, 0, -((int64_t)1 << 47) },     // ETX_SHIFTWRAP warns
        { "0.5 LSL 47", ET_LONG, 0, (int64_t)1 << 46 },
        { "l AND (0.5 LSL 48)", ET_LONG, 0, 0 },
        { "l LSR (0.5 LSL 48)", ET_LONG, 0, 0 },
        { "q LSL 48", ET_LONG, 0, 0 },
    };

    for (const auto &c : cases) {
        tree t(c.text, "l.l=100000 q=1.5");
        unsigned w;
        int64_t num, den;

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        fold_dec(t.root);
        fold_ffp(t.root);
        REQUIRE(exprtyping_classify(t.root, c.want, &w) == 0);
        CHECK(exprtyping_constshiftwrap(t.root) == c.wraps);
        if (c.num) {
            REQUIRE(exprtyping_constvalue(t.root, &num, &den) == 0);
            CHECK(num == c.num);
            CHECK(den == 1);
        }
    }
}

// exprtyping_constvalue_dec: a literal with a point in Float class is its
// decimal value;
// the classes, and exprtyping_constvalue's value of the FFP values, stay
TEST_CASE("exprtyping: the decimal value of a Float-class fold", "[exprtyping][tsr]")
{
    struct {
        const char *text;
        unsigned want;
        int64_t num, den;               // the decimal value; den 0: not known
    } cases[] = {
        { "0.1 * 3 * 10", ET_FLOAT, 3, 1 },
        { "0.001 * 0.001", ET_FLOAT, 1, 1000000 },
        { "0.7 * 10", ET_QUICK, 7, 1 },
        { "0.1 * 3 = 0.3", ET_LONG, -1, 1 },   // #1293: the decimal values compared
        { "-1.3 * 10", ET_LONG, -13, 1 },
        { "1 / (0.1 * 3 * 10 - 3)", ET_FLOAT, 0, 0 },     // the divisor exactly 0: not known
        // a comparison whose exact difference leaves int64_t: not known,
        // not "equal" (the fallback compares it)
        { "0.12345678 = 0.12345678 * 0.22345678", ET_LONG, 0, 0 },
    };

    for (const auto &c : cases) {
        tree t(c.text, "");
        unsigned w;
        int64_t num, den, fnum, fden;

        INFO(c.text);
        REQUIRE(t.root);
        fold_dec(t.root);
        fold_ffp(t.root);
        REQUIRE(exprtyping_classify(t.root, c.want, &w) == 0);
        if (!c.den) {
            CHECK(exprtyping_constvalue_dec(t.root, &num, &den, nullptr) != 0);
            continue;
        }
        REQUIRE(exprtyping_constvalue_dec(t.root, &num, &den, nullptr) == 0);
        CHECK(num == c.num);
        CHECK(den == c.den);
        // the value of the FFP values is another one, or none (0.001 *
        // 0.001: a denominator beyond int64_t)
        CHECK((exprtyping_constvalue(t.root, &fnum, &fden) != 0 || fnum != num || fden != den));
    }

    // a literal without its decimal value (dset 0, as one of more than 19
    // digits): not known; the value of the FFP values is
    {
        tree t("0.25 * 0.1", "");
        unsigned w;
        int64_t num, den;

        REQUIRE(t.root);
        fold_ffp(t.root);
        REQUIRE(exprtyping_classify(t.root, ET_FLOAT, &w) == 0);
        CHECK(exprtyping_constvalue_dec(t.root, &num, &den, nullptr) != 0);
        CHECK(exprtyping_constvalue(t.root, &num, &den) == 0);
    }
}

namespace {

// the caller's value of a comparison of the fallback (calls counted): an
// equality 0, another comparison -1
int fall_calls;

int fall_value(const struct exprtyping_node *n, int32_t *v)
{
    ++fall_calls;
    if (n->kind != ETN_BIN || !exprtype_iscompare(n->op))
        return 0;
    *v = n->op == ETO_EQ ? 0 : -1;
    return 1;
}

int fall_none(const struct exprtyping_node *, int32_t *)
{
    ++fall_calls;
    return 0;
}

// text with each $ replaced by c
std::string with_cmp(const char *text, const std::string &c)
{
    std::string s;

    for (; *text; text++)
        if (*text == '$')
            s += c;
        else
            s += *text;
    return s;
}

} // namespace

// Fixed (#1351): a comparison of a Float without an exact difference takes
// the caller's value wherever it stands, and the operators above it compute
// with that -1 or 0; without one the fold has no value, as before
TEST_CASE("exprtyping: a comparison of the fallback inside a fold", "[exprtyping][tsr]")
{
    const std::string cmp = "(0.12345678 = 0.12345678 * 0.22345678)";      // 0 by fall_value
    struct {
        const char *text;
        unsigned want;
        int64_t num, den;
        int calls;
    } cases[] = {
        { "$", ET_LONG, 0, 1, 1 },
        { "-$", ET_LONG, 0, 1, 1 },
        { "NOT $", ET_LONG, -1, 1, 1 },
        { "$ + 1", ET_LONG, 1, 1, 1 },
        { "$ AND 5", ET_LONG, 0, 1, 1 },
        { "$ = $", ET_LONG, -1, 1, 2 },
        { "-(0.12345678 * 0.12345678 * 0.12345678 < 1)", ET_LONG, 1, 1, 1 },
        { "(0.12345678 * 0.12345678 * 0.12345678 < 1) AND 5", ET_LONG, 5, 1, 1 },
        { "$ + 0.5", ET_FLOAT, 1, 2, 1 },
    };

    for (const auto &c : cases) {
        const std::string text = with_cmp(c.text, cmp);
        unsigned w;
        int64_t num, den;

        INFO(text);
        tree t(text, "");
        REQUIRE(t.root);
        fold_dec(t.root);
        fold_ffp(t.root);
        REQUIRE(exprtyping_classify(t.root, c.want, &w) == 0);
        fall_calls = 0;
        CHECK(exprtyping_constvalue_dec(t.root, &num, &den, fall_none) != 0);
        CHECK(fall_calls == c.calls);
        CHECK(exprtyping_constvalue_dec(t.root, &num, &den, nullptr) != 0);
        fall_calls = 0;
        REQUIRE(exprtyping_constvalue_dec(t.root, &num, &den, fall_value) == 0);
        CHECK(fall_calls == c.calls);
        CHECK(num == c.num);
        CHECK(den == c.den);
    }

    // a comparison with an exact difference is not asked for
    {
        tree t("-(0.1 * 3 = 0.3)", "");
        unsigned w;
        int64_t num, den;

        REQUIRE(t.root);
        fold_dec(t.root);
        fold_ffp(t.root);
        REQUIRE(exprtyping_classify(t.root, ET_LONG, &w) == 0);
        fall_calls = 0;
        REQUIRE(exprtyping_constvalue_dec(t.root, &num, &den, fall_none) == 0);
        CHECK(fall_calls == 0);
        CHECK(num == 1);
    }

    // a divisor with such a comparison in it: 0 by the caller's value
    {
        tree t(with_cmp("1 / ($ + 0)", cmp), "");
        unsigned w;

        REQUIRE(t.root);
        fold_dec(t.root);
        fold_ffp(t.root);
        REQUIRE(exprtyping_classify(t.root, ET_LONG, &w) == 0);
        CHECK(exprtyping_divzero(t.root, nullptr) == -1);
        CHECK(exprtyping_divzero(t.root, fall_value) == 1);
    }
}

// exprtyping_divzero: the
// divisor of a / or Mod of constants as the fold of the division's class
// takes it, the literals by their decimal values; -1 where the
// divisor has no exact value (the fallback decides it, the caller's)
TEST_CASE("exprtyping: a constant divisor 0 as the fold computes it", "[exprtyping][tsr]")
{
    struct {
        const char *text;
        unsigned want;
        bool dec;                       // the literals' decimal values set (fold_dec)
        int zero;
    } cases[] = {
        { "1 / (0.1 * 3 * 10 - 3)", ET_FLOAT, true, 1 },   // exactly 0, not in FFP
        { "1 / (0.1 * 3 - 0.3)", ET_FLOAT, true, 1 },
        { "1 / (1 / 2)", ET_LONG, true, 1 },                // a whole division
        { "1 / (1 / 2)", ET_FLOAT, true, 0 },               // 0.5 in Float class
        { "1 / (1 / 2)", ET_QUICK, true, 0 },               // 0.5 in Quick class
        { "1 / (100 + 28 - 128)", ET_LONG, true, 1 },
        { "7 MOD (2 - 2)", ET_LONG, true, 1 },
        { "1 / 3", ET_LONG, true, 0 },
        { "1 + 0", ET_LONG, true, 0 },                      // no division
        { "1 / (0.5 LSL 1 - 1)", ET_FLOAT, true, 1 },       // a shifted constant with a point
        { "1 / (0.1 * 3)", ET_FLOAT, false, -1 },           // no decimal values: not known
    };

    for (const auto &c : cases) {
        tree t(c.text, "");
        unsigned w;

        INFO(c.text);
        REQUIRE(t.root);
        if (c.dec)
            fold_dec(t.root);
        fold_ffp(t.root);
        REQUIRE(exprtyping_classify(t.root, c.want, &w) == 0);
        CHECK(exprtyping_divzero(t.root, nullptr) == c.zero);
    }
}

// Fixed (#1334): a decimal calculation with a point that the compiler
// marked pw is classed and folded as the whole constant pwv, as a decimal
// calculation of whole constants of that value, of the width of its low 32
// bits as a whole literal: beside a Long in = the Long of its bit pattern
// from 2147483648 to 4294967295 (4294967294 a Byte -2), else beyond the
// Long range 48.16 in a comparison; under a whole destination and as a
// shift operand its low 32 bits, with ETD_WRAP
TEST_CASE("exprtyping: a decimal calculation with a point marked whole", "[exprtyping][tsr]")
{
    struct {
        const char *text;
        unsigned want;
        char side;                      // the marked node: the root's l, r, or the root (0)
        int64_t pwv;
        unsigned cls;                   // the class of the marked node
        int64_t num;                    // its value by the classes
        int decimal;                    // exprtyping_decimal of the root
    } cases[] = {
        { "w=36864.0+0", ET_LONG, 'r', 36864, ET_LONG, 36864, 0 },
        { "w=73728.0/2", ET_LONG, 'r', 36864, ET_LONG, 36864, 0 },
        { "a=199.0+1", ET_LONG, 'r', 200, ET_WORD, 200, 0 },
        { "l=4294967293.5+0.5", ET_LONG, 'r', 4294967294, ET_BYTE, -2, 0 },
        { "l=4294967296.0*1", ET_LONG, 'r', 4294967296, ET_QUICK, 4294967296, 0 },
        { "l<4294967294.0*1", ET_LONG, 'r', 4294967294, ET_QUICK, 4294967294, 0 },
        { "w=73728.0*1", ET_LONG, 'r', 73728, ET_LONG, 73728, 0 },
        { "4294967297.0*1", ET_LONG, 0, 4294967297, ET_BYTE, 1, ETD_WRAP },
        { "4294967297.0*1", ET_WORD, 0, 4294967297, ET_BYTE, 1, ETD_WRAP },
        { "(4294967295.5+0.5) LSR 1", ET_LONG, 'l', 4294967296, ET_BYTE, 0, ETD_WRAP },
        { "(4294967297.0*1) AND 255", ET_LONG, 'l', 4294967297, ET_BYTE, 1, ETD_WRAP },
    };

    for (const auto &c : cases) {
        tree t(c.text, "a.b=1 w.w=1 l.l=1");
        unsigned w;
        int64_t num, den, v;
        exprtyping_node *m;

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        fold_dec(t.root);
        fold_ffp(t.root);
        m = c.side == 'l' ? t.root->l : c.side == 'r' ? t.root->r : t.root;
        m->pw = 1;
        m->pwv = c.pwv;
        REQUIRE(exprtyping_classify(t.root, c.want, &w) == 0);
        CHECK(m->cls == c.cls);
        REQUIRE(exprtyping_constvalue(m, &num, &den) == 0);
        CHECK(num == c.num);
        CHECK(den == 1);
        CHECK(exprtyping_decimal(t.root, c.want) == c.decimal);
        REQUIRE(exprtyping_decwhole(m, &v) == 1);
        CHECK(v == c.pwv);
    }
}

namespace {

// a whole literal as the reader keeps it (fetchnum3): from 2147483648 its
// Long of the low 32 bits and its written value as 48.16 (qset)
void fold_big(exprtyping_node *n)
{
    if (n->kind == ETN_BIN || n->kind == ETN_NEG || n->kind == ETN_NOT) {
        fold_big(n->l);
        if (n->kind == ETN_BIN)
            fold_big(n->r);
        return;
    }
    if (n->kind != ETN_CONST || n->point || n->pattern || n->num <= INT32_MAX)
        return;
    n->q = n->num * 65536;
    n->qset = 1;
    n->num = (int32_t)(uint32_t)(uint64_t)n->num;
}

} // namespace

// Fixed (#1328): a lone whole literal written in decimal beyond the Long
// range (also under minus signs) is read as the decimal calculation of its
// value: a 48.16 constant of its written value where no whole value is
// needed (no wanted type, a Float destination, beside a Float, a
// comparison of two constants), its low 32 bits with ETD_WRAP where one
// is (a Byte, Word or Long destination, a shift or bit operand, beside a
// Long under a Long destination); under a Quick destination its low 32
// bits without it (quickwrap); a value the sign brings into the Long range
// (-2147483648) is that Long without it
TEST_CASE("exprtyping: a lone decimal literal beyond the Long range as its calculation", "[exprtyping][tsr]")
{
    struct {
        const char *text;
        unsigned want;
        char side;                      // the literal: the root's l, r, or the root (0)
        unsigned cls;                   // the class of the literal's node
        int64_t num;                    // its value by the classes
        int decimal;                    // exprtyping_decimal of the root
    } cases[] = {
        { "2147483648", ET_NONE, 0, ET_QUICK, 2147483648, 0 },
        { "3000000000", ET_FLOAT, 0, ET_QUICK, 3000000000, 0 },
        { "f*2147483648", ET_FLOAT, 'r', ET_QUICK, 2147483648, 0 },
        { "f<2147483648", ET_LONG, 'r', ET_QUICK, 2147483648, 0 },
        { "2147483648>0", ET_LONG, 'l', ET_QUICK, 2147483648, 0 },
        { "4294967295=-1", ET_LONG, 'l', ET_QUICK, 4294967295, 0 },
        { "k+2147483648", ET_NONE, 'r', ET_QUICK, 2147483648, 0 },
        { "4294967295", ET_LONG, 0, ET_BYTE, -1, ETD_WRAP },
        { "3000000000", ET_WORD, 0, ET_LONG, -1294967296, ETD_WRAP },
        { "4294967296", ET_LONG, 0, ET_BYTE, 0, ETD_WRAP },
        { "4294967296 LSR 1", ET_LONG, 'l', ET_BYTE, 0, ETD_WRAP },
        { "k AND 4294967297", ET_LONG, 'r', ET_BYTE, 1, ETD_WRAP },
        { "k+4294967297", ET_LONG, 'r', ET_BYTE, 1, ETD_WRAP },
        { "4294967295", ET_QUICK, 0, ET_BYTE, -1, 0 },
        { "-2147483648", ET_LONG, 0, ET_LONG, -2147483648, 0 },
        { "-4294967297", ET_LONG, 0, ET_WORD, -1, ETD_WRAP },
    };

    for (const auto &c : cases) {
        tree t(c.text, "k.l=1 f.f=1");
        unsigned w;
        int64_t num, den;
        exprtyping_node *m;

        INFO(c.text, " ", c.want);
        REQUIRE(t.root);
        fold_big(t.root);
        m = c.side == 'l' ? t.root->l : c.side == 'r' ? t.root->r : t.root;
        REQUIRE(exprtyping_classify(t.root, c.want, &w) == 0);
        CHECK(m->cls == c.cls);
        REQUIRE(exprtyping_constvalue(m, &num, &den) == 0);
        CHECK(num == c.num);
        CHECK(den == 1);
        CHECK(exprtyping_decimal(t.root, c.want) == c.decimal);
    }
}
