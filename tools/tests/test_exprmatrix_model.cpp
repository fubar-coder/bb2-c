            // also a negative result under a whole destination: a Quick rounded
            // down as the variable form (-3.25: -4), not the Float of a
            // constant with a point (#1222; the user's decision of 2026-11-26)
// test_exprmatrix_model - the model of the expression matrix
// (lib/exprmatrix, model.c): the measured rows of
// docs/blitz2/expression-types.md as cases, each by the original's rules
// (blitz2 1.95, the CD's libraries) and by the rules with the fixes
// (#1177, #1178 variant C, #1179, #1186, #1187, #1188, #1189, the C libraries),
// and the flags of the question classes (design decision 7 of the OpenSpec
// change expression-type-matrix).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "exprmatrix.h"
}

// value sets of the rows: F and Q the Float/Quick table (V = -1.5, l = 3),
// M the measured examples (q = 1.5, l = 10), N the comparisons, A the
// matrix's value set A
static const char *const DESC =
    "values F f=-1.5 l=3 cb=2\n"
    "values FI f=-1.5 cb=3\n"
    "values Q q=-1.5 l=3 cb=2\n"
    "values QI q=-1.5 cb=3\n"
    "values M q=1.5 l=10 cb=2 cf=2.0\n"
    "values MI q=1.5 cb=10\n"
    "values N q=1.5 l=65537 cb=1\n"
    "values A b=3 w=1000 l=100000 q=1.5 f=2.5 cb=3 cw=1000 cl=100000 cf=1.5\n"
    "counts A b=2 w=2 l=2 q=2 f=2 cb=2 cw=2 cl=2 cf=2.5\n"
    "values B b=-3 f=-2.5 w=-20 l=-100000 cf=-1.5\n"
    "counts B b=3 w=2 cf=3.5\n"
    "values J f=-2.5\n"
    "counts J b=3\n"
    "block rows\n"
    // the Float column
    "cell F dl - f\ncell F dw - f\ncell F dl * f cb\ncell F dl / f cb\n"
    "cell F dl * l f\ncell F dl / l f\ncell F dl + l f\ncell FI i1 + f cb\n"
    // the Quick column
    "cell Q dl - q\ncell Q dw - q\ncell Q dl * q cb\ncell Q dl / q cb\n"
    "cell Q dl * l q\ncell Q dl / l q\ncell Q dl + l q\ncell QI i1 + q cb\n"
    // the measured examples
    "cell M dl * q cb\ncell M dl - l q\ncell M dl * cf q\ncell MI i1 * q cb\ncell MI i2 * q cb\n"
    "cell N dl > q cb\ncell N if > q l\n"
    // the fixed bugs and the libraries
    "cell A db + cf cf\ncell A dw + cf cf\ncell A db = cf cf\ncell A if - f\ncell A if + b f\n"
    "cell A dq * w w\ncell A print / q l\ncell A db AND cf b\n"
    "cell A print + w w\ncell A print + b b\ncell A print + b f\ncell A if > l q\n"
    "cell B dl ^ f b\ncell B df ^ f b\ncell B dl ^ b w\ncell B dl ^ f cf\ncell J i1 ^ f b\ncell A if ^ b b\n"
    "cell B dl ^ l b\ncell B dw ^ l b\n"
    // the question classes
    "cell A dl * l l\ncell A dq AND q w\ncell A dl MOD l q\ncell A dl ^ w cb\ncell A dl AND f b\n";

struct model {
    struct em_matrix m;

    model()
    {
        char *errors = nullptr;
        int r = em_parse(DESC, std::strlen(DESC), "rows.txt", &m, &errors);

        if (r)
            std::fprintf(stderr, "em_parse: %d\n%s", r, errors ? errors : "");
        std::free(errors);
    }
    ~model() { em_free(&m); }

    const struct em_cell *cell(const char *key) const
    {
        for (size_t i = 0; i < m.ncells; i++)
            if (!std::strcmp(m.cells[i].key, key))
                return &m.cells[i];
        std::fprintf(stderr, "no cell %s\n", key);
        return nullptr;
    }

    // the value of key by rules (checked: runtime error checking on)
    std::string value(const char *key, uint64_t rules, int checked = 0, unsigned *flags = nullptr) const
    {
        const struct em_cell *c = cell(key);
        struct em_value v;

        if (!c)
            return "(no cell)";
        em_model(&m, c, rules, checked, &v);
        if (flags)
            *flags = v.flags;
        return v.text;
    }
};

static const uint64_t ORIG = EM_RULES_ORIG, FIXED = EM_RULES_FIXED;

TEST_CASE("exprmatrix model: Float to whole numbers (SPFix, towards zero)", "[exprmatrix]")
{
    model md;

    // expression-types.md, "Converting to a whole number", the Float column
    for (uint64_t rules : { ORIG, FIXED }) {
        CHECK(md.value("dl-neg-f-F", rules) == "1");
        CHECK(md.value("dw-neg-f-F", rules) == "1");
        CHECK(md.value("dl-mul-f-cb-F", rules) == "-3");
        CHECK(md.value("dl-div-f-cb-F", rules) == "0");
        CHECK(md.value("dl-mul-l-f-F", rules) == "-4");
        CHECK(md.value("dl-div-l-f-F", rules) == "-2");
        CHECK(md.value("dl-add-l-f-F", rules) == "1");
        // r.l=a(V+3): element 1 (here i*16+1), checked and unchecked
        CHECK(md.value("i1-add-f-cb-FI", rules) == "17");
        CHECK(md.value("i1-add-f-cb-FI", rules, 1) == "17");
    }
}

TEST_CASE("exprmatrix model: the Quick column, cut at fetch and variant C", "[exprmatrix]")
{
    model md;

    // the original: the cut (towards minus infinity) before the operation
    CHECK(md.value("dl-neg-q-Q", ORIG) == "2");
    CHECK(md.value("dw-neg-q-Q", ORIG) == "1");
    CHECK(md.value("dl-mul-q-cb-Q", ORIG) == "-4");
    CHECK(md.value("dl-div-q-cb-Q", ORIG) == "-1");
    CHECK(md.value("dl-mul-l-q-Q", ORIG) == "-6");
    CHECK(md.value("dl-div-l-q-Q", ORIG) == "-1");
    CHECK(md.value("dl-add-l-q-Q", ORIG) == "1");
    CHECK(md.value("i1-add-q-cb-QI", ORIG) == "17");
    // #1178 variant C: computed with the fraction; / towards zero, the
    // rest down ("#1178 rounding rule decided")
    CHECK(md.value("dl-neg-q-Q", FIXED) == "1");
    CHECK(md.value("dw-neg-q-Q", FIXED) == "1");
    CHECK(md.value("dl-mul-q-cb-Q", FIXED) == "-3");
    CHECK(md.value("dl-div-q-cb-Q", FIXED) == "0");
    CHECK(md.value("dl-mul-l-q-Q", FIXED) == "-5");
    CHECK(md.value("dl-div-l-q-Q", FIXED) == "-2");
    CHECK(md.value("dl-add-l-q-Q", FIXED) == "1");
    CHECK(md.value("i1-add-q-cb-QI", FIXED) == "17");
}

TEST_CASE("exprmatrix model: the measured examples", "[exprmatrix]")
{
    model md;

    CHECK(md.value("dl-mul-q-cb-M", ORIG) == "2");
    CHECK(md.value("dl-mul-q-cb-M", FIXED) == "3");
    CHECK(md.value("dl-sub-l-q-M", ORIG) == "9");
    CHECK(md.value("dl-sub-l-q-M", FIXED) == "8");
    CHECK(md.value("dl-mul-cf-q-M", ORIG) == "3");      // a Float is not cut
    CHECK(md.value("dl-mul-cf-q-M", FIXED) == "3");
    // a(q*10): element 10 in the original, 15 fixed
    CHECK(md.value("i1-mul-q-cb-MI", ORIG) == "161");
    CHECK(md.value("i1-mul-q-cb-MI", FIXED) == "241");
    // b(1,q*10): 15 unchecked (a Word: no cut), 10 checked (#1179)
    CHECK(md.value("i2-mul-q-cb-MI", ORIG) == "241");
    CHECK(md.value("i2-mul-q-cb-MI", ORIG, 1) == "161");
    CHECK(md.value("i2-mul-q-cb-MI", FIXED) == "241");
    CHECK(md.value("i2-mul-q-cb-MI", FIXED, 1) == "241");
    // comparisons (#1177): r.l=(q>1), If q>b with b.l=65537
    CHECK(md.value("dl-gt-q-cb-N", ORIG) == "0");
    CHECK(md.value("dl-gt-q-cb-N", EM_RULES_PORT) == "-1");
    CHECK(md.value("dl-gt-q-cb-N", FIXED) == "-1");
    CHECK(md.value("if-gt-q-l-N", ORIG) == "T");
    CHECK(md.value("if-gt-q-l-N", FIXED) == "F");
}

TEST_CASE("exprmatrix model: the fixed bugs and the libraries", "[exprmatrix]")
{
    model md;
    unsigned f = 0;

    // #1188: under a Byte destination 1.5+1.5 is 1+1; under a Word 3
    CHECK(md.value("db-add-cf-cf-A", ORIG) == "2");
    CHECK(md.value("db-add-cf-cf-A", FIXED) == "3");
    CHECK(md.value("dw-add-cf-cf-A", ORIG) == "3");
    // ... and refuses AND with it, as under a Word (a question, Q-C)
    CHECK(md.value("db-and-cf-b-A", ORIG) == "1");
    CHECK(md.value("db-and-cf-b-A", FIXED, 0, &f) == "!noncompile");
    CHECK((f & EM_F_BITQ));
    // #1186: the port as measured compared 1 with 1.5
    CHECK(md.value("db-eq-cf-cf-A", ORIG) == "-1");
    CHECK(md.value("db-eq-cf-cf-A", EM_RULES_PORT) == "0");
    CHECK(md.value("db-eq-cf-cf-A", EM_RULES_PORT | EM_R_1186) == "-1");
    CHECK(md.value("db-eq-cf-cf-A", FIXED) == "-1");
    // #1187: a Float condition of the original is what d1 holds
    CHECK(md.value("if-neg-f-A", ORIG, 0, &f) == "?");
    CHECK((f & EM_F_D1));
    CHECK(md.value("if-neg-f-A", FIXED) == "T");
    CHECK(md.value("if-add-b-f-A", FIXED) == "T");
    // #199: the CD's quickmult beyond the Quick range
    CHECK(md.value("dq-mul-w-w-A", ORIG) == "4240000F");
    CHECK(md.value("dq-mul-w-w-A", FIXED) == "42400000");
    // #234: a Quick that rounds to 0 ("-." with the CD's printlib)
    CHECK(md.value("print-div-q-l-A", ORIG) == "-.");
    CHECK(md.value("print-div-q-l-A", FIXED) == "0");
    // #1189: SPPow drops the sign of a negative base; fixed, an odd power
    // keeps it, an even one is positive, a fractional exponent has no rule
    CHECK(md.value("dl-pow-f-b-B", ORIG) == "15");
    CHECK(md.value("dl-pow-f-b-B", FIXED) == "-15");
    CHECK(md.value("df-pow-f-b-B", ORIG) == "?");
    CHECK(md.value("df-pow-f-b-B", FIXED, 0, &f) == "?-");
    CHECK((f & EM_F_POWSIGN));
    CHECK(md.value("dl-pow-b-w-B", FIXED, 0, &f) == "?");
    CHECK(!(f & EM_F_POWSIGN));
    md.value("dl-pow-f-cf-B", FIXED, 0, &f);
    CHECK((f & EM_F_POWNEG));
    md.value("dl-pow-f-cf-B", ORIG, 0, &f);
    CHECK(!(f & EM_F_POWNEG));
    // ... and a power outside the Long range saturates, not symmetrically:
    // 100000^3 is $7FFFFFFF, -(100000^3) $80000000 (0 as a Word or Byte)
    CHECK(md.value("dl-pow-l-b-B", ORIG) == "2147483647");
    CHECK(md.value("dl-pow-l-b-B", FIXED) == "-2147483648");
    CHECK(md.value("dw-pow-l-b-B", ORIG) == "-1");
    CHECK(md.value("dw-pow-l-b-B", FIXED) == "0");
    // ... and a negative power is outside the array
    CHECK(md.value("i1-pow-f-b-J", ORIG, 1) == "241");
    CHECK(md.value("i1-pow-f-b-J", FIXED, 1) == "!runtime");
    // #1187 and a power: the original's If tests d1, the fixed one the
    // power's value, which is not 0
    CHECK(md.value("if-pow-b-b-A", ORIG, 0, &f) == "?");
    CHECK((f & EM_F_D1));
    CHECK(md.value("if-pow-b-b-A", FIXED) == "T");
}

TEST_CASE("exprmatrix model: the flags of the question classes", "[exprmatrix]")
{
    model md;
    unsigned f = 0;

    CHECK(md.value("dl-mul-l-l-A", FIXED, 0, &f) == "1410065408");
    CHECK((f & EM_F_OVF));
    md.value("dq-and-q-w-A", FIXED, 0, &f);
    CHECK((f & EM_F_BITQ));
    md.value("dl-mod-l-q-A", FIXED, 0, &f);
    CHECK((f & EM_F_MODNF));
    md.value("dl-pow-w-cb-A", FIXED, 0, &f);
    CHECK((f & EM_F_POWINT));
    CHECK((f & EM_F_POW));
    CHECK(md.value("dl-and-f-b-A", ORIG) == "!noncompile");
    // an exact cell raises none
    CHECK(md.value("dl-mul-q-cb-M", FIXED, 0, &f) == "3");
    CHECK(f == 0);
}

// ----------------------------------------------------------------------------
// expression trees by the port's rules before the rework

// the full product of the committed matrix (tests/corpus/tests-exprmatrix/
// matrix.txt) without the index blocks: the flow over a tree must give
// every cell the value of the cell's own model
static const char *const FULL =
    "values A b=3 w=1000 l=100000 q=1.5 f=2.5 s=AB cb=3 cw=1000 cl=100000 cf=1.5\n"
    "counts A b=2 w=2 l=2 q=2 f=2 cb=2 cw=2 cl=2 cf=2.5\n"
    "values B b=-3 w=-1000 l=-100000 q=-1.5 f=-2.5 cb=-3 cw=-1000 cl=-100000 cf=-1.5\n"
    "counts B b=3 w=3 l=3 q=3 f=3 cb=3 cw=3 cl=3 cf=3.5\n"
    "block f\n"
    "contexts db dw dl dq df pl pw pq pf if print\n"
    "binary + - * / MOD ^ AND OR EOR LSL LSR ASL ASR = <> < <= > >=\n"
    "unary - NOT\n"
    "kinds b w l q f cb cw cl cf\n"
    "sets A B\n";

struct expr {
    struct em_expr *x = nullptr;

    expr(const char *text, const char *vars)
    {
        char *err = nullptr;
        int r = em_expr_parse(text, vars, &x, &err);

        if (r)
            std::fprintf(stderr, "em_expr_parse %s: %s\n", text ? text : "", err ? err : "out of memory");
        std::free(err);
    }
    ~expr() { em_expr_free(x); }

    std::string value(enum em_ctx ctx, uint64_t rules) const
    {
        struct em_exprval v;

        if (!x)
            return "(not parsed)";
        em_expr_eval(x, ctx, rules, &v);
        return v.v.text;
    }
    std::string typing(enum em_ctx ctx, uint64_t rules) const
    {
        struct em_exprval v;

        if (!x)
            return "(not parsed)";
        em_expr_eval(x, ctx, rules, &v);
        return v.sig;
    }
};

static const uint64_t NOW = EM_RULES_PORTNOW;

TEST_CASE("exprmatrix model: the flow over a tree is the model of every cell", "[exprmatrix][tree]")
{
    struct em_matrix m;
    char *errors = nullptr;
    size_t compared = 0;

    REQUIRE(em_parse(FULL, std::strlen(FULL), "full.txt", &m, &errors) == 0);
    for (uint64_t rules : { (uint64_t)EM_RULES_ORIG, NOW }) {
        for (size_t i = 0; i < m.ncells; i++) {
            const struct em_cell *c = &m.cells[i];
            struct em_expr *x = nullptr;
            struct em_value v;
            struct em_exprval t;

            if (em_cell_expr(&m, c, &x))
                continue;
            em_model(&m, c, rules, 0, &v);
            em_expr_eval(x, c->ctx, rules, &t);
            em_expr_free(x);
            compared++;
            if (std::strcmp(v.text, t.v.text))
                FAIL_CHECK(std::string(c->key) + ": cell " + v.text + ", tree " + t.v.text);
        }
    }
    CHECK(compared > 60000);
    em_free(&m);
}

// #1218, #1217: a Byte AND, OR, EOR of operands of different sign leaves bits
// 8-15 of its left operand (-2 AND 0 is $FF00) in the original; a Word
// operation leaves none
TEST_CASE("exprmatrix model: a Byte bit operation has no stale upper byte (#1218)", "[exprmatrix]")
{
    const char *vars = "mb.b=-2 zb.b=0 tb.b=3 ob.b=1 zw.w=0 mw.w=-1";
    const struct {
        const char *text, *orig;
    } cases[] = {
        { "(mb AND zb)=zw", "F" }, { "(-2 AND 0)=zw", "F" }, { "(tb OR mb)=mw", "F" },
        { "(ob EOR mb)=mw", "F" }, { "(mb AND zb)+zw=0", "F" }, { "((-2 AND 0) LSL 1)=0", "F" },
    };

    for (const auto &c : cases) {
        INFO(c.text);
        CHECK(expr(c.text, vars).value(EM_IF, EM_RULES_ORIG) == c.orig);
        CHECK(expr(c.text, vars).value(EM_IF, EM_RULES_FIXED) == "T");
    }
    // the same operands in one sign, and Word operands: no stale byte
    CHECK(expr("(mb AND mb)=mb", vars).value(EM_IF, EM_RULES_ORIG) == "T");
    CHECK(expr("(mb AND zb)=zb", vars).value(EM_IF, EM_RULES_ORIG) == "T");
    CHECK(expr("(mw AND zw)=zw", vars).value(EM_IF, EM_RULES_ORIG) == "T");
}

TEST_CASE("exprmatrix model: expressions are parsed with blitz2's precedences", "[exprmatrix][tree]")
{
    // comparisons below + and *, AND below comparisons, & and MOD above *
    CHECK(expr("1+2*3", "").value(EM_DL, NOW) == "7");
    CHECK(expr("10-2-3", "").value(EM_DL, NOW) == "5");
    CHECK(expr("2*3>5 AND 1<2", "").value(EM_DL, NOW) == "-1");
    CHECK(expr("2*7 & 3", "").value(EM_DL, NOW) == "6");
    CHECK(expr("(1+2)*3", "").value(EM_DL, NOW) == "9");
    CHECK(expr("-a+b", "a.w=3 b.w=5").value(EM_DL, NOW) == "2");
    CHECK(expr("$10+%11", "").value(EM_DL, NOW) == "19");
    // the typing of each operation: q raw under the Long, the constant (k) a
    // Long, a mixed product
    CHECK(expr("q*2", "q=1.5").typing(EM_DL, NOW) == "mul Q>~ k>L m L;");

    struct em_expr *x = nullptr;
    char *err = nullptr;
    CHECK(em_expr_parse("a+", "a=1", &x, &err) == 1);
    CHECK(std::string(err).find("element expected") != std::string::npos);
    std::free(err);
    CHECK(em_expr_parse("a+zz", "a=1", &x, &err) == 1);
    CHECK(std::string(err) == "no value for the variable zz");
    std::free(err);
    CHECK(em_expr_parse("(a", "a=1", &x, &err) == 1);
    std::free(err);
}

TEST_CASE("exprmatrix model: today's values of the cases of the decision round", "[exprmatrix][tree]")
{
    // the measured port (cmp-compound-1-1/report.md, quick-arith-long.bas)
    CHECK(expr("w+v>c", "w.w=20000 v.w=20000 c.w=0").value(EM_DL, NOW) == "-1");
    CHECK(expr("q*1000>50000", "q=100").value(EM_DL, NOW) == "-1");
    CHECK(expr("l1+1>40000", "l1.l=40000").value(EM_DQ, NOW) == "00000000");
    CHECK(expr("l1/3>3.2", "l1.l=10").value(EM_DF, NOW) == "800000C1");     // -1.0
    CHECK(expr("100000001>l3", "l3.l=100000000").value(EM_DF, NOW) == "00000000");
    CHECK(expr("q*2>2.4", "q=1.25").value(EM_DL, NOW) == "0");                // #1183
    CHECK(expr("-q<-1.25", "q=1.5").value(EM_DL, NOW) == "-1");
    CHECK(expr("1+1+1+q", "q=1.5").value(EM_PRINT, NOW) == "4");
    CHECK(expr("1+1+q", "q=1.5").value(EM_PRINT, NOW) == "3.5");
    CHECK(expr("w+v+q", "q=1.5 w.w=3 v.w=4").value(EM_PRINT, NOW) == "8");
    CHECK(expr("w-v+q", "q=1.5 w.w=3 v.w=4").value(EM_PRINT, NOW) == ".5");
    CHECK(expr("base+i*4", "base.l=2097152 i=10000").value(EM_DL, NOW) == "2137152");
}

TEST_CASE("exprmatrix model: today's division by 0 and 2.0 under a Byte", "[exprmatrix][tree]")
{
    // the port's libraries: the dividend's sign (#200); the CD's: $7FFFFFFF
    CHECK(expr("q/p", "q=-1 p=0").value(EM_DQ, NOW) == "80000001");
    CHECK(expr("q/p", "q=-1 p=0").value(EM_DQ, EM_RULES_ORIG) == "7FFFFFFF");
    // the mixed routines of #1178 (lqdiv, longdiv): q/l the Quick quotient
    CHECK(expr("l/q", "l.l=100 q=0").value(EM_DL, NOW) == "2147483647");
    CHECK(expr("q/l", "l.l=0 q=-1").value(EM_DL, NOW) == "-32767");
    // 2.0 under a Byte type is the whole Byte (exprtype.c, consttype2)
    CHECK(expr("b AND 2.0", "b.b=3").value(EM_DB, NOW) == "2");
    CHECK(expr("b+1.5", "b.b=3").value(EM_DB, NOW) == "4");
}

// the values the original compiler gives on the emulator (#1232; the
// planner's probes of 2026-11-28, section1-decisions.md)
TEST_CASE("exprmatrix model: the emulator's values of a division by 0 and a Quick literal (#1232)", "[exprmatrix]")
{
    const uint64_t r = ORIG;

    // a Float division by 0: SPDiv's division trap
    for (enum em_ctx c : { EM_DF, EM_DL, EM_DW, EM_DQ, EM_PRINT }) {
        CHECK(expr("fa/fz", "fa.f=1 fz.f=0").value(c, r) == "!trap");
        CHECK(expr("-1/fz", "fz.f=0").value(c, r) == "!trap");
    }
    CHECK(expr("(f*l)/lz+lb", "f.f=1 l.l=2 lz.l=0 lb.l=3").value(EM_DF, r) == "!trap");
    CHECK(expr("q/lz", "q=3 lz.l=0").value(EM_DF, r) == "!trap");
    CHECK(expr("la/lz", "la.l=6 lz.l=0").value(EM_DF, r) == "!trap");
    CHECK(expr("la/lz", "la.l=7 lz.l=0").value(EM_DL, r) == "2147483647");
    CHECK(expr("w/z", "w.w=7 z.w=0").value(EM_DL, r) == "2147483647");
    // a Quick reading of a point constant through FFP
    CHECK(expr("q+30000.3", "q=1").value(EM_DQ, r) == "75314D00");
    CHECK(expr("qa+(-0.1)", "qa=3").value(EM_DQ, r) == "0002E667");
    CHECK(expr("q*(-0.3)", "q=157").value(EM_PRINT, r) == "-47.0981");
    // a Long or Quick division by 0 of a negative dividend: the CD's ldivlib
    // gives $7FFFFFFF for every sign
    for (enum em_ctx c : { EM_DL, EM_PRINT })
        CHECK(expr("lm/lz", "lm.l=-7 lz.l=0").value(c, r) == "2147483647");
    CHECK(expr("qm/qz", "qm=-7 qz=0").value(EM_DL, r) == "2147483647");
}

TEST_CASE("exprmatrix model: the type so far of an evaluated cell", "[exprmatrix]")
{
    model md;
    struct em_value v;

    // Word+Word is a Long (doplusw), Byte+Byte a Word (doplusb), a Byte and
    // a Float a Float, a comparison a Word
    const struct { const char *key; int type; } want[] = {
        { "print-add-w-w-A", 3 }, { "print-add-b-b-A", 2 }, { "print-add-b-f-A", 5 }, { "if-gt-l-q-A", 2 },
        { "dl-and-f-b-A", 0 },  /* refused: no type */
        { "i1-add-f-cb-FI", 0 }, /* an index cell: no type */
    };

    for (const auto &w : want) {
        const struct em_cell *c = md.cell(w.key);

        REQUIRE(c != nullptr);
        em_model(&md.m, c, EM_RULES_PORTNOW, 0, &v);
        CHECK(v.type == w.type);
    }
}

// ------------------------------------------- the rules of type-system-rework

// EM_RULES_TSR (model.c, "the rules of type-system-rework"): the scenarios of
// the spec delta compiler/expression-types of the OpenSpec change
// type-system-rework with the spec's values, and the shapes of #1232
static const uint64_t TSR = EM_RULES_TSR;

static std::string tsr(const char *text, const char *vars, enum em_ctx ctx)
{
    return expr(text, vars).value(ctx, TSR);
}

// the value of an FFP Float as the model prints a Float destination (hex)
static double ffp_hex(const std::string &hex)
{
    unsigned long f = std::strtoul(hex.c_str(), nullptr, 16);
    double m = (double)(f >> 8) / 16777216.0;

    if (!(f & 0xffffff00ul))
        return 0;
    m = std::ldexp(m, (int)(f & 0x7f) - 64);
    return f & 0x80 ? -m : m;
}

static bool near_f(const std::string &hex, double want)
{
    return std::fabs(ffp_hex(hex) - want) <= 5e-7 * std::fabs(want) + 1e-30;
}

TEST_CASE("exprmatrix model: TSR, the destination does not change the computation", "[exprmatrix][tsr]")
{
    CHECK(tsr("(7/2)*2", "", EM_DL) == "6");
    CHECK(tsr("7/2", "", EM_DW) == "3");
    CHECK(tsr("7/2*2", "", EM_PRINT) == "6");
    CHECK(tsr("i*300", "i=300", EM_DL) == "90000");
    CHECK(tsr("i*300", "i=300", EM_PRINT) == "90000");
    // only the named exceptions depend on the destination
    CHECK(tsr("w/9", "w.w=200", EM_DQ) == "001638E3");
    CHECK(tsr("w/9", "w.w=200", EM_DL) == "22");
}

TEST_CASE("exprmatrix model: TSR, whole operations one step wider", "[exprmatrix][tsr]")
{
    CHECK(tsr("b+c", "b.b=100 c.b=100", EM_PRINT) == "200");
    CHECK(tsr("w+v", "w.w=20000 v.w=20000", EM_PRINT) == "40000");
    CHECK(tsr("b+c", "b.b=100 c.b=100", EM_DB) == "-56");
    CHECK(tsr("w+v", "w.w=20000 v.w=20000", EM_DW) == "-25536");
    CHECK(tsr("-q", "q=-32768", EM_PRINT) == "32768");
    CHECK(tsr("-q", "q=-32768", EM_DQ) == "80000000");    // wraps like 0-q (H(a))
    // H(a): a + or - chain converted to a Quick wraps, whatever its terms;
    // its intermediates exact; a product as the result saturates
    CHECK(tsr("q1+q2", "q1=30000 q2=30000", EM_DQ) == "EA600000");
    CHECK(tsr("q1+q2", "q1=30000 q2=30000", EM_PQ) == "EA600000");
    CHECK(tsr("(q1+q2)/2", "q1=30000 q2=30000", EM_DQ) == "75300000");
    CHECK(tsr("q1+q2", "q1=30000 q2=30000", EM_PRINT) == "60000");
    CHECK(tsr("q1*q2+q4", "q1=200 q2=200 q4=0.5", EM_DQ) == "9C408000");
    CHECK(tsr("q1*q2", "q1=200 q2=200", EM_DQ) == "7FFFFFFF");
    CHECK(tsr("q1*q2-q1*q2", "q1=200 q2=200", EM_DQ) == "00000000");
    CHECK(tsr("-(q1+q2)", "q1=30000 q2=30000", EM_DQ) == "15A00000");
    CHECK(tsr("q1+l", "q1=0.5 l.l=100000", EM_DQ) == "86A08000");
    CHECK(tsr("q1+q2+q3", "q1=30000 q2=30000 q3=30000", EM_DW) == "24464");
    CHECK(tsr("l*l", "l.l=100000", EM_DL) == "1410065408");
    // optimizations keep the value
    CHECK(tsr("b1+b2+b3", "b1.b=100 b2.b=100 b3.b=100", EM_DB) == "44");
    CHECK(tsr("b1+b2+b3", "b1.b=100 b2.b=100 b3.b=100", EM_PRINT) == "300");
}

TEST_CASE("exprmatrix model: TSR, Quick in 48.16 and Float", "[exprmatrix][tsr]")
{
    CHECK(tsr("q+20000", "q=20000", EM_PRINT) == "40000");
    CHECK(tsr("q*p*r", "q=300 p=300 r=0.25", EM_DQ) == "57E40000");
    CHECK(tsr("r*q*p", "q=300 p=300 r=0.25", EM_DQ) == "57E40000");
    CHECK(tsr("q*p", "q=-0.5 p=0.0000152587890625", EM_DL) == "-1");
    CHECK(tsr("q+f", "q=1.5 f.f=0.5", EM_DL) == "2");
    CHECK(near_f(tsr("q/100+f", "q=20.875 f.f=0", EM_DF), 13680.0 / 65536));
}

TEST_CASE("exprmatrix model: TSR, constants", "[exprmatrix][tsr]")
{
    CHECK(tsr("100+100", "", EM_PRINT) == "200");
    CHECK(tsr("20000+20000", "", EM_PRINT) == "40000");
    CHECK(tsr("-8 LSR 1", "", EM_PRINT) == "2147483644");  // as a Long (#1244)
    CHECK(tsr("7/2", "", EM_DL) == "3");
    // a constant with a point read by its operands
    CHECK(tsr("3/2.0", "", EM_PRINT) == "1.5");
    CHECK(tsr("7/2.0+0.5", "", EM_PRINT) == "4");
    CHECK(tsr("q=0.1", "q=0.1", EM_IF) == "T");
    CHECK(tsr("(0.1=0.1)", "", EM_DQ) == "FFFF0000");
    CHECK(tsr("(1.3<1.3)", "", EM_DQ) == "00000000");
    CHECK(tsr("l*0.5", "l.l=-3", EM_DL) == "-2");
    CHECK(tsr("l2*0.1", "l2.l=100", EM_DL) == "10");
    CHECK(tsr("l3*0.001", "l3.l=1000000", EM_PRINT) == "1000");
    CHECK(tsr("q+0.1", "q=1", EM_DQ) == "00011999");
}

TEST_CASE("exprmatrix model: TSR, whole division and its exceptions", "[exprmatrix][tsr]")
{
    // towards zero
    CHECK(tsr("-7/2", "", EM_DL) == "-3");
    CHECK(tsr("i/2*2", "i.l=7", EM_DL) == "6");
    CHECK(tsr("(7/2=3)", "", EM_DQ) == "FFFF0000");
    CHECK(tsr("7/2", "", EM_PRINT) == "3");
    CHECK(tsr("q/2*2", "q=7", EM_DL) == "7");
    CHECK(tsr("7.0/2", "", EM_DQ) == "00038000");
    // under a Quick or Float destination at the top
    CHECK(tsr("1/16", "", EM_DQ) == "00001000");
    CHECK(tsr("w/9", "w.w=200", EM_DQ) == "001638E3");
    CHECK(tsr("7/2", "", EM_DF) == "E0000042");
    // through + - *
    CHECK(tsr("15-(w/16)", "w.w=117", EM_DQ) == "0007B000");
    CHECK(tsr("1-(v/15)", "v.w=70", EM_DQ) == "FFFC5556");
    CHECK(tsr("(7/2)*2", "", EM_DF) == "E0000043");
    CHECK(tsr("2*(4/200)", "", EM_DQ) == "00000A3C");
    // through a division and a unary minus (I4 B)
    const char *v = "a.w=7 b.w=2 c.w=2 d.w=1";
    CHECK(tsr("(a/b)/c", v, EM_DQ) == "0001C000");
    CHECK(tsr("a/(d/b)", v, EM_DQ) == "000E0000");
    CHECK(tsr("-(a/b)", v, EM_DQ) == "FFFC8000");
    CHECK(tsr("(a/b)/c", v, EM_DF) == "E0000041");
    CHECK(tsr("a/(d/b)", v, EM_DF) == "E0000044");
    CHECK(tsr("-(a/b)", v, EM_DF) == "E00000C2");
    CHECK(tsr("(a/b)/c", v, EM_DL) == "1");
    // below another operator or another destination
    CHECK(tsr("(7/2) AND 3", "", EM_DQ) == "00030000");
    CHECK(tsr("(7/2)*2", "", EM_DL) == "6");
    // a divisor 0 of a quotient that keeps its fraction: the largest Quick
    CHECK(tsr("a/z", "a.w=7 z.w=0", EM_DQ) == "7FFFFFFF");
    // beside a Quick (C3, I1)
    CHECK(tsr("q+w/2", "q=0.5 w.w=3", EM_PRINT) == "2");
    CHECK(tsr("w/2+q", "q=0.5 w.w=3", EM_PRINT) == "2");
    CHECK(tsr("(q2+(w2/2))-2", "q2=149.75 w2.w=135", EM_DW) == "215");
    const char *n = "q=0.25 n.w=2 w.w=3 d.w=2 f.f=0.5";
    CHECK(tsr("q+w/d", n, EM_PRINT) == "1.75");
    CHECK(tsr("0.5+w/2", n, EM_PRINT) == "2");
    CHECK(tsr("(q*n)+w/2", n, EM_PRINT) == "2");
    CHECK(tsr("f+w/2", n, EM_PRINT) == "1.5");
}

TEST_CASE("exprmatrix model: TSR, the top operation under a Float destination", "[exprmatrix][tsr]")
{
    CHECK(near_f(tsr("q/100", "q=20.875", EM_DF), 0.20875));
    CHECK(near_f(tsr("q2*0.002", "q2=92", EM_DF), 0.184));
    CHECK(near_f(tsr("q3/q4", "q3=17.5 q4=113.5", EM_DF), 0.1541850));
}

TEST_CASE("exprmatrix model: TSR, conversions", "[exprmatrix][tsr]")
{
    CHECK(tsr("-1.5", "", EM_DL) == "-2");
    CHECK(tsr("-1.4", "", EM_DL) == "-1");
    CHECK(tsr("f", "f.f=-2.5", EM_DL) == "-2");
    CHECK(tsr("q", "q=-0.5", EM_DW) == "-1");
    CHECK(tsr("v^n", "v.f=-2.5 n.w=3", EM_DL) == "-15");
    CHECK(tsr("q/2", "q=-3", EM_DL) == "-2");
    CHECK(tsr("q/2", "q=-3", EM_DW) == "-2");
    CHECK(tsr("k/q2", "k.l=-10 q2=1.5", EM_DL) == "-7");
    CHECK(tsr("l", "l.l=100000", EM_DW) == "-31072");
    CHECK(tsr("f", "f.f=10000000000", EM_DL) == "1410065408");
    // to a Quick: a whole value wrapped (2026-11-29 Q12), a 48.16 value
    // rounded down, a Float cut towards zero (2026-11-30, review 1's
    // questions), both saturated
    CHECK(tsr("b+100000", "b.b=3", EM_DQ) == "86A30000");
    CHECK(tsr("l", "l.l=100000", EM_DQ) == "86A00000");
    CHECK(tsr("w AND 65532", "w.w=-3", EM_DQ) == "FFFC0000");
    CHECK(tsr("sx AND 65520", "sx=-5.5", EM_DQ) == "FFF00000");
    CHECK(tsr("q*40000", "q=1.5", EM_DQ) == "7FFFFFFF");
    CHECK(tsr("f/10", "f.f=-144", EM_DQ) == "FFF1999A");
    CHECK(tsr("f", "f.f=-1.4", EM_DQ) == "FFFE999A");
    CHECK(tsr("f", "f.f=-100000", EM_DQ) == "80000000");
    CHECK(tsr("q/10", "q=-14.4", EM_DQ) == "FFFE8F5C");
    // without a destination: a Quick, a Long or a Float
    CHECK(tsr("q+w", "q=1.5 w.w=3", EM_PRINT) == "4.5");
    CHECK(tsr("q*l", "q=1.5 l.l=100000", EM_PRINT) == "150000");
    CHECK(tsr("q+l", "q=1.5 l.l=100000", EM_PRINT) == "100001.5");
}

TEST_CASE("exprmatrix model: TSR, bit operators and shifts", "[exprmatrix][tsr]")
{
    CHECK(tsr("q AND 3", "q=7.5", EM_PRINT) == "3");
    CHECK(tsr("NOT h", "h=-1", EM_DQ) == "00000000");
    CHECK(tsr("l AND f", "l.l=1 f.f=1.5", EM_DL) == "!noncompile");
    // a shift keeps the type of its left operand
    CHECK(tsr("q LSL 2", "q=1.5", EM_DL) == "6");
    CHECK(tsr("q LSR 1", "q=3", EM_PRINT) == "1.5");
    CHECK(tsr("qa+3 LSR 3", "qa=1.25", EM_PRINT) == "1.25");
    CHECK(tsr("qa+ba LSR bb", "qa=1.25 ba.b=3 bb.b=3", EM_PRINT) == "1.25");
    CHECK(tsr("qa+3 LSR 3", "qa=1.25", EM_DL) == "1");
    CHECK(tsr("x LSR h", "x.w=3 h=2.5", EM_PRINT) == "0");
    CHECK(tsr("w LSR 3", "w.w=-3", EM_DW) == "-1");     // as a Long (#1244)
    CHECK(tsr("b LSR 1", "b.b=-8", EM_PRINT) == "2147483644");
    CHECK(tsr("b ASR 1", "b.b=-8", EM_PRINT) == "-4");
    CHECK(tsr("w ASR 1", "w.w=-3", EM_DW) == "-2");
    CHECK(tsr("w2 LSL 4", "w2.w=4096", EM_PRINT) == "65536");
    CHECK(tsr("1 LSL 17", "", EM_DL) == "131072");
    CHECK(tsr("q LSL 1", "q=20000", EM_PRINT) == "40000");
    // the shift exception under a Quick destination
    CHECK(tsr("1 LSR 7", "", EM_DQ) == "00000200");
    CHECK(tsr("b LSR 3", "b.b=3", EM_DQ) == "00006000");
    CHECK(tsr("1 LSR 4", "", EM_DQ) == "00001000");
    CHECK(tsr("100000 LSR 2", "", EM_DQ) == "61A80000");
    CHECK(tsr("vb LSR 3", "vb.b=-3", EM_DQ) == "1FFFA000");
    CHECK(tsr("qa+3 LSR 3", "qa=1.25", EM_DQ) == "0001A000");
    CHECK(tsr("(v LSR 3)+14", "v.b=63", EM_DQ) == "0015E000");
    CHECK(tsr("qa*(3 LSR 3)", "qa=1.25", EM_DQ) == "00000000");
    // a left shift at the top under a Quick destination wraps (J)
    CHECK(tsr("1 LSL 4", "", EM_DQ) == "00100000");
    CHECK(tsr("1 LSL 16", "", EM_DQ) == "00000000");
    CHECK(tsr("q LSL 2", "q=10000", EM_DQ) == "9C400000");
    CHECK(tsr("(v LSL 4)+p", "v.w=4096 p=0.5", EM_DQ) == "00008000");     // the sum wraps (H(a))
    // shift counts: a constant with a point the Quick variable of its value
    // ("2026-12-08 Fold exceptions: point constants as Quick variables")
    CHECK(tsr("b LSL 2.0", "b.b=1", EM_DB) == "4");
    CHECK(tsr("q LSL 2.5", "q=1", EM_PRINT) == "4");
    CHECK(tsr("x LSL 2.0", "x.w=1", EM_DW) == "4");
    CHECK(tsr("b LSL 1.5", "b.b=3", EM_PRINT) == "6");
    CHECK(tsr("b LSL 0.1", "b.b=3", EM_PRINT) == "!noncompile");
    CHECK(tsr("1.5 LSL 2", "", EM_DB) == "6");
    CHECK(tsr("1.5 LSL 2", "", EM_DL) == "6");
    CHECK(tsr("1.5 LSR 1", "", EM_PRINT) == ".75");
    CHECK(tsr("2.0 LSL 1", "", EM_PRINT) == "4");
    CHECK(tsr("1.5 LSL qh", "qh=2.5", EM_PRINT) == "6");
    // a constant with a point not exact in 16.16 is a Float left of a shift: refused
    CHECK(tsr("-0.1 LSL 2", "", EM_PRINT) == "!noncompile");
    CHECK(tsr("0.1 LSL 2", "", EM_DL) == "!noncompile");
    // C3 through a unary minus ("2026-11-28 type-system-rework C3 through a unary minus")
    CHECK(tsr("q+-(w/2)", "q=0.5 w.w=3", EM_PRINT) == "-1");
    CHECK(tsr("-(w/2)+q", "q=0.5 w.w=3", EM_PRINT) == "-1");
    CHECK(tsr("q+-(w/2)", "q=0.5 w.w=3", EM_DQ) == "FFFF0000");
    CHECK(tsr("q+-(-(w/2))", "q=0.5 w.w=3", EM_PRINT) == "2");
    for (const char *c : { "x LSL q2", "x LSL qh", "x LSL qn" })
        CHECK(tsr(c, "x.w=3 q2=2.0 qh=2.5 qn=2.99", EM_PRINT) == "12");
    CHECK(tsr("q LSL qh", "q=1.5 qh=2.5", EM_DL) == "6");
}

TEST_CASE("exprmatrix model: TSR, comparisons, folding and Mod", "[exprmatrix][tsr]")
{
    CHECK(tsr("q+q>40000", "q=20000.5", EM_IF) == "T");
    CHECK(tsr("(l/3>3.2)", "l.l=10", EM_DL) == "0");
    CHECK(tsr("(l/3.0>3.2)", "l.l=10", EM_DL) == "-1");
    // a constant expression gives the value of its variable form
    CHECK(tsr("1-1.25/3", "", EM_DL) == "0");
    CHECK(tsr("1-q/3", "q=1.25", EM_DL) == "0");
    CHECK(tsr("(7/-3) MOD 3", "", EM_DL) == "1");
    CHECK(tsr("100 MOD (7/3)", "", EM_DL) == "0");
    CHECK(tsr("(-8 ASR 40)+qh", "qh=0.5", EM_PRINT) == "-.5");
    CHECK(tsr("(bn ASR b40)+qh", "qh=0.5 bn.b=-8 b40.b=40", EM_PRINT) == "-.5");
    // Mod takes the sign of the divisor
    CHECK(tsr("-7 MOD 3", "", EM_DL) == "2");
    CHECK(tsr("7 MOD -3", "", EM_DL) == "-2");
    CHECK(tsr("-7 MOD -3", "", EM_DL) == "-1");
    CHECK(tsr("q MOD 2", "q=-7", EM_DL) == "1");
    CHECK(tsr("q MOD 2", "q=7.5", EM_DQ) == "00018000");
    CHECK(tsr("q MOD p", "q=7.5 p=0.5", EM_DQ) == "00000000");
    CHECK(tsr("b MOD 1.5", "b.b=4", EM_DQ) == "00010000");
    CHECK(tsr("5.25 MOD 2", "", EM_DQ) == "00014000");
    CHECK(tsr("5.25 MOD 2", "", EM_DW) == "1");
    CHECK(tsr("-5.25 MOD 2", "", EM_DQ) == "0000C000");
    CHECK(tsr("-5.25 MOD -2", "", EM_DL) == "-2");
    // a divisor 0: a Long Mod the dividend, a Word Mod the division trap
    CHECK(tsr("l MOD z", "l.l=-7 z.l=0", EM_DL) == "-7");
    CHECK(tsr("w MOD z", "w.w=7 z.w=0", EM_DW) == "!trap");
}

TEST_CASE("exprmatrix model: TSR, the order of the operands and Quicks as whole numbers", "[exprmatrix][tsr]")
{
    for (const char *e : { "base+q*4", "q*4+base" })
        CHECK(tsr(e, "base.l=2097152 q=1.5", EM_DL) == "2097158");
    for (const char *e : { "w+v+q*2", "q*2+w+v" })
        CHECK(tsr(e, "q=1.5 w=3 v=4", EM_DW) == "10");
    for (const char *e : { "l+q*2>12", "q*2+l>12" })
        CHECK(tsr(e, "l=10 q=1.5", EM_IF) == "T");
    for (const char *e : { "l+q+p", "q+p+l" })
        CHECK(tsr(e, "l=10 q=1.5 p=2.75", EM_DL) == "14");
    const char *v = "l=10 q=1.5 p=1.5";
    CHECK(tsr("(l+q+p) AND 255", v, EM_DL) == "13");
    CHECK(tsr("(q+p+l) AND 255", v, EM_DL) == "13");
    CHECK(tsr("(l+q+p) LSL 1", v, EM_DL) == "26");
    CHECK(tsr("(q+p+l) LSL 1", v, EM_DL) == "26");
    CHECK(tsr("NOT (l+q+p)", v, EM_DL) == "-14");
    CHECK(tsr("NOT (q+p+l)", v, EM_DL) == "-14");
    for (const char *e : { "l+q+f", "f+q+l" })
        CHECK(tsr(e, "l=10 q=1.5 f.f=0.5", EM_DL) == "12");
    for (const char *e : { "w+v+q", "q+w+v" })
        CHECK(tsr(e, "w=20000 v=20000 q=0.5", EM_PRINT) == "40000.5");
    for (const char *e : { "q*q2*r", "r*q*q2" })
        CHECK(tsr(e, "q=300 q2=300 r=0.25", EM_DQ) == "57E40000");
    // a Quick used as a whole number keeps working
    CHECK(tsr("(q AND 1)=1", "q=3", EM_IF) == "T");
    CHECK(tsr("(q AND 1)=1", "q=1.5", EM_IF) == "T");
    CHECK(tsr("(flag=-1)*5", "flag=-1", EM_DW) == "-5");
    CHECK(tsr("x-(a>b)", "x=10 a=2 b=1", EM_DL) == "11");
    CHECK(tsr("q MOD 2=1", "q=7", EM_IF) == "T");
    CHECK(tsr("q ASL 4", "q=1.5", EM_DL) == "24");
    CHECK(tsr("l*(a>b)", "l.l=100000 a=2 b=1", EM_PRINT) == "-100000");
    CHECK(tsr("(a>b)*100000", "a=2 b=1", EM_PRINT) == "-100000");
    CHECK(tsr("(q+40000) AND b", "q=1.5 b.b=3", EM_DL) == "1");
    CHECK(tsr("(l+q) LSL 1", "l.l=100000 q=1.5", EM_DL) == "200003");
    CHECK(tsr("q AND l", "l.l=65536 q=-1", EM_IF) == "T");
    CHECK(tsr("l AND q", "l.l=65536 q=-1", EM_IF) == "T");
}

TEST_CASE("exprmatrix model: TSR, a division or Mod by a run-time 0 and the indexes", "[exprmatrix][tsr]")
{
    // the originals' values ("2026-11-30 type-system-rework: division and
    // Mod by a run-time 0 after review 1"): the division trap of a Byte or
    // Word / (DIVS.W, not under a Long destination: a Long /), a Float /, a
    // Byte, Word, Quick or 48.16 Mod
    CHECK(tsr("w/z", "w.w=7 z.w=0", EM_DW) == "!trap");
    CHECK(tsr("w/z", "w.w=7 z.w=0", EM_PRINT) == "!trap");
    CHECK(tsr("w/z", "w.w=-7 z.w=0", EM_DL) == "-2147483647");
    CHECK(tsr("w MOD z", "w.w=7 z.w=0", EM_DW) == "!trap");
    CHECK(tsr("w MOD z", "w.w=7 z.w=0", EM_DL) == "7");
    CHECK(tsr("f/fz", "f.f=1 fz.f=0", EM_DF) == "!trap");
    for (enum em_ctx c : { EM_DB, EM_DW, EM_DL, EM_DQ, EM_DF, EM_PRINT, EM_IF })
        CHECK(tsr("fa/fz", "fa.f=1 fz.f=0", c) == "!trap");
    for (enum em_ctx c : { EM_DB, EM_DW, EM_DL, EM_DQ, EM_PRINT, EM_IF }) {
        CHECK(tsr("q MOD p", "q=7 p=0", c) == "!trap");
        CHECK(tsr("l MOD q", "l.l=7 q=0", c) == "!trap");
    }
    // under a Float destination a Float Mod: the dividend
    CHECK(tsr("q MOD p", "q=7 p=0", EM_DF) == "E0000043");
    CHECK(tsr("l MOD q", "l.l=7 q=0", EM_DF) == "E0000043");
    CHECK(tsr("(f*l)/lz+lb", "f.f=1 l.l=2 lz.l=0 lb.l=3", EM_DF) == "!trap");
    CHECK(tsr("q/lz", "q=3 lz.l=0", EM_DF) == "!trap");
    // a Long / ldivlib's largest number with the dividend's sign (#200), a
    // Long or Float Mod the dividend
    CHECK(tsr("lm/lz", "lm.l=-7 lz.l=0", EM_DL) == "-2147483647");
    CHECK(tsr("lm/lz", "lm.l=7 lz.l=0", EM_PRINT) == "2147483647");
    CHECK(tsr("lm/lz", "lm.l=0 lz.l=0", EM_DL) == "2147483647");
    CHECK(tsr("l MOD z", "l.l=-7 z.l=0", EM_DL) == "-7");
    CHECK(tsr("l MOD l2", "l.l=7 l2.l=0", EM_DQ) == "00070000");
    CHECK(tsr("f MOD g", "f.f=7.5 g.f=0", EM_DQ) == "00078000");
    CHECK(tsr("f MOD g", "f.f=-7.5 g.f=0", EM_PRINT) == "-7.5");
    // a 48.16 quotient: the largest value of the wanted type with the
    // dividend's sign (a whole quotient under a Quick, C1, too)
    CHECK(tsr("l/q", "l.l=100 q=0", EM_DQ) == "7FFFFFFF");
    CHECK(tsr("a/z", "a.w=7 z.w=0", EM_DQ) == "7FFFFFFF");
    CHECK(tsr("lm/lz", "lm.l=-7 lz.l=0", EM_DQ) == "80000001");
    CHECK(tsr("l/q", "l.l=-100 q=0", EM_DQ) == "80000001");
    CHECK(tsr("l/q", "l.l=-100 q=0", EM_DW) == "-32767");
    CHECK(tsr("l/q", "l.l=-100 q=0", EM_DB) == "-127");
    CHECK(tsr("l/q", "l.l=-100 q=0", EM_DL) == "-2147483647");
    CHECK(tsr("l/q", "l.l=100 q=0", EM_PRINT) == "2147483647");
    CHECK(tsr("l/q>5", "l.l=100 q=0", EM_IF) == "T");
    // LINE_TORUS1.BB2:46 distance(i)=100/i, AGA_FADE.BB2:47 the step -1/speed
    CHECK(tsr("100/i", "i=0", EM_DQ) == "7FFFFFFF");
    CHECK(tsr("-1/sp", "sp.w=0", EM_DQ) == "80000001");
    // a constant divisor 0 stays the compile error
    CHECK(tsr("7/0", "", EM_DL) == "!noncompile");
    CHECK(tsr("q MOD 0", "q=7", EM_DQ) == "!noncompile");
    // every index a Long
    for (enum em_ctx c : { EM_I1, EM_I2 }) {
        CHECK(tsr("y*200/2", "y=200", c) == "20000");
        CHECK(tsr("q ASL 4", "q=1.5", c) == "24");
        CHECK(tsr("q*10", "q=1.5", c) == "15");
        CHECK(tsr("wv*2", "wv.w=20000", c) == "40000");
    }
}

// the answers to the readings of the model (design.md "Answers to the
// readings of the model (task 1.1)"), with the emulator's values of
// section1-decisions.md where the spec has no scenario
TEST_CASE("exprmatrix model: TSR, D only at an arithmetic top operation, D and E not through a minus (D2)",
          "[exprmatrix][tsr]")
{
    CHECK(tsr("(q=0.1)", "q=0.1", EM_DF) == "800000C1");      // -1 (1.95: 0)
    CHECK(near_f(tsr("-(q2/100)", "q2=20.875", EM_DF), -13680.0 / 65536));    // -.2087402 (1.95: -.20875)
    CHECK(tsr("-(1 LSR 7)", "", EM_DQ) == "00000000");        // 1.95: -1/128
    CHECK(tsr("-(b LSR 3)", "b.b=3", EM_DQ) == "00000000");   // 1.95: -.375
    // C1 reaches through the minus (I4 B)
    CHECK(tsr("-(7/2)", "", EM_DQ) == "FFFC8000");
}

TEST_CASE("exprmatrix model: TSR, a point constant under a unary minus and through FFP (D3, P1)",
          "[exprmatrix][tsr]")
{
    CHECK(tsr("q+(-0.1)", "q=3", EM_DQ) == "0002E667");
    CHECK(tsr("q-0.1", "q=3", EM_DQ) == "0002E667");
    CHECK(tsr("q3*(-0.3)", "q3=157", EM_PRINT) == "-47.0981");
    // a Quick reading is the written value cut down (#1250; the FFP
    // value cut before: 75314D00)
    CHECK(tsr("q2+30000.3", "q2=1", EM_DQ) == "75314CCC");
    // beyond the Quick range beside a Quick a 48.16 constant (#1250)
    CHECK(tsr("(q2+100000.3)-100000", "q2=0.5", EM_DQ) == "0000CCCC");
    CHECK(tsr("q*100000.5", "q=2", EM_DL) == "200001");
    CHECK(tsr("q*5368709117", "q=0.25", EM_DL) == "1342177279");
    CHECK(tsr("q*2147483648", "q=0.25", EM_DL) == "536870912");
    // beside a whole number the minus leaves it a Float (0.1 is not exact)
    CHECK(tsr("l*(-0.1)", "l.l=100", EM_DL) == "-10");
    // under D read as the Float of its text, also under the minus
    CHECK(near_f(tsr("q+(-0.1)", "q=3", EM_DF), 2.9));
}

TEST_CASE("exprmatrix model: TSR, C3 not at bit operators, the Float quotient of C1 and C3 (D4, I3)",
          "[exprmatrix][tsr]")
{
    CHECK(tsr("q AND w/2", "q=5 w.w=-3", EM_DL) == "5");
    CHECK(tsr("q2<w2/2", "q2=1 w2.w=3", EM_PRINT) == "-1");
    CHECK(tsr("q2<w2/2", "q2=1 w2.w=3", EM_IF) == "T");
    CHECK(tsr("q+w/2", "q=0.5 w.w=3", EM_PRINT) == "2");
    CHECK(near_f(tsr("q+w/3", "q=0.5 w.w=1", EM_DF), 0.8333334));
    CHECK(tsr("q+w/3", "q=0.5 w.w=1", EM_DF) == "D5555640");
}

TEST_CASE("exprmatrix model: TSR, typed parameters take the exceptions (D5)", "[exprmatrix][tsr]")
{
    CHECK(tsr("1/16", "", EM_PQ) == "00001000");
    CHECK(tsr("1 LSL 16", "", EM_PQ) == "00000000");
    CHECK(near_f(tsr("q/100", "q=20.875", EM_PF), 0.20875));
    CHECK(tsr("w/9", "w.w=200", EM_PQ) == "001638E3");
    CHECK(tsr("b LSR 3", "b.b=3", EM_PQ) == "00006000");
    CHECK(tsr("7/2", "", EM_PF) == "E0000042");
    // a Long parameter only converts
    CHECK(tsr("w/9", "w.w=200", EM_PL) == "22");
}

TEST_CASE("exprmatrix model: TSR, NOT one step wider (D6)", "[exprmatrix][tsr]")
{
    CHECK(tsr("(NOT b) LSR 1", "b.b=0", EM_PRINT) == "2147483647");  // the shift as a Long (#1244)
    CHECK(tsr("(NOT w) LSR 1", "w.w=0", EM_PRINT) == "2147483647");
    CHECK(tsr("(NOT w) LSR 1", "w.w=0", EM_DW) == "-1");
    CHECK(tsr("(NOT q) LSR 1", "q=0", EM_PRINT) == "2147483647");   // of a Quick a Long
    CHECK(tsr("NOT b", "b.b=0", EM_PRINT) == "-1");
}

TEST_CASE("exprmatrix model: TSR, the shapes of #1232", "[exprmatrix][tsr]")
{
    CHECK(tsr("q+3 LSR 3", "q=1.25", EM_DQ) == "0001A000");
    CHECK(tsr("qa+(-8 LSR 1)", "qa=0.5", EM_PRINT) == "2.147483E+9");
    CHECK(tsr("7/-3 AND 3", "", EM_DL) == "2");
    CHECK(tsr("(7/-3) MOD 3", "", EM_PRINT) == "1");
    CHECK(tsr("100 MOD (7/3)", "", EM_PRINT) == "0");
    CHECK(tsr("(3=7) MOD 1.25", "", EM_DQ) == "00000000");
    CHECK(tsr("(3=7) MOD 1.25", "", EM_PRINT) == "0");
    CHECK(tsr("f+(-8 LSR 1)", "f.f=0.5", EM_PRINT) == "2.147483E+9");
    CHECK(tsr("3/7*f", "f.f=5.25", EM_PRINT) == "0");
}

// the classes of the nodes (em_exprval.sig under EM_R_TSR: post order, B W L
// a whole number of 8, 16, 32 bits, Q 48.16, F Float) and the places of the
// exceptions that warn (spec compiler/warnings, "The type exceptions warn"):
// d divfrac, c divquick, t floattop, s shiftfrac, j shiftwrap
TEST_CASE("exprmatrix model: TSR, the classes of the nodes and the exception places", "[exprmatrix][tsr]")
{
    auto cls = [](const char *text, const char *vars, enum em_ctx ctx) { return expr(text, vars).typing(ctx, TSR); };

    CHECK(cls("w/9", "w.w=200", EM_DQ) == "W B Qd");
    CHECK(cls("4/2", "", EM_DQ) == "B B Qd");           // also with an equal value
    CHECK(cls("w/9", "w.w=200", EM_DL) == "W B L");     // no exception
    CHECK(cls("w+v", "w.w=1 v.w=1", EM_PRINT) == "W W L");
    CHECK(cls("1 LSR 7", "", EM_DQ) == "B B Qs");
    CHECK(cls("1 LSL 16", "", EM_DQ) == "B B Lj");
    CHECK(cls("1 LSL 16", "", EM_DL) == "B B L");
    CHECK(cls("q LSL 2", "q=1", EM_DQ) == "Q B Qj");
    CHECK(cls("(v LSL 4)+p", "v.w=1 p=1", EM_DQ) == "W B L Q Q");   // a left shift in a sum: no J
    CHECK(cls("q/100", "q=1", EM_DF) == "Q B Ft");
    CHECK(cls("q*0.002", "q=1", EM_DF) == "Q F Ft");    // the constant read as a Float
    CHECK(cls("q*0.002", "q=1", EM_DQ) == "Q Q Q");
    CHECK(cls("q*f", "q=1 f.f=1", EM_DF) == "Q F F");   // Float by the standard rules
    CHECK(cls("q^2", "q=1", EM_DF) == "Q B F");
    CHECK(cls("q+w/2", "q=1 w.w=1", EM_PRINT) == "Q W B Qc Q");
    CHECK(cls("q+-(w/2)", "q=1 w.w=1", EM_PRINT) == "Q W B Qc Q Q");
    CHECK(cls("f+w/2", "f.f=1 w.w=1", EM_PRINT) == "F W B L F");
    CHECK(cls("q AND w/2", "q=1 w.w=1", EM_DL) == "Q W B L L");
    CHECK(cls("q+w/3", "q=1 w.w=1", EM_DF) == "Q W B Fd F");
    CHECK(cls("(a/b)/c", "a.w=1 b.w=1 c.w=1", EM_DQ) == "W W Qd W Q");
    CHECK(cls("-8 LSR 1", "", EM_PRINT) == "B W B L");
    CHECK(cls("NOT q", "q=1", EM_PRINT) == "Q L");
    CHECK(cls("l AND f", "l.l=1 f.f=1", EM_DL) == "!");
    CHECK(cls("1.5 LSL 2", "", EM_DL) == "Q B Q");
    CHECK(cls("-0.1 LSL 2", "", EM_DL) == "!");
}

// the user's answers after task 1.5 (rounds/tree/decisions.md, 2026-11-28
// "... a shifted constant with a point under a Float destination", "... bit
// operators with whole operands under a Float destination", 2026-11-29 Q-A,
// Q-B, O1-O3) as the answers of 2026-12-08 (rounds/first-release, "Fold
// exceptions: point constants as Quick variables", "Slice 5 item 3: the
// warning, constant expressions, Float constants", "Slice 5: a count with a
// Quick constant") change them: a constant with a point that is a Quick as a
// bit operand, shifted or as a count is the Quick variable of its value,
// also under a Float destination and folded; a Float constant stays refused
TEST_CASE("exprmatrix model: TSR, the answers on refusals, Q-A, Q-B, O1-O3", "[exprmatrix][tsr]")
{
    CHECK(tsr("1.5 AND b", "b.b=3", EM_DF) == "80000041");     // 1.0
    CHECK(tsr("b AND 1.5", "b.b=3", EM_DF) == "80000041");
    CHECK(tsr("NOT 1.5", "b.b=3", EM_DF) == "800000C2");       // -2.0
    CHECK(tsr("1.5 LSL b", "b.b=3", EM_DF) == "C0000044");     // 12.0
    CHECK(tsr("1.5 LSL 2", "b.b=3", EM_DF) == "C0000043");     // 6.0
    CHECK(tsr("1.5 AND 3", "b.b=3", EM_DF) == "80000041");
    CHECK(tsr("1.5 LSL b", "b.b=3", EM_DQ) == "000C0000");
    CHECK(tsr("3 AND 3", "", EM_DF) == "C0000042");
    CHECK(tsr("3 LSL 2", "", EM_DF) == "C0000044");
    // O2: a form the classes accept stays compiling
    CHECK(tsr("(1.5 AND 3)+b", "b.b=3", EM_DF) == "80000043");
    // a constant count of Quick class by its value, rounded down (Q-B a1;
    // a fraction, "Ja, auch Ausdrücke"), a literal with a point the Quick
    // it is, a count with a point that is no constant under a Float
    // destination a Quick count ("Ja, Quick, zur Laufzeit abgerundet");
    // a constant that is a Float refused ("(a) ablehnen")
    CHECK(tsr("l ASR (3/1.5)", "l.l=100", EM_DL) == "25");
    CHECK(tsr("300 LSR (3/2.0)", "", EM_DL) == "150");
    CHECK(tsr("3 LSL 2.5", "", EM_DQ) == "000C0000");
    CHECK(tsr("q LSR (1.5*q)", "q=1.5", EM_DF) == "C000003F");  // 0.375
    CHECK(tsr("NOT 0.1", "", EM_DB) == "!noncompile");
    CHECK(tsr("b AND 0.1", "b.b=3", EM_DF) == "!noncompile");
}

// the libraries in the model of the rework's port and of the original
// compiler (task 6.1, measured on the emulator): SPPow of a negative base
// with a fractional exponent, the CD's modlib and quicktofloat with the
// port, the C library's floor Mod with the original compiler
TEST_CASE("exprmatrix model: TSR, the libraries of the port and of the original", "[exprmatrix][tsr]")
{
    const uint64_t pcd = (TSR & ~(uint64_t)EM_RULES_LIBFIX) | EM_R_CDLIB;

    // |x|^y for a fractional exponent in both libraries (measured:
    // (-1000)^-1.5 a Quick 2/65536); the sign of a
    // whole odd exponent kept by the C library (#1189) only
    CHECK(tsr("w^c", "w.w=-1000 c.f=-1.5", EM_DQ) == "00000002");
    CHECK(tsr("w^c", "w.w=-1000 c.w=3", EM_DQ) == "80000000");
    CHECK(expr("w^c", "w.w=-1000 c.w=3").value(EM_DQ, pcd) == "7FFFFFFF");
    // a whole Mod calls modlib: the CD's sign rule with the CD's libraries;
    // a constant Mod is folded by the port's floor Mod, also a Long one
    // under a Long destination (single-expression-emitter task 5.4)
    CHECK(tsr("w MOD b", "w.w=-7 b.b=-3", EM_DL) == "-1");
    CHECK(expr("w MOD b", "w.w=-7 b.b=-3").value(EM_DL, pcd) == "-4");
    CHECK(expr("-1000 MOD -3", "").value(EM_DL, pcd) == "-1");
    CHECK(expr("-1000 MOD 3", "").value(EM_DL, pcd) == "2");
    CHECK(expr("-1000 MOD -3", "").value(EM_DW, pcd) == "-1");
    CHECK(expr("-3 MOD -3", "").value(EM_DW, pcd) == "0");
    // a bit operator of a Quick held as a Quick: the CD's quicktofloat
    // gives 0 as $80 (#146); with a Long operand a Long operation
    CHECK(tsr("w AND q", "w.w=1000 q=1.5", EM_DF) == "00000000");
    CHECK(expr("w AND q", "w.w=1000 q=1.5").value(EM_DF, pcd) == "00000080");
    CHECK(expr("l AND q", "l.l=100000 q=1.5").value(EM_DF, pcd) == "00000000");
    // the original compiler with the C libraries: modlib's floor Mod (#1197)
    CHECK(expr("b MOD l", "b.b=3 l.l=100000").value(EM_DQ, EM_RULES_ORIG) == "00030000");
    CHECK(expr("b MOD l", "b.b=3 l.l=100000").value(EM_DQ, EM_R_1197) == "86A30000");
    // Fixed (#1237): the one DIVS overflow of two Words, -32768 MOD -1: the
    // port's modlib returns the remainder 0 (domodword's BVS path: swap,
    // clr.w; the quotient wrapped to 16 bits in the high word, d0 =
    // $80000000), the CD's original library keeps the overflow and gives -2
    CHECK(expr("w MOD m1", "w.w=-32768 m1.w=-1").value(EM_DW, NOW) == "0");
    CHECK(expr("w MOD m1", "w.w=-32768 m1.w=-1").value(EM_DW, EM_RULES_ORIG) == "-2");
    // domodquick on the whole parts -32768 and -1 (q=-32768.0 p=-1.0)
    CHECK(expr("q MOD p", "q=-32768 p=-1").value(EM_DQ, NOW) == "00000000");
    CHECK(expr("q MOD p", "q=-32768 p=-1").value(EM_DQ, EM_RULES_ORIG) == "FFFE0000");
}

// #1232: the model stopped with SIGFPE on (1.25/1000)^7 under a whole
// destination (an exact rational whose denominator wrapped to 0); under
// these rules the tiny Float is cut towards zero whatever SPPow's last bits
TEST_CASE("exprmatrix model: no crash on a tiny power under a whole destination (#1232)", "[exprmatrix]")
{
    for (enum em_ctx c : { EM_DB, EM_DW, EM_DL }) {
        for (uint64_t r : { (uint64_t)EM_RULES_ORIG, (uint64_t)EM_RULES_PORTFIX }) {
            CHECK(!expr("(1.25/1000)^7", "").value(c, r).empty());
            CHECK(!expr("(q/1000)^7", "q=1.25").value(c, r).empty());
        }
        CHECK(tsr("(1.25/1000)^7", "", c) == "0");
        CHECK(tsr("(q/1000)^7", "q=1.25", c) == "0");
    }
}

// the broken variant (ctest exprmatrix_model_tsr_broken, WILL_FAIL): a wrong
// expectation, the value a destination that changed the computation would
// give, must fail
TEST_CASE("exprmatrix model: TSR, a deliberately wrong expectation", "[.][tsr-broken]")
{
    CHECK(tsr("(7/2)*2", "", EM_DL) == "7");
}

// Q10 of type-system-rework, way 1 ("2026-11-30 type-system-rework: review
// 1's questions"): with the measured Float powers (em_matrix.pows) the
// rework's model converts SPPow's result where the conversion is not the
// one before the rework (EM_F_POWCONV) and at an index; else "?c", "?"
TEST_CASE("exprmatrix model: TSR, the conversion of a measured power (Q10)", "[exprmatrix][tsr]")
{
    static const char *const D = "values A l=100000\ncounts A b=2\nvalues B l=-100000 b=-3\ncounts B b=3\n"
                                 "values J b=-3\ncounts J b=3\nblock p\n"
                                 "cell A dl ^ l b\ncell A dw ^ l b\ncell A df ^ l b\n"
                                 "cell B dl ^ l b\ncell B df ^ l b\ncell B dq ^ b b\ncell B df ^ b b\n"
                                 "cell J df ^ b b\ncell J i1 ^ b b\n";
    // 1.95's measured powers: 100000^2 $9502EE62 (9999988736), the sign
    // dropped (#1189): (-100000)^3 $E35FBC72, (-3)^3 $D8000345 (27.0000057)
    static const struct { const char *key; uint32_t bits; } P[] = {
        { "df-pow-l-b-A", 0x9502ee62 }, { "df-pow-l-b-B", 0xe35fbc72 }, { "df-pow-b-b-B", 0xd8000345 } };
    struct em_matrix m;
    char *e = nullptr;
    std::vector<struct em_pow> pows;
    const uint64_t T = EM_RULES_TSR, TCD = (EM_RULES_TSR & ~EM_RULES_LIBFIX) | EM_R_CDLIB;

    REQUIRE(em_parse(D, std::strlen(D), "p.txt", &m, &e) == 0);
    auto val = [&](const char *key, uint64_t rules, int checked = 0) {
        struct em_value v;

        for (size_t i = 0; i < m.ncells; i++)
            if (!std::strcmp(m.cells[i].key, key)) {
                em_model(&m, &m.cells[i], rules, checked, &v);
                return std::string(v.text);
            }
        return std::string("(no cell)");
    };
    for (const auto &p : P)
        for (size_t i = 0; i < m.ncells; i++)
            if (!std::strcmp(m.cells[i].key, p.key)) {
                struct em_value v;

                em_model(&m, &m.cells[i], EM_RULES_ORIG, 0, &v);
                pows.push_back({ v.sig, p.bits });
            }
    std::sort(pows.begin(), pows.end(), [](const em_pow &a, const em_pow &b) { return a.sig < b.sig; });
    // without them: not known
    CHECK(val("dl-pow-l-b-A", T) == "?c");
    CHECK(val("i1-pow-b-b-J", T, 1) == "?");
    m.pows = pows.data();
    m.npows = pows.size();
    // beyond the Long range cut towards zero and wrapped (I8), a Word its low bits
    CHECK(val("dl-pow-l-b-A", T) == "1410054144");
    CHECK(val("dl-pow-l-b-A", TCD) == "1410054144");
    CHECK(val("dw-pow-l-b-A", T) == "-18432");
    // the sign of #1189 with the C libraries, none with the CD's
    CHECK(val("dl-pow-l-b-B", T) == "268435456");
    CHECK(val("dl-pow-l-b-B", TCD) == "-268435456");
    // an index: -27 outside the array with the C libraries, element 27 with the CD's
    CHECK(val("i1-pow-b-b-J", T, 1) == "!runtime");
    CHECK(val("i1-pow-b-b-J", T, 0) == "!outside");
    CHECK(val("i1-pow-b-b-J", TCD, 1) == "433");
    // a Quick inside its range: the conversion before the rework (cut
    // towards zero), not taken from the measured power
    CHECK(val("dq-pow-b-b-B", T) == "?-");
    // the rules before the rework do not use them
    CHECK(val("dl-pow-l-b-A", EM_RULES_ORIG) == "2147483647");
    m.pows = nullptr;
    m.npows = 0;
    em_free(&m);
}
