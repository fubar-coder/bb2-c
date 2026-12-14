// test_exprarith - the arithmetic of the formats blitz2 computes in
// (programs/blitz2/src/exprarith.c): every routine against the values of
// the expression matrix's model (tools/lib/exprmatrix/model.c, its own
// implementation of the 68k routines): by the rules of type-system-rework
// (EM_RULES_TSR) the whole numbers one step wider, 48.16 with its cut down
// and the conversion to the destination (a whole number rounded down, a
// Quick saturated), the exact Quick Mod, a division by 0 trapping; by the
// port's rules before the rework (EM_RULES_PORTNOW) 16.16 (qmul, qdivide
// with its last bit),
// today's Quick Mod, the routines of #1178 and the whole-number operations
// in their own type; for random operands and the edge values (a divisor 0,
// the largest numbers); and the casts and the fast-path test on their own.
// By D-059 (tests cover the code paths, not every combination) the sweeps
// take chosen values instead of every one of a 16-bit range: the ends, 0,
// +-1, +-2, around every power of two, both signs (word_values, each_quick),
// and a few hundred fixed pseudo random operands; the line and branch
// coverage of exprarith.c is the same as that of the former sweeps.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <regex>
#include <string>
#include <utility>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "exprarith.h"
#include "exprmatrix.h"
}
#include "compilerlib_bodies.h"

namespace {

const uint64_t TSR = EM_RULES_TSR, NOW = EM_RULES_PORTNOW;

// the value text the model gives for text under ctx by rules
std::string model(const char *text, const std::string &vars, enum em_ctx ctx, uint64_t rules)
{
    struct em_expr *x = nullptr;
    char *err = nullptr;
    struct em_exprval v;

    if (em_expr_parse(text, vars.c_str(), &x, &err)) {
        std::string e = std::string("(parse: ") + (err ? err : "out of memory") + ")";
        std::free(err);
        return e;
    }
    em_expr_eval(x, ctx, rules, &v);
    em_expr_free(x);
    return v.v.text;
}

// a 16.16 value of raw bits as exact decimal text (1/65536 = 5^16/10^16)
std::string q16text(int32_t raw)
{
    uint32_t m = raw < 0 ? (uint32_t)-(int64_t)raw : (uint32_t)raw;
    char s[48];

    std::snprintf(s, sizeof s, "%s%u.%016llu", raw < 0 ? "-" : "", m >> 16,
                  (unsigned long long)(m & 0xffff) * 152587890625ull);
    return s;
}

std::string hex(int32_t v)
{
    char s[16];

    std::snprintf(s, sizeof s, "%08X", (unsigned)v);
    return s;
}

std::string dec(int32_t v)
{
    return std::to_string(v);
}

// the model's text of a value r of a destination (DB DW DL: decimal of the
// type's bits; DQ: the raw bits), a trap "!trap"
std::string dest(enum em_ctx ctx, int32_t r, unsigned flags)
{
    if (flags & EXA_TRAP)
        return "!trap";
    switch (ctx) {
    case EM_DB: return dec((int8_t)r);
    case EM_DW: return dec((int16_t)r);
    case EM_DL: return dec(r);
    default: return hex(r);
    }
}

// a 48.16 value v converted to the destination ctx by the rules of
// type-system-rework: a Quick saturated, a whole number rounded down
int32_t to_dest(enum em_ctx ctx, int64_t v, unsigned *f)
{
    return ctx == EM_DQ ? exprarith_q48_quick(v, f) : exprarith_q48_floor(v, ET_LONG, f);
}

struct rng {
    uint32_t s = 20261125;
    uint32_t next()
    {
        s = s * 1103515245u + 12345u;
        return s ^ (s >> 15);
    }
    // a Quick's bits of any size, now and then a whole one or 0
    int32_t quick(int i)
    {
        int32_t v = (int32_t)next() >> (next() % 24);

        if (i % 37 == 0)
            return 0;
        if (i % 11 == 0)
            v &= ~0xffff;
        return v;
    }
    int32_t whole(int bits)
    {
        return (int32_t)next() >> (32 - bits);
    }
};

const char *opname(unsigned op)
{
    switch (op) {
    case ETO_ADD: return "+";
    case ETO_SUB: return "-";
    case ETO_MUL: return "*";
    case ETO_DIV: return "/";
    default: return " MOD ";
    }
}

} // namespace

TEST_CASE("exprarith: 16.16 as today's routines (qmul, qdivide, + -)", "[exprarith]")
{
    // the port's rules before the rework: two Quicks in 16.16; the
    // rework computes them in 48.16
    // (the next case)
    rng g;
    int differ = 0;

    for (int i = 0; i < 1500; i++) {
        int32_t a = g.quick(i + 1), b = g.quick(i);
        std::string vars = "q=" + q16text(a) + " p=" + q16text(b);

        for (unsigned op : { ETO_ADD, ETO_SUB, ETO_MUL, ETO_DIV }) {
            std::string text = std::string("q") + opname(op) + "p";
            unsigned f = 0;
            std::string mine = hex(exprarith_q16(op, a, b, &f));
            std::string m = model(text.c_str(), vars, EM_DQ, NOW);

            if (m != mine && differ++ < 10)
                FAIL_CHECK(text + " " + vars + ": the model " + m + ", exprarith " + mine);
        }
    }
    CHECK(differ == 0);
    // qdivide's last bit: 1/3.25 is $00004EC5 (exact $00004EC4)
    unsigned f = 0;
    CHECK(exprarith_q16(ETO_DIV, 0x10000, 0x34000, &f) == 0x4ec5);
    // a divisor 0: qdivide's value, the largest number with the
    // dividend's sign (#200), no trap
    CHECK(exprarith_q16(ETO_DIV, 0x10000, 0, &f) == 0x7fffffff);
    CHECK(exprarith_q16(ETO_DIV, -0x10000, 0, &f) == (int32_t)0x80000001);
    CHECK(f == EXA_DIV0);
}

TEST_CASE("exprarith: two Quicks in 48.16, saturated to a Quick (TSR)", "[exprarith]")
{
    // the rework: an operation of Quicks in 48.16, a product or quotient
    // cut down to 1/65536, the value to a Quick destination saturated, a
    // division by 0 the largest Quick with the dividend's sign
    rng g;
    int differ = 0;

    for (int i = 0; i < 1500; i++) {
        int32_t a = g.quick(i + 1), b = g.quick(i);
        std::string vars = "q=" + q16text(a) + " p=" + q16text(b);

        for (unsigned op : { ETO_ADD, ETO_SUB, ETO_MUL, ETO_DIV }) {
            std::string text = std::string("q") + opname(op) + "p";
            unsigned f = 0;
            int64_t v = exprarith_q48_down(op, exprarith_q16_q48(a), exprarith_q16_q48(b), &f);

            if (f & EXA_DIV0)
                v = exprarith_q48_div0(exprarith_q16_q48(a), ET_QUICK);     // q48divq's value
            // H(a): a + or - converted to a Quick wraps, a product or
            // quotient saturates
            std::string mine = dest(EM_DQ,
                                    op == ETO_ADD || op == ETO_SUB ? (int32_t)(uint32_t)(uint64_t)v
                                                                   : exprarith_q48_quick(v, &f),
                                    f);
            std::string m = model(text.c_str(), vars, EM_DQ, TSR);

            if (m != mine && differ++ < 10)
                FAIL_CHECK(text + " " + vars + ": the model " + m + ", exprarith " + mine);
        }
    }
    CHECK(differ == 0);
}

TEST_CASE("exprarith: the Quick Mod, exact (TSR) and today's (domodquick)", "[exprarith]")
{
    rng g;
    int differ = 0;

    for (int i = 0; i < 1500; i++) {
        int32_t a = g.quick(i + 1), b = g.quick(i);
        std::string vars = "q=" + q16text(a) + " p=" + q16text(b);
        unsigned f = 0, ft = 0;
        int32_t exact = exprarith_q16(ETO_MOD, a, b, &f);
        std::string m = model("q MOD p", vars, EM_DQ, TSR), mine = dest(EM_DQ, exact, f);

        // the rework: the exact floor Mod (#1197), a divisor 0 the trap
        if (m != mine && differ++ < 10)
            FAIL_CHECK("q MOD p " + vars + ": the model (TSR) " + m + ", exprarith " + mine);
        // the port's rules before it keep today's sign rule (the divisor
        // added to a negative remainder): with a positive divisor the floor
        // Mod, checked below for a negative one
        if (b < 0)
            continue;
        int32_t today = exprarith_qmod_today(a, b, &ft);
        std::string n = model("q MOD p", vars, EM_DQ, NOW);
        // today's Mod gives a Word, the destination takes it as a Quick
        std::string mine_now = dest(EM_DQ, (int32_t)((uint32_t)today << 16), ft);

        if (n != mine_now && differ++ < 10)
            FAIL_CHECK("q MOD p " + vars + ": the model (today) " + n + ", exprarith " + mine_now);
    }
    CHECK(differ == 0);
    unsigned f = 0;
    // q Mod 0.5 exact (today it traps: the divisor's whole part is 0)
    CHECK(exprarith_q16(ETO_MOD, 0x78000, 0x8000, &f) == 0);
    CHECK(f == 0);
    exprarith_qmod_today(0x78000, 0x8000, &f);
    CHECK(f == EXA_TRAP);
    // the floor Mod (#1197): -7 Mod 2 is 1, 7 Mod -3 is -2, -7 Mod -3 is
    // -1, -7.5 Mod -2 is -1.5 (today's rule: 1, 1, -4, -3.5)
    f = 0;
    CHECK(exprarith_q16(ETO_MOD, -7 * 65536, 2 * 65536, &f) == 65536);
    CHECK(exprarith_q16(ETO_MOD, 7 * 65536, -3 * 65536, &f) == -2 * 65536);
    CHECK(exprarith_q16(ETO_MOD, -7 * 65536, -3 * 65536, &f) == -65536);
    CHECK(exprarith_q16(ETO_MOD, -0x78000, -2 * 65536, &f) == -0x18000);
    CHECK(exprarith_qmod_today(7 * 65536, -3 * 65536, &f) == -2);
    CHECK(exprarith_qmod_today(-7 * 65536, -3 * 65536, &f) == -1);
    CHECK(f == 0);
    // Fixed (#1237): domodquick's whole parts -32768 and -1 (-32768.0 Mod
    // -1.0): the one DIVS overflow of two Words, the remainder 0
    CHECK(exprarith_qmod_today((int32_t)0x80000000, (int32_t)0xffff0000, &f) == 0);
    CHECK(f == 0);
}

TEST_CASE("exprarith: 48.16 converted to the destination (TSR)", "[exprarith]")
{
    // a Long and a Quick: 48.16, a product or quotient cut down to
    // 1/65536, the value to a Long, Word or Byte rounded down (keeping its
    // low bits), to a Quick saturated
    rng g;
    int differ = 0, compared = 0;

    for (int i = 0; i < 1200; i++) {
        int32_t l = g.whole(1 + (int)(g.next() % 24)), q = g.quick(i);

        if (i % 53 == 0)
            l = 0;
        std::string vars = "l.l=" + dec(l) + " q=" + q16text(q);
        for (unsigned op : { ETO_ADD, ETO_SUB, ETO_MUL, ETO_DIV, ETO_MOD })
            for (int order = 0; order < 2; order++) {
                std::string text = order ? std::string("q") + opname(op) + "l" : std::string("l") + opname(op) + "q";
                int64_t x = exprarith_whole_q48(l), y = exprarith_q16_q48(q);

                if (order)
                    std::swap(x, y);
                for (enum em_ctx ctx : { EM_DL, EM_DQ, EM_DW, EM_DB }) {
                    unsigned f = 0;
                    int64_t v = exprarith_q48_down(op, x, y, &f);

                    // a divisor 0: the wanted type's largest value
                    if (f & EXA_DIV0)
                        v = exprarith_q48_div0(x, ctx == EM_DL   ? ET_LONG
                                                  : ctx == EM_DQ ? ET_QUICK
                                                  : ctx == EM_DW ? ET_WORD
                                                                 : ET_BYTE);
                    // H(a): a + or - converted to a Quick wraps
                    int32_t d = ctx == EM_DQ && (op == ETO_ADD || op == ETO_SUB) ? (int32_t)(uint32_t)(uint64_t)v
                                                                              : to_dest(ctx, v, &f);
                    std::string mine = (f & EXA_TRAP) ? "!trap" : dest(ctx, d, 0);
                    std::string m = model(text.c_str(), vars, ctx, TSR);

                    compared++;
                    if (m != mine && differ++ < 10)
                        FAIL_CHECK(text + " " + vars + " " + em_ctx_name(ctx) + ": the model " + m + ", exprarith "
                                   + mine);
                }
            }
    }
    CHECK(differ == 0);
    CHECK(compared > 35000);
    // a division by 0: the largest value of the wanted type with the
    // dividend's sign (the decision of 2026-11-30, "division and Mod by a
    // run-time 0 after review 1"); a Mod by 0: the division trap
    unsigned f = 0;
    CHECK(exprarith_q48(ETO_DIV, -100 * 65536, 0, &f) == -(int64_t)0x7fffffff * 65536);
    CHECK(f == EXA_DIV0);
    CHECK(exprarith_q48_div0(-100 * 65536, ET_QUICK) == -0x7fffffff);
    CHECK(exprarith_q48_div0(0, ET_QUICK) == 0x7fffffff);
    CHECK(exprarith_q48_div0(5, ET_WORD) == (int64_t)32767 * 65536);
    CHECK(exprarith_q48_div0(-5, ET_BYTE) == (int64_t)-127 * 65536);
    CHECK(exprarith_q48_div0(-5, ET_LONG) == -(int64_t)0x7fffffff * 65536);
    f = 0;
    exprarith_q48(ETO_MOD, 100000LL * 65536, 0, &f);
    CHECK(f == EXA_TRAP);
    // the floor Mod (#1197): 100000 Mod -3 is -2, -100000 Mod -3 is -1
    f = 0;
    CHECK(exprarith_q48(ETO_MOD, 100000LL * 65536, -3 * 65536, &f) == -2 * 65536);
    CHECK(exprarith_q48(ETO_MOD, -100000LL * 65536, -3 * 65536, &f) == -65536);
    CHECK(exprarith_q48(ETO_MOD, -100000LL * 65536, 3 * 65536, &f) == 2 * 65536);
    CHECK(f == 0);
    // the product keeps its 48 bits (q*q2*l: 300*300*2 = 180000)
    f = 0;
    int64_t p = exprarith_q48(ETO_MUL, exprarith_q16_q48(300 << 16), exprarith_q16_q48(300 << 16), &f);
    p = exprarith_q48(ETO_MUL, p, exprarith_whole_q48(2), &f);
    CHECK(exprarith_q48_floor(p, ET_LONG, &f) == 180000);
    CHECK(f == 0);
}

TEST_CASE("exprarith: 48.16 chains keep a 48-bit whole part (TSR)", "[exprarith]")
{
    // an intermediate beyond 32 bits keeps its whole part: the chains with
    // a Long and Quicks, every * and / cut down, the value to a Long or
    // Word rounded down, to a Quick saturated (a + or - chain wrapped)
    rng g;
    int differ = 0, compared = 0;

    for (int i = 0; i < 1500; i++) {
        int32_t l = g.whole(1 + (int)(g.next() % 31)), l2 = g.whole(1 + (int)(g.next() % 20)), q = g.quick(i),
                p = g.quick(i + 5);

        if (i % 47 == 0)
            l2 = 0;
        // a division by 0: the cases above
        if (!l2 || !q)
            continue;
        std::string vars = "l.l=" + dec(l) + " l2.l=" + dec(l2) + " q=" + q16text(q) + " p=" + q16text(p);
        for (enum em_ctx ctx : { EM_DL, EM_DW, EM_DQ }) {
            int64_t L = exprarith_whole_q48(l), L2 = exprarith_whole_q48(l2), Q = exprarith_q16_q48(q),
                    P = exprarith_q16_q48(p);
            unsigned f = 0;
            auto op = [&](unsigned o, int64_t a, int64_t b) { return exprarith_q48_down(o, a, b, &f); };
            const struct {
                const char *text;
                int64_t v;
                bool chain;     // a + or - at the top: wraps to a Quick (H(a))
            } forms[] = {
                { "l*q/l2", op(ETO_DIV, op(ETO_MUL, L, Q), L2), false },
                { "l*q*p", op(ETO_MUL, op(ETO_MUL, L, Q), P), false },
                { "l*q-l2*p", op(ETO_SUB, op(ETO_MUL, L, Q), op(ETO_MUL, L2, P)), true },
                { "(l+q)*p", op(ETO_MUL, op(ETO_ADD, L, Q), P), false },
                { "l/q+l2", op(ETO_ADD, op(ETO_DIV, L, Q), L2), true },
                { "(l*q) MOD l2", op(ETO_MOD, op(ETO_MUL, L, Q), L2), false },
                { "q*p+l", op(ETO_ADD, op(ETO_MUL, Q, P), L), true },
            };

            for (const auto &fm : forms) {
                int32_t d = ctx == EM_DQ && fm.chain ? (int32_t)(uint32_t)(uint64_t)fm.v : to_dest(ctx, fm.v, &f);
                std::string m = model(fm.text, vars, ctx, TSR), mine = dest(ctx, d, 0);

                compared++;
                if (m != mine && differ++ < 10)
                    FAIL_CHECK(std::string(fm.text) + " " + vars + " " + em_ctx_name(ctx) + ": the model " + m
                               + ", exprarith " + mine);
            }
        }
    }
    CHECK(differ == 0);
    CHECK(compared > 22000);
    CHECK(model("l*q/l2", "l.l=2000000000 q=2 l2.l=4", EM_DL, TSR) == "1000000000");
    // the cut of a product or quotient rounds down, the value is the exact
    // one rounded down once
    const std::string tiny = "q=-0.5 p=" + q16text(1) + " l.l=5";
    CHECK(model("q*p+l", tiny, EM_DL, TSR) == "4");
    CHECK(model("l*p*q", tiny, EM_DW, TSR) == "-1");
    CHECK(model("q/l+l2", "q=-1.5 l.l=100000 l2.l=0", EM_DW, TSR) == "-1");
    // a / at the top rounded down as well (spec: "A quotient at the top")
    CHECK(model("q/l", "q=-1.5 l.l=100000", EM_DW, TSR) == "-1");
    CHECK(model("q/l", "q=-1.5 l.l=100000", EM_DL, TSR) == "-1");
    unsigned f = 0;
    CHECK(exprarith_q48_down(ETO_MUL, -0x8000, 1, &f) == -1);
    CHECK(exprarith_q48(ETO_MUL, -0x8000, 1, &f) == 0);
    CHECK(exprarith_q48_down(ETO_DIV, -3 * 65536, exprarith_whole_q48(2), &f) == -0x18000);
    CHECK(exprarith_q48_down(ETO_DIV, -1, exprarith_whole_q48(3), &f) == -1);
}

TEST_CASE("exprarith: the routines of #1178 (today's rules)", "[exprarith]")
{
    // today: a Quick under a Long type so far by mixmult, qqmult, lqdiv,
    // longdiv (mixedop): the cells r.l=l*q, q*l, l/q, q/l, q*p, l+q
    rng g;
    int differ = 0;
    static const struct {
        const char *text;
        unsigned op;
        int lq, rq;
    } forms[] = {
        { "l*q", ETO_MUL, 0, 1 }, { "q*l", ETO_MUL, 1, 0 }, { "l/q", ETO_DIV, 0, 1 }, { "q/l", ETO_DIV, 1, 0 },
        { "q*p", ETO_MUL, 1, 1 }, { "q/p", ETO_DIV, 1, 1 }, { "l+q", ETO_ADD, 0, 1 }, { "q-l", ETO_SUB, 1, 0 },
    };

    for (int i = 0; i < 1500; i++) {
        int32_t l = g.whole(1 + (int)(g.next() % 31)), q = g.quick(i), p = g.quick(i + 3);

        if (i % 41 == 0)
            l = 0;
        std::string vars = "l.l=" + dec(l) + " q=" + q16text(q) + " p=" + q16text(p);
        for (const auto &fm : forms) {
            int32_t a = fm.lq ? q : l, b = fm.rq ? (fm.lq ? p : q) : l;
            unsigned f = 0;
            std::string mine = dec(exprarith_mixed(fm.op, a, fm.lq, b, fm.rq, &f));
            std::string m = model(fm.text, vars, EM_DL, NOW);

            if (m != mine && differ++ < 10)
                FAIL_CHECK(std::string(fm.text) + " " + vars + ": the model " + m + ", exprarith " + mine);
        }
    }
    CHECK(differ == 0);
    unsigned f = 0;
    CHECK(exprarith_mixed(ETO_DIV, -100, 0, 0, 1, &f) == -2147483647);
    CHECK(exprarith_mixed(ETO_DIV, -65536, 1, 0, 0, &f) == -32767);
}

TEST_CASE("exprarith: whole numbers as today's code", "[exprarith]")
{
    // Byte, Word and Long operations: by the port's rules before the
    // rework in their own type (a wanted type of the operands' size; Print
    // shows the handler's result type); by the rework one step wider, the
    // Long code of the extended operands (a / towards zero, the floor Mod,
    // a division by 0 of Word-range values the trap, of Longs ldivlib's
    // value, a Long Mod by 0 the dividend), the destination keeping its bits
    rng g;
    int differ = 0;
    static const struct {
        unsigned t;
        const char *a, *b;
        enum em_ctx ctx;
    } kinds[] = {
        { ET_BYTE, "b", "c", EM_DB }, { ET_WORD, "w", "v", EM_DW }, { ET_LONG, "l", "m", EM_DL },
        { ET_WORD, "w", "v", EM_PRINT }, { ET_BYTE, "b", "c", EM_PRINT },
    };

    for (int i = 0; i < 1500; i++) {
        for (const auto &k : kinds) {
            int bits = k.t == ET_BYTE ? 8 : k.t == ET_WORD ? 16 : 32;
            int32_t a = g.whole(bits), b = g.whole(1 + (int)(g.next() % bits));
            char ty = k.t == ET_BYTE ? 'b' : k.t == ET_WORD ? 'w' : 'l';

            if (i % 29 == 0)
                b = 0;
            std::string vars = std::string(k.a) + "." + ty + "=" + dec(a) + " " + k.b + "." + ty + "=" + dec(b);
            for (unsigned op : { ETO_ADD, ETO_SUB, ETO_MUL, ETO_DIV, ETO_MOD }) {
                std::string text = std::string(k.a) + opname(op) + k.b;
                unsigned f = 0;

                unsigned ft = 0;
                int32_t rt = exprarith_whole(op, ET_LONG, a, b, &ft);

                // a / or Mod of two values in the Word range by 0: the
                // inline DIVS.W and domodword trap (a Long's: ldivlib's
                // value, the dividend)
                if ((op == ETO_DIV || op == ETO_MOD) && !b && k.t != ET_LONG)
                    ft |= EXA_TRAP;
                std::string mine_tsr = k.ctx != EM_PRINT ? dest(k.ctx, rt, ft) : (ft & EXA_TRAP) ? "!trap" : dec(rt);
                std::string mt = model(text.c_str(), vars, k.ctx, TSR);

                if (mt != mine_tsr && differ++ < 10)
                    FAIL_CHECK(text + " " + vars + " " + em_ctx_name(k.ctx) + ": the model (TSR) " + mt
                               + ", exprarith " + mine_tsr);
                // the port's rules before the rework keep today's sign rule
                // of Mod: the floor Mod (#1197) is checked below
                if (op == ETO_MOD && b < 0)
                    continue;
                int32_t r = exprarith_whole(op, k.t, a, b, &f);
                // Print shows a Byte result (- / Mod of Bytes) by its low byte
                bool byte = k.t == ET_BYTE && op != ETO_ADD && op != ETO_MUL;
                std::string mine = k.ctx != EM_PRINT ? dest(k.ctx, r, f)
                                   : (f & EXA_TRAP) ? "!trap"
                                                    : dec(byte ? (int8_t)r : r);

                std::string m = model(text.c_str(), vars, k.ctx, NOW);

                if (m != mine && differ++ < 10)
                    FAIL_CHECK(text + " " + vars + " " + em_ctx_name(k.ctx) + ": the model " + m + ", exprarith "
                               + mine);
            }
        }
    }
    CHECK(differ == 0);
    unsigned f = 0;
    // add.w then ext.l: the Word sum wraps
    CHECK(exprarith_whole(ETO_ADD, ET_WORD, 20000, 20000, &f) == -25536);
    // a Long division by 0: ldivide's value, the largest number with the
    // dividend's sign (#200); a Long Mod by 0: the dividend (domodlong);
    // a Word division by 0: the trap
    f = 0;
    CHECK(exprarith_whole(ETO_DIV, ET_LONG, -5, 0, &f) == -2147483647);
    CHECK(f == EXA_DIV0);
    f = 0;
    CHECK(exprarith_whole(ETO_MOD, ET_LONG, -7, 0, &f) == -7);
    CHECK(f == 0);
    f = 0;
    exprarith_whole(ETO_DIV, ET_WORD, 7, 0, &f);
    CHECK(f == EXA_TRAP);
    // the floor Mod (#1197) in every type (today's rule: 1, -4, -400000)
    f = 0;
    CHECK(exprarith_whole(ETO_MOD, ET_LONG, -7, 2, &f) == 1);
    CHECK(exprarith_whole(ETO_MOD, ET_BYTE, 7, -3, &f) == -2);
    CHECK(exprarith_whole(ETO_MOD, ET_WORD, -7, -3, &f) == -1);
    CHECK(exprarith_whole(ETO_MOD, ET_LONG, -700000, -300000, &f) == -100000);
    CHECK(exprarith_whole(ETO_MOD, ET_LONG, 700000, -300000, &f) == -200000);
    CHECK(exprarith_whole(ETO_MOD, ET_LONG, -6, -3, &f) == 0);
    CHECK(f == 0);
    // Fixed (#1237): the one DIVS overflow of two Words, -32768 Mod -1, is
    // the remainder 0 (domodword's BVS path: swap, clr.w), not -1
    CHECK(exprarith_whole(ETO_MOD, ET_WORD, -32768, -1, &f) == 0);
    CHECK(f == 0);
}

TEST_CASE("exprarith: the casts and the fast-path test", "[exprarith]")
{
    unsigned f = 0;

    CHECK(exprarith_narrow(exprarith_q16_q48((int32_t)0x80000000)));
    CHECK(exprarith_narrow(exprarith_whole_q48(-32768)));
    CHECK(!exprarith_narrow(exprarith_whole_q48(32768)));
    CHECK(!exprarith_narrow(exprarith_whole_q48(100000)));
    CHECK(exprarith_q48_q16(exprarith_whole_q48(5), &f) == 5 << 16);
    CHECK(f == 0);
    exprarith_q48_q16(exprarith_whole_q48(40000), &f);
    CHECK(f == EXA_OVF);
    f = 0;
    CHECK(exprarith_q48_floor(-0x18000, ET_LONG, &f) == -2);
    CHECK(exprarith_q48_floor(exprarith_whole_q48(300), ET_BYTE, &f) == 300);   // the low word
    CHECK(f == EXA_OVF);
    f = 0;
    CHECK(exprarith_q16_floor(-0x8000, ET_WORD, &f) == -1);
    CHECK(exprarith_whole_q16(-3, &f) == (int32_t)0xfffd0000);
    CHECK(f == 0);
    exprarith_whole_q16(32768, &f);
    CHECK(f == EXA_OVF);
}

// ------------------------------------------------- the fast paths (task 4.3)
// The inline code of eval.c's p5fast step by step, on the 68000's word
// operations (DIVU, MULU of words, swap), against exprarith_q48: a 16.16
// value divided by a whole constant 2 <= |d| <= 65535 (P5F_NDIV), times a
// constant below 1 (P5F_NMULF), times a Word (P5F_WMUL).

namespace {

uint32_t mag32(int32_t a)
{
    return a < 0 ? 0u - (uint32_t)a : (uint32_t)a;
}

// P5F_NDIV: two DIVU of |A| by d, the sign, a negative quotient with a
// remainder one lower (the cut down, #1221)
int32_t fast_ndiv(int32_t a, int32_t d)
{
    uint32_t s = mag32(a), dm = mag32(d), t;
    uint32_t hi = s >> 16, lo = s & 0xffff, q1, q2;

    t = hi;                                     // moveq #0 : move.w
    q1 = (t / dm) & 0xffff;                     // divu.w: t = r1:q1
    t = ((t % dm) << 16) | lo;                  // move.w, swap, move.w: r1:lo
    q2 = (t / dm) & 0xffff;
    s = (q1 << 16) | q2;
    if ((a < 0) != (d < 0)) {
        if (t % dm)
            s++;                                // swap Dt, tst.w Dt, addq.l #1
        s = 0u - s;
    }
    return (int32_t)s;
}

// P5F_NMULF: (al * |X|) >> 16 + ah * |X|, the sign; a negative product with
// cut bits one lower (the cut down, #1221)
int32_t fast_nmulf(int32_t a, int32_t x)
{
    uint32_t s = mag32(a), xm = mag32(x) & 0xffff;
    uint32_t t = ((s & 0xffff) * xm) >> 16, cutbits = ((s & 0xffff) * xm) & 0xffff;
    uint32_t r = (s >> 16) * xm + t;

    if ((int32_t)((uint32_t)a ^ (uint32_t)x) < 0) {
        r = 0u - r;
        if (cutbits)
            r--;                                // tst.w Dx, subq.l #1
    }
    return (int32_t)r;
}

// P5F_WMUL: ah * |w| << 16 + al * |w| in 64 bits (the carry by addx), the
// sign of ah eor w applied in 64 bits
int64_t fast_wmul(int32_t a, int16_t w)
{
    uint32_t s = mag32(a);
    uint16_t wm = (uint16_t)(w < 0 ? -(int32_t)w : w);
    uint32_t t = (s >> 16) * wm, lo = (s & 0xffff) * wm;
    uint32_t hi = t >> 16, sh = t << 16;
    uint32_t l2 = lo + sh;

    hi += l2 < lo;
    uint64_t v = ((uint64_t)hi << 32) | l2;
    if ((int16_t)((uint16_t)((uint32_t)a >> 16) ^ (uint16_t)w) < 0)
        v = 0 - v;
    return (int64_t)v;
}

int64_t q48(unsigned op, int64_t a, int64_t b)
{
    unsigned f = 0;

    return exprarith_q48(op, a, b, &f);
}

// the same cut down (#1221)
int64_t q48d(unsigned op, int64_t a, int64_t b)
{
    unsigned f = 0;

    return exprarith_q48_down(op, a, b, &f);
}

uint32_t rnd32(uint64_t &s)
{
    s = s * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(s >> 32);
}

// D-059: the values of lo..hi that the tests of the 16-bit and 8-bit
// operations take instead of every one: a range of up to 256 values whole;
// else the ends, 0, +-1, +-2, around every power of two (2^k - 1, 2^k,
// 2^k + 1, both signs) and 24 fixed random ones
std::vector<int32_t> word_values(int lo, int hi)
{
    std::vector<int32_t> v;
    uint64_t s = 0x70b0ull + (uint64_t)(hi - lo);

    if (hi - lo < 256) {
        for (int a = lo; a <= hi; a++)
            v.push_back(a);
        return v;
    }
    for (int a : { lo, hi, 0, 1, -1, 2, -2 })
        v.push_back(a);
    for (int k = 2; k < 16; k++)
        for (int d : { -1, 0, 1 })
            for (int sg : { 1, -1 })
                if (sg * ((1 << k) + d) >= lo && sg * ((1 << k) + d) <= hi)
                    v.push_back(sg * ((1 << k) + d));
    for (int i = 0; i < 24; i++)
        v.push_back(lo + (int)(rnd32(s) % (uint32_t)(hi - lo + 1)));
    return v;
}

// the 16.16 values of the test (D-059: the chosen whole parts, not all 65536):
// 0, every 2^k - 1, 2^k, 2^k + 1 (the edges of every bit length), $FFFF and
// eight random ones, each with the fractions 0, 1, $7FFF, $8000, $FFFF and
// four random ones
template <typename F> bool each_quick(uint64_t &seed, F f)
{
    uint32_t frac[9] = { 0, 1, 0x7fff, 0x8000, 0xffff, 0, 0, 0, 0 };

    for (int i = 5; i < 9; i++)
        frac[i] = rnd32(seed) & 0xffff;
    std::vector<uint32_t> wholes = { 0, 0xffff };

    for (int k = 0; k < 16; k++)
        for (int d : { -1, 0, 1 })
            if ((1 << k) + d >= 0 && (1 << k) + d <= 0xffff)
                wholes.push_back((uint32_t)((1 << k) + d));
    for (int i = 0; i < 8; i++)
        wholes.push_back(rnd32(seed) & 0xffff);
    for (uint32_t w : wholes)
        for (uint32_t fr : frac)
            if (!f((int32_t)((w << 16) | fr)))
                return false;
    return true;
}

} // namespace

TEST_CASE("exprarith: the fast paths of p5fast equal q48div and q48mul", "[exprarith]")
{
    uint64_t seed = 0x4f3ull;
    const int32_t divs[] = { 2, 3, 10, -2, -3, 7, 100, 255, 256, 4096, 32767, 32768, 65535, -65535 };

    for (int32_t d : divs) {
        int32_t bad = 0;
        bool ok = each_quick(seed, [&](int32_t a) {
            int64_t v = q48d(ETO_DIV, exprarith_q16_q48(a), exprarith_whole_q48(d));
            if (v != (int64_t)fast_ndiv(a, d)) {
                bad = a;
                return false;
            }
            return true;
        });
        INFO("d ", d, " a ", bad);
        CHECK(ok);
    }
    // a constant below 1: its 16.16 value |X| < 65536 (0.5, -0.5, the
    // smallest, the largest, random)
    int32_t xs[24] = { 32768, -32768, 1, -1, 65535, -65535, 16384, 6554, -6553, 0 };
    for (int i = 10; i < 24; i++) {
        int32_t m = (int32_t)(rnd32(seed) % 65535) + 1;
        xs[i] = (rnd32(seed) & 1) ? -m : m;
    }
    for (int32_t x : xs) {
        int32_t bad = 0;
        bool ok = each_quick(seed, [&](int32_t a) {
            if (q48d(ETO_MUL, exprarith_q16_q48(a), exprarith_q16_q48(x)) != (int64_t)fast_nmulf(a, x)) {
                bad = a;
                return false;
            }
            return true;
        });
        INFO("x ", x, " a ", bad);
        CHECK(ok);
    }
    // a planted error is seen: the sign of a negative divisor dropped
    CHECK(q48d(ETO_DIV, exprarith_q16_q48(-0x30000), exprarith_whole_q48(-2)) != (int64_t)fast_ndiv(-0x30000, 2));
    // and the cut down left out
    CHECK(q48(ETO_DIV, exprarith_q16_q48(-0x30001), exprarith_whole_q48(2)) != (int64_t)fast_ndiv(-0x30001, 2));
    CHECK(q48(ETO_MUL, exprarith_q16_q48(-3), exprarith_q16_q48(0x8000)) != (int64_t)fast_nmulf(-3, 0x8000));
}

// package P4 (p5fast, P5F_SHR, P5F_SHL, P5F_SHLSAT): the 68000's steps
// asr.l #k (by 8 and the rest), lsl.l #k, and asl.l #k with the V flag and
// the saturation by the sign
static int32_t p4_asr(int32_t a, int k)
{
    for (; k > 0; k--)
        a = (int32_t)(a < 0 ? ~(~(uint32_t)a >> 1) : (uint32_t)a >> 1);
    return a;
}

static int32_t p4_asl_sat(int32_t a, int k)
{
    uint32_t v = (uint32_t)a;
    bool ovf = false;

    for (int i = 0; i < k; i++) {
        uint32_t n = v << 1;

        ovf |= ((n ^ v) & 0x80000000u) != 0;   // ASL: V when the sign bit changes
        v = n;
    }
    return ovf ? (a < 0 ? INT32_MIN : INT32_MAX) : (int32_t)v;
}

TEST_CASE("exprarith: the power-of-two shifts of p5fast equal q48div and q48mul (P4)", "[exprarith]")
{
    static const int32_t edge[] = { INT32_MIN, INT32_MAX, -1, 1, -0x10000, 0x10000, -0x8000, 0x3fffffff };
    rng g;
    int differ = 0;

    for (int i = 0; i < 300; i++) {
        int32_t a = i < 8 ? edge[i] : g.quick(i);

        for (int k = 1; k <= 16; k++) {
            unsigned f = 0;
            int64_t A = exprarith_q16_q48(a);
            // A / 2^k and A * 2^-k cut down: asr.l
            int64_t d = exprarith_q48_down(ETO_DIV, A, exprarith_whole_q48(1 << k), &f);
            int64_t m = exprarith_q48_down(ETO_MUL, A, (int64_t)65536 >> k, &f);

            if (k <= 15 && d != p4_asr(a, k) && differ++ < 10)
                FAIL_CHECK("q/2^k a=" + hex(a) + " k=" + std::to_string(k));
            if (m != p4_asr(a, k) && differ++ < 10)
                FAIL_CHECK("q*2^-k a=" + hex(a) + " k=" + std::to_string(k));
            if (k <= 15) {
                int64_t p = exprarith_q48_down(ETO_MUL, A, exprarith_whole_q48(1 << k), &f);

                // its low 32 bits: lsl.l
                if ((int32_t)(uint32_t)(uint64_t)p != (int32_t)((uint32_t)a << k) && differ++ < 10)
                    FAIL_CHECK("q*2^k low a=" + hex(a) + " k=" + std::to_string(k));
                // saturated to a Quick: asl.l with V (k up to 8)
                if (k <= 8 && exprarith_q48_quick(p, &f) != p4_asl_sat(a, k) && differ++ < 10)
                    FAIL_CHECK("q*2^k saturated a=" + hex(a) + " k=" + std::to_string(k));
            }
        }
    }
    CHECK(differ == 0);
}

// packages P3 and P2 (compilerlib qmx $D615, qmw $D616): the routines'
// steps on 16-bit halves with the X flag, as the 68000 runs them
struct qm_state {
    uint32_t d0, d1, d2, d3, d4;
    unsigned x;
};

static uint32_t qm_swap(uint32_t v)
{
    return v << 16 | v >> 16;
}

static uint32_t qm_mulu(uint32_t src, uint32_t dst)
{
    return (src & 0xffff) * (dst & 0xffff);
}

// add.w / sub.w / addx.w / subx.w on the low words, X from the carry
static uint32_t qm_addw(uint32_t dst, uint32_t src, unsigned x_in, bool with_x, bool sub, unsigned *x)
{
    uint32_t a = dst & 0xffff, b = src & 0xffff, c = with_x ? x_in : 0;
    uint32_t r = sub ? a - b - c : a + b + c;

    *x = (r >> 16) & 1;
    return (dst & 0xffff0000u) | (r & 0xffff);
}

static int32_t qm_run(int32_t a, int32_t b, bool sat)
{
    qm_state s = { (uint32_t)a, (uint32_t)b, 0, 0, 0, 0 };
    uint64_t t;

    s.d2 = qm_mulu(s.d1, s.d0);                         // al*bl
    s.d2 = qm_swap(s.d2 & 0xffff0000u);                 // clr.w, swap
    s.d3 = qm_mulu(s.d1, qm_swap(s.d0));                // ah*bl
    s.d2 += s.d3;
    s.d1 = qm_swap(s.d1);
    s.d3 = (s.d3 & 0xffff0000u) | (s.d0 & 0xffff);
    s.d3 = qm_mulu(s.d1, s.d3);                         // al*bh
    t = (uint64_t)s.d2 + s.d3;
    s.d2 = (uint32_t)t;
    if (sat) {
        s.x = (unsigned)(t >> 32);
        s.d4 = qm_addw(s.d4, s.d4, s.x, true, false, &s.x);
    }
    s.d0 = qm_swap(s.d0);
    if (sat) {
        s.d3 = (s.d3 & 0xffff0000u) | (s.d0 & 0xffff);
        s.d3 = qm_mulu(s.d1, s.d3);                     // ah*bh
        s.d2 = qm_swap(s.d2);
        s.d2 = qm_addw(s.d2, s.d3, 0, false, false, &s.x);
        s.d3 = qm_swap(s.d3);
        s.d4 = qm_addw(s.d4, s.d3, s.x, true, false, &s.x);
    } else
        s.d2 = qm_swap(s.d2);
    if (s.d0 & 0x8000) {
        s.d1 = qm_swap(s.d1);
        s.d2 = qm_addw(s.d2, s.d1, 0, false, true, &s.x);
        s.d1 = qm_swap(s.d1);
        if (sat)
            s.d4 = qm_addw(s.d4, s.d1, s.x, true, true, &s.x);
    }
    if (s.d1 & 0x8000) {
        s.d0 = qm_swap(s.d0);
        s.d2 = qm_addw(s.d2, s.d0, 0, false, true, &s.x);
        s.d0 = qm_swap(s.d0);
        if (sat)
            s.d4 = qm_addw(s.d4, s.d0, s.x, true, true, &s.x);
    }
    if (!sat) {
        s.d1 = qm_mulu(s.d0, s.d1);                     // ah*bh
        s.d2 = qm_addw(s.d2, s.d1, 0, false, false, &s.x);
        return (int32_t)qm_swap(s.d2);
    }
    {
        uint32_t spread = (s.d2 & 0x8000) ? 0xffff : 0;   // bit 47 spread

        if (spread == (s.d4 & 0xffff))
            return (int32_t)qm_swap(s.d2);
        return (s.d4 & 0x8000) ? INT32_MIN : INT32_MAX;
    }
}

TEST_CASE("exprarith: qmx and qmw equal the 48.16 product (P3, P2)", "[exprarith]")
{
    static const int32_t edge[] = { 0, 1, -1, 0x10000, -0x10000, 0x8000, -0x8000, 0x7fff, 0xffff, 0x10001, -0x10001,
                                    0x18000, -0x18000, INT32_MAX, INT32_MIN, 0x7fff0000, -0x7fff0000, 0xb504f3,
                                    0xb50500, -0xb50500, 0x12345678, -0x9abc, -0x19abc, 0x20000, 0x34000, 0xc8000 };
    const size_t ne = sizeof edge / sizeof edge[0];
    rng g;
    int differ = 0;
    long n = 0, saturated = 0;

    auto one = [&](int32_t a, int32_t b) {
        unsigned f = 0;
        int64_t p = exprarith_q48_down(ETO_MUL, exprarith_q16_q48(a), exprarith_q16_q48(b), &f);
        int32_t want_x = exprarith_q48_quick(p, &f), want_w = (int32_t)(uint32_t)(uint64_t)p;
        int32_t x = qm_run(a, b, true), w = qm_run(a, b, false);

        n++;
        saturated += want_x != want_w;
        if (x != want_x && differ++ < 10)
            FAIL_CHECK("qmx " + hex(a) + " " + hex(b) + ": " + hex(x) + ", exprarith " + hex(want_x));
        if (w != want_w && differ++ < 10)
            FAIL_CHECK("qmw " + hex(a) + " " + hex(b) + ": " + hex(w) + ", exprarith " + hex(want_w));
    };
    for (size_t i = 0; i < ne; i++)
        for (size_t j = 0; j < ne; j++)
            one(edge[i], edge[j]);
    for (int i = 0; i < 600; i++)
        one(g.quick(i), g.quick(i + 3));
    CHECK(differ == 0);
    CHECK(n > 600);
    CHECK(saturated > 50);
}

// perf-fastpaths task 2.2 (design decision 2, rule B): qmx and qmw with a
// whole factor (low word 0) before their four MULU: b tested first, a
// whole a exchanged into b's place.  Both whole: one MULS of the high
// words (qmx: the range check, then swap/clr.w; qmw: its low word); one
// whole factor m, the other A (16.16 bits): A*m exactly. qmw takes it
// modulo 2^32 with two MULU (mixmult's .Lwhole); qmx as H' * 65536 + L
// with H' = ah*m (+ m when al >= $8000, MULS takes al signed) and L =
// al*m (MULS), committed only when H' fits a signed word and the add sets
// no V, else into the four-MULU core with the factors as they are then.
// The steps on 16-bit halves as the 68000 runs them.
namespace {

enum { QW_CORE, QW_BOTH, QW_ONE, QW_FALL };

// qmx's whole paths: the path taken, its value in *out (QW_CORE, QW_FALL:
// the core with *ca, *cb); plant: the test of H' against a word left out
// (the planted error)
int qmx_whole(int32_t a, int32_t b, int32_t *out, int32_t *ca, int32_t *cb, bool plant = false)
{
    uint32_t d0 = (uint32_t)a, d1 = (uint32_t)b, d2, d3, d4;

    if (d1 & 0xffff) {                                  // tst.w d1, beq.s
        if (d0 & 0xffff) {                              // tst.w d0, beq.s
            *ca = a, *cb = b;
            return QW_CORE;
        }
        std::swap(d0, d1);                              // exg d0,d1
    }
    if (!(d0 & 0xffff)) {                               // tst.w d0, bne.s
        d0 = qm_swap(d0);
        d1 = qm_swap(d1);
        d0 = (uint32_t)((int32_t)(int16_t)d1 * (int16_t)d0);    // muls.w d1,d0
        d1 = (d1 & 0xffff0000u) | (d0 & 0xffff);        // move.w d0,d1
        d1 = (uint32_t)(int32_t)(int16_t)d1;            // ext.l d1
        if (d1 != d0) {                                 // cmp.l, bne.s: saturated
            *out = (d0 & 0x80000000u) ? INT32_MIN : INT32_MAX;
            return QW_BOTH;
        }
        *out = (int32_t)(qm_swap(d0) & 0xffff0000u);    // swap, clr.w
        return QW_BOTH;
    }
    d1 = qm_swap(d1);                                   // d1.w = m
    d2 = (uint32_t)((int32_t)(int16_t)d1 * (int16_t)d0);            // L
    d3 = (uint32_t)((int32_t)(int16_t)d1 * (int16_t)qm_swap(d0));   // ah*m
    d1 = (uint32_t)(int32_t)(int16_t)d1;                // ext.l d1
    if (d0 & 0x8000)                                    // tst.w d0, bpl.s
        d3 += d1;                                       // add.l d1,d3
    d4 = (uint32_t)(int32_t)(int16_t)d3;                // move.w, ext.l
    if (d4 == d3 || plant) {                            // cmp.l, bne.s
        uint32_t h = qm_swap(d3) & 0xffff0000u;         // swap, clr.w
        uint32_t s = h + d2;                            // add.l d2,d3
        bool v = ((~(h ^ d2) & (h ^ s)) >> 31) != 0;
        if (!v) {                                       // bvs.s
            *out = (int32_t)s;
            return QW_ONE;
        }
    }
    d1 = qm_swap(d1) & 0xffff0000u;                     // swap, clr.w: [m:0]
    *ca = (int32_t)d0, *cb = (int32_t)d1;
    return QW_FALL;
}

// qmw's whole paths: QW_CORE (the core with *ca, *cb), QW_BOTH or QW_ONE
int qmw_whole(int32_t a, int32_t b, int32_t *out, int32_t *ca, int32_t *cb)
{
    uint32_t d0 = (uint32_t)a, d1 = (uint32_t)b, d2;

    if (d1 & 0xffff) {
        if (d0 & 0xffff) {
            *ca = a, *cb = b;
            return QW_CORE;
        }
        std::swap(d0, d1);
    }
    if (!(d0 & 0xffff)) {
        d0 = qm_swap(d0);
        d1 = qm_swap(d1);
        d0 = qm_mulu(d1, d0);                           // mulu.w d1,d0
        *out = (int32_t)(qm_swap(d0) & 0xffff0000u);    // swap, clr.w
        return QW_BOTH;
    }
    d1 = qm_swap(d1);                                   // swap d1
    d2 = qm_swap(d0);                                   // move.l, swap
    d2 = qm_mulu(d1, d2);                               // ah*m, its low word
    if (d1 & 0x8000)                                    // tst.w d1, bpl.s
        d2 = (d2 & 0xffff0000u) | ((d2 - d0) & 0xffff); // sub.w d0,d2
    d0 = qm_mulu(d1, d0);                               // al*m
    d0 = qm_swap(d0);
    d0 = (d0 & 0xffff0000u) | ((d0 + d2) & 0xffff);     // add.w d2,d0
    *out = (int32_t)qm_swap(d0);
    return QW_ONE;
}

} // namespace

TEST_CASE("exprarith: qmx and qmw with a whole factor equal the 48.16 product (perf-fastpaths 2.2)", "[exprarith]")
{
    static const int32_t whole[] = { 0, 0x10000, -0x10000, 0x20000, -0x20000, 0x30000, 0x7fff0000, (int32_t)0x80000000u,
                                     0x00b50000, -0x00b50000, 0x00b60000, 0x01000000, -0x01000000, 0x7ffe0000,
                                     (int32_t)0x80010000u, 0x00ff0000, 0x01010000 };
    static const int32_t frac[] = { 1, -1, 0x8000, -0x8000, 0x7fff, 0xffff, 0x18000, -0x18000, 0x7fff8000,
                                    0x7fffffff, (int32_t)0x80000001u, (int32_t)0x8000ffffu, 0x7fff0001, 0xb504f3,
                                    0x12345678, -0x12345678, 0x0000c000, 0x00008001, -0x00007fff, 0x4000c000 };
    rng g;
    int differ = 0;
    long seen[2][4] = { { 0 } };
    uint64_t hseed = 0x5eedull;

    auto one = [&](int32_t a, int32_t b) {
        unsigned f = 0;
        int64_t p = exprarith_q48_down(ETO_MUL, exprarith_q16_q48(a), exprarith_q16_q48(b), &f);
        int32_t want_x = exprarith_q48_quick(p, &f), want_w = (int32_t)(uint32_t)(uint64_t)p;
        int32_t x = 0, w = 0, ca = 0, cb = 0;
        int px = qmx_whole(a, b, &x, &ca, &cb);

        if (px == QW_CORE || px == QW_FALL)
            x = qm_run(ca, cb, true);
        int pw = qmw_whole(a, b, &w, &ca, &cb);
        if (pw == QW_CORE)
            w = qm_run(ca, cb, false);
        seen[0][px]++;
        seen[1][pw]++;
        if (x != want_x && differ++ < 10)
            FAIL_CHECK("qmx " + hex(a) + " " + hex(b) + ": " + hex(x) + " (path " + std::to_string(px) + "), exprarith " +
                       hex(want_x));
        if (w != want_w && differ++ < 10)
            FAIL_CHECK("qmw " + hex(a) + " " + hex(b) + ": " + hex(w) + " (path " + std::to_string(pw) + "), exprarith " +
                       hex(want_w));
    };
    for (int32_t m : whole) {
        for (int32_t n : whole) one(m, n);
        for (int32_t n : frac) { one(m, n); one(n, m); }
    }
    // chosen whole factors in a word with fractions around the edges of a
    // committed one-whole product: A*m near +-2^31 (the edges of every bit
    // length of h, both signs, and a few random words)
    std::vector<int32_t> hs = { 0, -32768, 32767, -32767 };
    for (int k = 0; k < 15; k++)
        for (int d : { -1, 0, 1 })
            for (int sg : { 1, -1 })
                hs.push_back(sg * ((1 << k) + d));
    for (int i = 0; i < 24; i++)
        hs.push_back((int16_t)rnd32(hseed));
    for (int32_t h : hs) {
        int32_t m = (int32_t)((uint32_t)h << 16);
        one(m, 0x8000);
        one(0x7fff8000, m);
        one((int32_t)0x80008000u, m);
        if (h)
            for (int32_t d : { -1, 0, 1 }) {
                int64_t t = ((int64_t)INT32_MAX / h) + d;   // A*h around 2^31 - 1
                if (t > INT32_MIN && t <= INT32_MAX && (t & 0xffff))
                    one((int32_t)t, m);
            }
    }
    for (int i = 0; i < 600; i++) {
        int32_t a = g.quick(i), b = g.quick(i + 3);
        switch (i & 3) {
        case 0: b &= (int32_t)0xffff0000u; break;                       // b whole
        case 1: a &= (int32_t)0xffff0000u; break;                       // a whole
        case 2: a &= (int32_t)0xffff0000u; b &= (int32_t)0xffff0000u; break;
        default: break;
        }
        one(a, b);
    }
    CHECK(differ == 0);
    // every path is taken, the fall into the core too
    for (int k : { QW_CORE, QW_BOTH, QW_ONE, QW_FALL })
        CHECK(seen[0][k] > 10);
    for (int k : { QW_CORE, QW_BOTH, QW_ONE })
        CHECK(seen[1][k] > 10);
    // the edge of "commit or fall through": 32767.5 * 1 has ah*m + m =
    // 32768 outside a word, the sum fits (the core gives it)
    {
        int32_t x = 0, ca = 0, cb = 0;
        CHECK(qmx_whole(0x7fff8000, 0x10000, &x, &ca, &cb) == QW_FALL);
        CHECK(qm_run(ca, cb, true) == 0x7fff8000);
        // 16384.5 * 4: H' = 65540 is outside a word, the product
        // saturates; the planted error commits the wrapped 2.0
        CHECK(qmx_whole(0x40008000, 0x40000, &x, &ca, &cb) == QW_FALL);
        CHECK(qm_run(ca, cb, true) == INT32_MAX);
        CHECK(qmx_whole(0x40008000, 0x40000, &x, &ca, &cb, true) == QW_ONE);
        CHECK(x == 0x20000);
    }
}

// perf-fastpaths task 2.3 (design decision 3): a Mod by a constant 2^k
// or -2^k (for a Quick also 2^-k) without a division: the floor Mod by a
// positive power of two is the low bits of the two's-complement value,
// andi #m-1 in the type the Mod is computed in (.w for a Byte or Word, .l
// for a Long, #(m << 16) - 1 for a Quick, a Quick 2^-k #(65536 >> k) - 1);
// a negative divisor -m: neg, andi, neg (the remainder of -a, negated).
// A Byte or Word dividend in the low word of its register (the high word
// is not part of the value): andi.w and neg.w leave it.
namespace {

// the code on Da: plant: andi without the neg pair for a negative divisor
uint32_t modpow2_run(uint32_t a, uint32_t mask, bool neg, bool word, bool plant = false)
{
    if (word) {
        uint32_t lo = a & 0xffff;
        if (neg && !plant)
            lo = (0u - lo) & 0xffff;        // neg.w
        lo &= mask;                         // andi.w
        if (neg && !plant)
            lo = (0u - lo) & 0xffff;        // neg.w
        return (a & 0xffff0000u) | lo;
    }
    if (neg && !plant)
        a = 0u - a;                         // neg.l
    a &= mask;                              // andi.l
    if (neg && !plant)
        a = 0u - a;                         // neg.l
    return a;
}

} // namespace

TEST_CASE("exprarith: a Mod by a constant power of two equals the Mod (perf-fastpaths 2.3)", "[exprarith]")
{
    int differ = 0;
    long n = 0;
    rng g;

    // every Byte and the chosen Word dividends, every divisor +-2^k of the type
    for (unsigned t : { ET_BYTE, ET_WORD }) {
        int lo = t == ET_BYTE ? -128 : -32768, hi = t == ET_BYTE ? 127 : 32767;
        for (int k = 0; k <= (t == ET_BYTE ? 7 : 15); k++)
            for (int sg = 0; sg < 2; sg++) {
                int32_t b = sg ? -(1 << k) : 1 << k;
                // a Word by -1 keeps modlib (p5modpow2const): domodword's
                // DIVS.W overflows at -32768 (Fixed (#1237): the remainder
                // 0 there, checked below)
                if (b < lo || b > hi || (t == ET_WORD && b == -1))
                    continue;
                for (int32_t a : word_values(lo, hi)) {
                    unsigned f = 0;
                    int32_t want = exprarith_whole(ETO_MOD, t, a, b, &f);
                    // the high word of the register: the Word's sign or not
                    for (uint32_t high : { 0u, 0xffff0000u, 0x12340000u }) {
                        uint32_t got = modpow2_run(high | ((uint32_t)a & 0xffff), (uint32_t)(1 << k) - 1, sg != 0, true);
                        n++;
                        if ((int16_t)got != (int16_t)want && differ++ < 10)
                            FAIL_CHECK("Mod " + std::to_string(t) + " " + std::to_string(a) + " " + std::to_string(b) +
                                       ": " + std::to_string((int16_t)got) + ", exprarith " + std::to_string(want));
                    }
                }
            }
    }
    // a Long: edges and a sample for every k
    for (int k = 0; k <= 30; k++)
        for (int sg = 0; sg < 2; sg++) {
            int32_t b = sg ? -(int32_t)(1u << k) : (int32_t)(1u << k);
            auto one = [&](int32_t a) {
                unsigned f = 0;
                int32_t want = exprarith_whole(ETO_MOD, ET_LONG, a, b, &f);
                int32_t got = (int32_t)modpow2_run((uint32_t)a, (1u << k) - 1, sg != 0, false);
                n++;
                if (got != want && differ++ < 10)
                    FAIL_CHECK("Long Mod " + hex(a) + " " + hex(b) + ": " + hex(got) + ", exprarith " + hex(want));
            };
            for (int32_t a : { 0, 1, -1, INT32_MAX, INT32_MIN, INT32_MIN + 1, b, -b, b - 1, b + 1, -b - 1, -b + 1 })
                one(a);
            for (int i = 0; i < 300; i++)
                one((int32_t)g.next() >> (g.next() % 32));
        }
    // a Quick: 2^k (k 0..14), 2^-k (k 1..16), both signs
    for (int k = -16; k <= 14; k++)
        for (int sg = 0; sg < 2; sg++) {
            uint32_t m16 = k >= 0 ? (uint32_t)0x10000 << k : (uint32_t)0x10000 >> -k;     // 2^k in 16.16
            int32_t b = sg ? -(int32_t)m16 : (int32_t)m16;
            auto one = [&](int32_t a) {
                unsigned f = 0;
                int32_t want = exprarith_q16(ETO_MOD, a, b, &f);
                int32_t got = (int32_t)modpow2_run((uint32_t)a, m16 - 1, sg != 0, false);
                n++;
                if (got != want && differ++ < 10)
                    FAIL_CHECK("Quick Mod " + hex(a) + " " + hex(b) + ": " + hex(got) + ", exprarith " + hex(want));
            };
            for (int32_t a : { 0, 1, -1, INT32_MAX, INT32_MIN, INT32_MIN + 1, (int32_t)0x80000000u >> 1,
                               -0x8000, 0x8000, 0x7fff0000, -0x7fff0000, b, -b, b - 1, -b + 1 })
                one(a);
            for (int i = 0; i < 300; i++)
                one(g.quick(i));
        }
    CHECK(differ == 0);
    CHECK(n > 3000);
    // a planted error is seen: a negative divisor without its neg pair
    unsigned f = 0;
    // Fixed (#1237): the one DIVS overflow -32768 Mod -1 is 0 (domodword's
    // BVS path), the value the andi path of a divisor -1 gives as well; a
    // Word by -1 keeps modlib anyway (excluded above)
    CHECK(exprarith_whole(ETO_MOD, ET_WORD, -32768, -1, &f) == 0);
    CHECK((int16_t)modpow2_run(7, 3, true, true) == exprarith_whole(ETO_MOD, ET_WORD, 7, -4, &f));
    CHECK((int16_t)modpow2_run(7, 3, true, true, true) != exprarith_whole(ETO_MOD, ET_WORD, 7, -4, &f));
}

// single-expression-emitter task 3.2 (#1285): a whole division by a
// constant 2^k (k >= 1) without a division: a negative dividend gets
// 2^k-1 added before the arithmetic shift right by k, so the quotient is
// truncated towards zero as DIVS.W and ldivide truncate it (tst, bpl.s,
// add #2^k-1, asr #k; in the type the division is computed in: .w for a
// Byte or Word, whose value is the low word of its register, .l for a
// Long).  And a value of the Word range divided by a constant K of the
// Word range, |K| >= 2, in a Long: divs.w and ext.l without #1179's
// fall-back for -32768 / -1 (the quotient always fits a Word).
namespace {

// the shift's code on Da; plant: without the correction (the floor)
uint32_t divpow2_run(uint32_t a, unsigned k, bool word, bool plant = false)
{
    uint32_t m = (1u << k) - 1;

    if (word) {
        uint32_t lo = a & 0xffff;
        if ((lo & 0x8000) && !plant)            // tst.w / bpl.s
            lo = (lo + m) & 0xffff;             // add.w #2^k-1
        lo = (uint32_t)(uint16_t)((int16_t)lo >> k);    // asr.w #k
        return (a & 0xffff0000u) | lo;
    }
    if ((a & 0x80000000u) && !plant)            // tst.l / bpl.s
        a += m;                                 // add.l #2^k-1
    return (uint32_t)((int32_t)a >> k);         // asr.l #k
}

// divs.w Db,Da / ext.l Da on a dividend of the Word range (sign-extended
// to a Long) and a divisor of the Word range, |b| >= 2
int32_t divsw_ext(int32_t a, int32_t b)
{
    int32_t q = a / b;                          // DIVS.W: towards zero

    if (q < -32768 || q > 32767)
        return INT32_MIN;                       // V: not reached for |b| >= 2
    return (int32_t)(int16_t)q;                 // ext.l of the low word
}

} // namespace

TEST_CASE("exprarith: a whole division by a constant power of two equals the division (#1285)", "[exprarith]")
{
    int differ = 0;
    long n = 0;
    rng g;

    // every Byte and the chosen Word dividends, every divisor 2^k of the type (k >= 1)
    for (unsigned t : { ET_BYTE, ET_WORD }) {
        int lo = t == ET_BYTE ? -128 : -32768, hi = t == ET_BYTE ? 127 : 32767;
        for (unsigned k = 1; k <= (t == ET_BYTE ? 6u : 14u); k++) {
            int32_t b = 1 << k;
            for (int32_t a : word_values(lo, hi)) {
                unsigned f = 0;
                int32_t want = exprarith_whole(ETO_DIV, t, a, b, &f);
                // the high word of the register: the Word's sign or not
                for (uint32_t high : { 0u, 0xffff0000u, 0x12340000u }) {
                    uint32_t got = divpow2_run(high | ((uint32_t)a & 0xffff), k, true);
                    n++;
                    if ((int16_t)got != (int16_t)want && differ++ < 10)
                        FAIL_CHECK("/ " + std::to_string(t) + " " + std::to_string(a) + " " + std::to_string(b) +
                                   ": " + std::to_string((int16_t)got) + ", exprarith " + std::to_string(want));
                }
            }
        }
    }
    // a Long: edges and a sample for every k
    for (unsigned k = 1; k <= 30; k++) {
        int32_t b = (int32_t)(1u << k);
        auto one = [&](int32_t a) {
            unsigned f = 0;
            int32_t want = exprarith_whole(ETO_DIV, ET_LONG, a, b, &f);
            int32_t got = (int32_t)divpow2_run((uint32_t)a, k, false);
            n++;
            if (got != want && differ++ < 10)
                FAIL_CHECK("Long / " + hex(a) + " " + hex(b) + ": " + hex(got) + ", exprarith " + hex(want));
        };
        for (int32_t a : { 0, 1, -1, INT32_MAX, INT32_MIN, INT32_MIN + 1, b, -b, b - 1, b + 1, -b - 1, -b + 1 })
            one(a);
        for (int i = 0; i < 300; i++)
            one((int32_t)g.next() >> (g.next() % 32));
    }
    // a Word-range dividend in a Long by a Word-range constant, |b| >= 2:
    // the chosen dividends, the small divisors, the ends and a sample
    {
        auto one = [&](int32_t a, int32_t b) {
            unsigned f = 0;
            int32_t want = exprarith_whole(ETO_DIV, ET_LONG, a, b, &f);
            int32_t got = divsw_ext(a, b);
            n++;
            if (got != want && differ++ < 10)
                FAIL_CHECK("divs.w " + std::to_string(a) + " " + std::to_string(b) + ": " + std::to_string(got) +
                           ", exprarith " + std::to_string(want));
        };
        std::vector<int32_t> bs = { 32767, -32767, -32768, 16384, -16384, 1000, -1000 };
        for (int32_t b = 2; b <= 40; b++) {
            bs.push_back(b);
            bs.push_back(-b);
        }
        for (int i = 0; i < 40; i++) {
            int32_t b = (int32_t)(int16_t)g.next();
            if (b < -1 || b > 1)
                bs.push_back(b);
        }
        for (int32_t b : bs)
            for (int32_t a : word_values(-32768, 32767))
                one(a, b);
    }
    CHECK(differ == 0);
    CHECK(n > 3000);
    // a planted error is seen: the shift without the correction (the floor)
    unsigned f = 0;
    CHECK((int16_t)divpow2_run((uint32_t)-3 & 0xffff, 1, true) == exprarith_whole(ETO_DIV, ET_WORD, -3, 2, &f));
    CHECK((int16_t)divpow2_run((uint32_t)-3 & 0xffff, 1, true, true) != exprarith_whole(ETO_DIV, ET_WORD, -3, 2, &f));
    CHECK((int32_t)divpow2_run((uint32_t)-7, 2, false) == -1);
    CHECK((int32_t)divpow2_run((uint32_t)-7, 2, false, true) == -2);
}
// perf-fastpaths task 2.4 (design decision 4): qqmult's product of two
// Quicks with a fraction, bits 32..63 of the signed 64-bit product (the
// floor of a * b / 2^32), without negating the factors: the unsigned half
// products summed at their places, a negative factor corrected by
// subtracting the other factor from bits 32..63.  Option 1 (G1 section 2)
// with two scratch registers, option 3 qmx's core (d2.w bits 32..47, d4.w
// bits 48..63, the carries by X) with a third exit; both step by step on
// the registers as the 68000 runs them, against (a * b) >> 32.
namespace {

// option 1; plant: the carry of al*bh into bit 48 dropped
int32_t qq_opt1(int32_t a, int32_t b, bool plant = false)
{
    uint32_t d0 = (uint32_t)a, d1 = (uint32_t)b, d2, d3;

    d2 = qm_mulu(d1, d0);                       // move.l d0,d2 / mulu.w d1,d2: al*bl
    d2 = qm_swap(d2 & 0xffff0000u);             // clr.w d2 / swap d2: hi(al*bl)
    d3 = qm_mulu(d1, qm_swap(d0));              // move.l d0,d3 / swap d3 / mulu.w d1,d3: ah*bl
    d2 += d3;                                   // add.l d3,d2: no carry
    d1 = qm_swap(d1);                           // swap d1
    d3 = qm_mulu(d1, qm_swap(d0));              // move.l d0,d3 / swap d3 / mulu.w d1,d3: ah*bh
    if (d0 & 0x80000000u)                       // tst.l d0 / bpl.s
        d3 -= qm_swap(d1);                      // swap d1 / sub.l d1,d3 / swap d1: - b
    if (d1 & 0x8000)                            // tst.w d1 / bpl.s
        d3 -= d0;                               // sub.l d0,d3: - a
    d0 = qm_mulu(d1, d0);                       // mulu.w d1,d0: al*bh
    {
        uint64_t s = (uint64_t)d2 + d0;         // add.l d0,d2
        d2 = (uint32_t)s;
        if ((s >> 32) && !plant)                // bcc.s
            d3 += 0x10000;                      // add.l #$10000,d3
    }
    d2 = qm_swap(d2 & 0xffff0000u);             // clr.w d2 / swap d2
    d3 += d2;                                   // add.l d2,d3
    return (int32_t)d3;                         // move.l d3,d0
}

// option 3: qmx's steps (qm_run's, to the corrections), then bits 32..63
// = d4.w:d2.w (swap d4 / move.w d2,d4 / move.l d4,d0)
int32_t qq_opt3(int32_t a, int32_t b)
{
    qm_state s = { (uint32_t)a, (uint32_t)b, 0, 0, 0, 0 };
    uint64_t t;

    s.d2 = qm_mulu(s.d1, s.d0);
    s.d2 = qm_swap(s.d2 & 0xffff0000u);
    s.d3 = qm_mulu(s.d1, qm_swap(s.d0));
    s.d2 += s.d3;
    s.d1 = qm_swap(s.d1);
    s.d3 = (s.d3 & 0xffff0000u) | (s.d0 & 0xffff);
    s.d3 = qm_mulu(s.d1, s.d3);
    t = (uint64_t)s.d2 + s.d3;
    s.d2 = (uint32_t)t;
    s.x = (unsigned)(t >> 32);
    s.d4 = qm_addw(s.d4, s.d4, s.x, true, false, &s.x);
    s.d0 = qm_swap(s.d0);
    s.d3 = (s.d3 & 0xffff0000u) | (s.d0 & 0xffff);
    s.d3 = qm_mulu(s.d1, s.d3);
    s.d2 = qm_swap(s.d2);
    s.d2 = qm_addw(s.d2, s.d3, 0, false, false, &s.x);
    s.d3 = qm_swap(s.d3);
    s.d4 = qm_addw(s.d4, s.d3, s.x, true, false, &s.x);
    if (s.d0 & 0x8000) {
        s.d1 = qm_swap(s.d1);
        s.d2 = qm_addw(s.d2, s.d1, 0, false, true, &s.x);
        s.d1 = qm_swap(s.d1);
        s.d4 = qm_addw(s.d4, s.d1, s.x, true, true, &s.x);
    }
    if (s.d1 & 0x8000) {
        s.d0 = qm_swap(s.d0);
        s.d2 = qm_addw(s.d2, s.d0, 0, false, true, &s.x);
        s.d0 = qm_swap(s.d0);
        s.d4 = qm_addw(s.d4, s.d0, s.x, true, true, &s.x);
    }
    s.d4 = qm_swap(s.d4);
    s.d4 = (s.d4 & 0xffff0000u) | (s.d2 & 0xffff);
    return (int32_t)s.d4;
}

} // namespace

TEST_CASE("exprarith: qqmult's core without negating equals the product's bits 32..63 (perf-fastpaths 2.4)",
          "[exprarith]")
{
    static const int32_t edge[] = { 1, -1, 0x8000, -0x8000, 0x7fff, 0xffff, 0x10001, -0x10001, 0x18000, -0x18000,
                                    INT32_MAX, INT32_MIN, INT32_MIN + 1, 0x7fff0001, -0x7fff0001, 0x7fffffff - 0x8000,
                                    (int32_t)0x8000ffffu, (int32_t)0xffff8001u, 0xb504f3, -0xb504f3, 0x12345678,
                                    -0x12345678, 0x0001ffff, (int32_t)0xfffe0001u };
    rng g;
    int differ = 0;
    long n = 0;

    auto one = [&](int32_t a, int32_t b) {
        int32_t want = (int32_t)(((int64_t)a * b) >> 32);   // the floor of a*b / 2^32
        int32_t o1 = qq_opt1(a, b), o3 = qq_opt3(a, b);
        unsigned f = 0;

        n++;
        if ((o1 != want || o3 != want || exprarith_mixed(ETO_MUL, a, 1, b, 1, &f) != want) && differ++ < 10)
            FAIL_CHECK("qqmult " + hex(a) + " " + hex(b) + ": option 1 " + hex(o1) + ", option 3 " + hex(o3) +
                       ", want " + hex(want));
    };
    for (int32_t a : edge)
        for (int32_t b : edge)
            one(a, b);
    for (int i = 0; i < 600; i++)
        one(g.quick(i) | 1, g.quick(i + 3) | 0x100);          // both with a fraction (the path of the core)
    for (int i = 0; i < 300; i++)
        one((int32_t)g.next(), (int32_t)g.next());
    CHECK(differ == 0);
    CHECK(n > 1000);
    // a planted error is seen: the carry of al*bh dropped
    CHECK(qq_opt1(-1, -1) == 0);
    CHECK(qq_opt1(-1, -1, true) != 0);
}

// perf-fastpaths task 2.5 (design decision 5): p5qmod's lane for a >= 0
// and a whole b >= 0 at run time (b's low word 0): move.l Da,Dt / bmi,
// tst.l Db / bmi, clr.w Dt / swap Dt (a's whole part), swap Db, divu.w
// Db,Dt (b's whole part m; m = 0 the CPU's division trap: the divisor
// test before it is gone), move.w Da,Dt (a's fraction under the
// remainder), move.l Dt,Da; against the exact 16.16 Mod (q48mod's low 32
// bits).
namespace {

// the lane's steps; *trap: divu.w by 0; false: not the lane (a < 0 or
// b < 0, the general code)
bool qmod_lane(int32_t a, int32_t b, int32_t *out, bool *trap)
{
    uint32_t da = (uint32_t)a, db = (uint32_t)b, dt = da;

    *trap = false;
    if (dt & 0x80000000u)                       // move.l Da,Dt / bmi.s
        return false;
    if (db & 0x80000000u)                       // tst.l Db / bmi.s
        return false;
    dt = qm_swap(dt & 0xffff0000u);             // clr.w Dt / swap Dt
    db = qm_swap(db);                           // swap Db
    if (!(db & 0xffff)) {                       // divu.w Db,Dt: the trap
        *trap = true;
        return true;
    }
    {
        uint32_t q = dt / (db & 0xffff), rem = dt % (db & 0xffff);
        if (q > 0xffff)
            return false;                       // not reached: dt <= 32767
        dt = rem << 16 | q;
    }
    dt = (dt & 0xffff0000u) | (da & 0xffff);    // move.w Da,Dt
    *out = (int32_t)dt;                         // move.l Dt,Da
    return true;
}

} // namespace

TEST_CASE("exprarith: p5qmod's lane for non-negative operands equals the exact Mod (perf-fastpaths 2.5)",
          "[exprarith]")
{
    rng g;
    int differ = 0;
    long lane = 0, other = 0;

    auto one = [&](int32_t a, int32_t b) {
        int32_t got = 0;
        bool trap;
        unsigned f = 0;

        if (!qmod_lane(a, b, &got, &trap)) {
            other++;
            return;
        }
        lane++;
        if (!b) {
            if (!trap && differ++ < 10)
                FAIL_CHECK("Mod " + hex(a) + " by 0: no trap");
            return;
        }
        int32_t want = (int32_t)(uint32_t)(uint64_t)q48(ETO_MOD, exprarith_q16_q48(a), exprarith_q16_q48(b));
        if ((trap || got != want || got != exprarith_q16(ETO_MOD, a, b, &f)) && differ++ < 10)
            FAIL_CHECK("Mod " + hex(a) + " " + hex(b) + ": " + hex(got) + ", exact " + hex(want));
    };
    // every whole divisor 1..32767 with dividends at its multiples and a
    // sample; the edges of a
    static const int32_t as[] = { 0, 1, 0xffff, 0x10000, 0x7fffffff, 0x7fff0000, 0x7ffeffff, 0x12345, 0x8000 };
    for (int32_t m = 1; m <= 32767; m++) {
        int32_t b = m << 16;
        for (int32_t a : as)
            one(a, b);
        for (int k = 0; k < 8; k++) {
            int32_t a = (int32_t)(g.next() & 0x7fffffffu);
            one(a, b);
            one((int32_t)((uint32_t)(m * (int32_t)(g.next() % (32768 / m + 1))) << 16) - (k & 1), b);
        }
    }
    // b = 0: the trap; a < 0 or b < 0: not the lane
    for (int32_t a : as)
        one(a, 0);
    one(-1, 0x10000);
    one(1, -0x10000);
    CHECK(differ == 0);
    CHECK(lane > 500000);
    CHECK(other >= 2);
}

// perf-fastpaths task 2.1 (compilerlib $D617-$D61A, design decision 1):
// the entries without the register save run the bodies of qmx, qmw,
// qqmult (its paths with a fraction: mixmult's .Lfrac and .Lqq64) and
// q16mod (libs/compilerlib/compilerlib_bodies.h) with `rts` as their
// exit; the existing entries put their save and restore around the same
// bodies.  On the text: an entry without the save is the existing entry
// without its save and its restores, so it runs the steps the models
// above check (qm_run for qmx and qmw, fast_q16mod, exprarith_mixed for
// qqmult; libtest_q48 runs both entries on the Amiga), and it names no
// register but d0-d5 and no stack (its contract: d6, d7, a0-a7 kept).
namespace {

std::vector<std::string> asm_lines(const std::string &text)
{
    std::vector<std::string> v;
    size_t at = 0, nl;

    while ((nl = text.find('\n', at)) != std::string::npos) {
        std::string l = text.substr(at, nl - at);
        size_t b = l.find_first_not_of(' ');

        if (b != std::string::npos)
            v.push_back(l.substr(b));
        at = nl + 1;
    }
    return v;
}

// the registers a line names other than d0-d5, and a use of the stack
std::string outside_d0_d5(const std::string &line)
{
    static const std::regex reg("(^|[^A-Za-z0-9_.])([adAD][0-7]|sp|SP)([^A-Za-z0-9_]|$)");
    std::string bad;

    for (auto it = std::sregex_iterator(line.begin(), line.end(), reg); it != std::sregex_iterator(); ++it) {
        std::string r = (*it)[2].str();
        if (!(r[0] == 'd' || r[0] == 'D') || r[1] > '5')
            bad += r + " ";
    }
    if (line.find("movem") != std::string::npos)
        bad += "movem ";
    return bad;
}

struct nosave_body {
    const char *name;
    std::vector<std::string> saves, restores;   // their lines in the existing entry
    std::string with, without;                  // the existing entry, the one without the save
};

} // namespace

TEST_CASE("exprarith: the no-save entries are the routines' bodies without the save (perf-fastpaths 2.1)",
          "[exprarith]")
{
    const nosave_body bodies[] = {
        { "qmx", { "movem.l d2-d4,-(sp)" }, { "movem.l (sp)+,d2-d4" },
          CL_QMX_ENTRY("qmx", "", CL_SAVE_D2D4, CL_EXIT_D2D4), CL_QMX_ENTRY("qmx", "", "", CL_EXIT_NS) },
        { "qmw", { "movem.l d2-d3,-(sp)", "move.l  d2,-(sp)" }, { "movem.l (sp)+,d2-d3", "move.l  (sp)+,d2" },
          CL_QMW_ENTRY("qmw", "", CL_SAVE_D2D3, CL_EXIT_D2D3, CL_SAVE_D2, CL_EXIT_D2),
          CL_QMW_ENTRY("qmw", "", "", CL_EXIT_NS, "", CL_EXIT_NS) },
        { "qqmult .Lfrac", { "move.l  d2,-(sp)" }, { "move.l  (sp)+,d2" },
          CL_SAVE_D2 CL_FRAC_BODY(CL_EXIT_D2), CL_FRAC_BODY(CL_EXIT_NS) },
        { "qqmult .Lqq64", { "movem.l d2-d3,-(sp)" }, { "movem.l (sp)+,d2-d3" },
          CL_SAVE_D2D3 CL_QQ64_BODY(CL_EXIT_D2D3), CL_QQ64_BODY(CL_EXIT_NS) },
        { "q16mod", { "movem.l d2-d5,-(sp)" }, { "movem.l (sp)+,d2-d5" },
          "   movem.l d2-d5,-(sp)\n" CL_Q16MOD_BODY("", CL_EXIT_D2D5), CL_Q16MOD_BODY("", CL_EXIT_NS) },
    };
    int bodies_seen = 0;

    for (const nosave_body &b : bodies) {
        std::vector<std::string> with = asm_lines(b.with), without = asm_lines(b.without), stripped;
        size_t saves = 0, restores = 0;
        auto in = [](const std::vector<std::string> &v, const std::string &l) {
            return std::find(v.begin(), v.end(), l) != v.end();
        };

        INFO(b.name);
        for (size_t i = 0; i < with.size(); i++) {
            if (in(b.saves, with[i]))
                saves++;
            else if (in(b.restores, with[i])) {
                restores++;
                // a restore is an exit: rts follows
                CHECK((i + 1 < with.size() && with[i + 1] == "rts"));
            } else
                stripped.push_back(with[i]);
        }
        CHECK(saves > 0);
        CHECK(restores > 0);
        CHECK(stripped == without);
        for (const std::string &l : without)
            if (!outside_d0_d5(l).empty())
                FAIL_CHECK(std::string(b.name) + ": \"" + l + "\" names " + outside_d0_d5(l));
        bodies_seen++;
    }
    CHECK(bodies_seen == 5);
    // the check sees a register outside d0-d5 and the stack
    CHECK(!outside_d0_d5("move.l  d6,d0").empty());
    CHECK(!outside_d0_d5("move.l  (sp)+,d2").empty());
    CHECK(!outside_d0_d5("move.l  a0,d2").empty());
    CHECK(outside_d0_d5("bhi.s   .Lqmbign").empty());
    CHECK(outside_d0_d5("add.l   #0x10000,d3").empty());
}

// packages P5a and P5b (eval.c P5Y_SUMV/P5Y_CMPV, P5Y_CMPSUB/P5Y_CMP0,
// P5F_SHR33): the 68000's add.l/sub.l with V and C, the comparison by the
// sign on an overflow, roxr.l with X (bchg for sub.l) and asr.l
static int p5_cmp(int64_t a, int64_t b, unsigned op)
{
    switch (op) {
    case ETO_EQ: return a == b;
    case ETO_NE: return a != b;
    case ETO_LT: return a < b;
    case ETO_LE: return a <= b;
    case ETO_GT: return a > b;
    default: return a >= b;
    }
}

TEST_CASE("exprarith: the two-term sums of P5a and P5b equal the 48.16 values", "[exprarith]")
{
    static const int32_t edge[] = { INT32_MIN, INT32_MAX, -1, 1, 0, 0x10000, -0x10000, 0x40000000, -0x40000000,
                                    0x75300000, -0x75300000, 0x7fff0000, (int32_t)0x80000001 };
    const size_t ne = sizeof edge / sizeof edge[0];
    rng g;
    int differ = 0;

    auto one = [&](int32_t a, int32_t b, int32_t c) {
        for (int sub = 0; sub < 2; sub++) {
            uint32_t ua = (uint32_t)a, ub = (uint32_t)b, rr = sub ? ua - ub : ua + ub;
            int64_t exact = sub ? (int64_t)a - b : (int64_t)a + b;
            bool v = (int64_t)(int32_t)rr != exact;
            bool carry = sub ? ua < ub : (uint64_t)ua + ub > 0xffffffffu;
            unsigned f = 0;

            // P5a: without V the cmp.l of the 32-bit sum, with V the sign of
            // the wrapped sum, the other one than the true sum's
            for (unsigned op : { ETO_EQ, ETO_NE, ETO_LT, ETO_LE, ETO_GT, ETO_GE }) {
                int got = !v ? p5_cmp((int32_t)rr, c, op)
                          : op == ETO_EQ ? 0
                          : op == ETO_NE ? 1
                          : op == ETO_GT || op == ETO_GE ? (int32_t)rr < 0
                                                         : (int32_t)rr >= 0;

                if (got != p5_cmp(exact, c, op) && differ++ < 10)
                    FAIL_CHECK("P5a " + hex(a) + (sub ? " - " : " + ") + hex(b) + " vs " + hex(c));
            }
            // a difference compared with 0: cmp.l a,b
            if (sub)
                for (unsigned op : { ETO_EQ, ETO_NE, ETO_LT, ETO_LE, ETO_GT, ETO_GE })
                    if (p5_cmp(a, b, op) != p5_cmp(exact, 0, op) && differ++ < 10)
                        FAIL_CHECK("P5a cmp " + hex(a) + " " + hex(b));
            // P5b: (a+b)/2^k, k 1..15
            for (int k = 1; k <= 15; k++) {
                int64_t want = exprarith_q48_down(ETO_DIV, exact, exprarith_whole_q48(1 << k), &f);
                uint32_t d = rr;

                if (!v)
                    d = (uint32_t)((int32_t)d >> k);
                else {
                    d = (d >> 1) | ((uint32_t)carry << 31);   // roxr.l #1, X = C
                    if (sub)
                        d ^= 0x80000000u;                       // bchg #31
                    d = (uint32_t)((int32_t)d >> (k - 1));
                }
                if ((int32_t)d != want && differ++ < 10)
                    FAIL_CHECK("P5b " + hex(a) + (sub ? " - " : " + ") + hex(b) + " k=" + std::to_string(k));
            }
        }
    };
    for (size_t i = 0; i < ne; i++)
        for (size_t j = 0; j < ne; j++)
            for (size_t k = 0; k < ne; k++)
                one(edge[i], edge[j], edge[k]);
    for (int i = 0; i < 600; i++)
        one(g.quick(i), g.quick(i + 1), g.quick(i + 2));
    CHECK(differ == 0);
}

TEST_CASE("exprarith: the Word fast path of p5fast equals q48mul", "[exprarith]")
{
    uint64_t seed = 0x5a1ull;

    // a Word: the chosen Words for a set of 16.16 values, and random pairs
    int32_t qs[16] = { 0, 1, -1, 0x7fffffff, (int32_t)0x80000000u, 0x8000, -0x8000, 0x18000, -0x18000,
                       0x7fff8000, (int32_t)0x80008000u, 0x10000, -0x10000, 0xffff, -0xffff, 0x12345678 };
    for (int32_t a : qs) {
        int32_t bad = 0;
        bool ok = true;
        for (int32_t w : word_values(-32768, 32767))
            if (q48(ETO_MUL, exprarith_q16_q48(a), exprarith_whole_q48(w)) != fast_wmul(a, (int16_t)w)) {
                bad = w;
                ok = false;
            }
        INFO("a ", a, " w ", bad);
        CHECK(ok);
    }
    bool ok = true;
    for (int i = 0; i < 600 && ok; i++) {
        int32_t a = (int32_t)rnd32(seed);
        int16_t w = (int16_t)rnd32(seed);
        ok = q48(ETO_MUL, exprarith_q16_q48(a), exprarith_whole_q48(w)) == fast_wmul(a, w);
    }
    CHECK(ok);
    // a planted error is seen: the carry of the low part dropped
    CHECK(q48(ETO_MUL, exprarith_q16_q48(0x7fffffff), exprarith_whole_q48(32767)) != fast_wmul(0x7fffffff, 32767) - ((int64_t)1 << 32));
}

// ------------------------------------------ a whole divisor at run time (task 4.3)
// eval.c's p5wholediv step by step: |a| divided by the whole part |m| <=
// 32768 of a 16.16 divisor with one DIVU per 16-bit digit (a word quotient
// per digit: an overflow fails), a leading zero digit skipped (the code's
// tst.l d1 and the beq.s after the first digit's move.w), the sign of a
// eor b; a 48.16 dividend (four digits) or a whole one in d0, not widened
// (the digits hi, lo and 0); against exprarith_q48's division (cut down:
// exprarith_q48_down).

namespace {

// one DIVU of the 32-bit d by the word mm: false on its overflow
bool divu(uint32_t &d, uint32_t mm)
{
    if ((d / mm) > 0xffff)
        return false;
    d = ((d % mm) << 16) | (d / mm);
    return true;
}

// the 48.16 dividend n (d1:d0); plant: the high digits skipped also when
// d1 is not 0 (the planted error); down (#1221, p5divsign): a negative
// quotient with a remainder one 1/65536 lower
bool fast_wdiv(int64_t n, int32_t mraw, int64_t *out, bool plant = false, bool down = false)
{
    uint32_t sign = ((uint32_t)((uint64_t)n >> 32) ^ (uint32_t)mraw) >> 31;
    uint64_t u = n < 0 ? 0 - (uint64_t)n : (uint64_t)n;
    uint32_t d1 = (uint32_t)(u >> 32), d0 = (uint32_t)u, d3 = 0;
    int32_t m = mraw >> 16;
    uint32_t mm = (uint32_t)(m < 0 ? -m : m);

    if (d1 && !plant) {                         // tst.l d1: beq.s .low
        d3 = d1 >> 16;                          // swap d1, move.w d1,d3: 0:w3
        if (d3 && !divu(d3, mm))                // beq.s: 0
            return false;
        d1 = ((d3 & 0xffff) << 16) | (d1 & 0xffff);     // move.w d3,d1, swap d1: q3:w2
        d3 = (d3 & 0xffff0000u) | (d1 & 0xffff);    // move.w d1,d3: r:w2
        if (!divu(d3, mm))
            return false;
        d1 = (d1 & 0xffff0000u) | (d3 & 0xffff);    // move.w d3,d1: q3:q2
    } else
        d1 = 0;
    d0 = (d0 << 16) | (d0 >> 16);               // .low: swap d0
    d3 = (d3 & 0xffff0000u) | (d0 & 0xffff);    // move.w d0,d3: r:w1
    if (!divu(d3, mm))
        return false;
    d0 = (d0 & 0xffff0000u) | (d3 & 0xffff);
    d0 = (d0 << 16) | (d0 >> 16);               // swap d0: q1:w0
    d3 = (d3 & 0xffff0000u) | (d0 & 0xffff);    // move.w d0,d3: r:w0
    if (!divu(d3, mm))
        return false;
    d0 = (d0 & 0xffff0000u) | (d3 & 0xffff);
    uint64_t q = ((uint64_t)d1 << 32) | d0;
    if (sign) {
        if (down && (d3 >> 16))
            q++;                                // clr.w d3, tst.l d3, addq.l, addq.l
        q = 0 - q;
    }
    *out = (int64_t)q;
    return true;
}

// a whole dividend l in d0, not widened
bool fast_wdivl(int32_t l, int32_t mraw, int64_t *out, bool down = false)
{
    uint32_t d1 = (uint32_t)l ^ (uint32_t)mraw;     // the sign
    uint32_t d0 = mag32(l), d3 = 0;
    int32_t m = mraw >> 16;
    uint32_t mm = (uint32_t)(m < 0 ? -m : m);

    d0 = (d0 << 16) | (d0 >> 16);               // swap d0
    d3 = d0 & 0xffff;                           // moveq #0,d3, move.w d0,d3: 0:hi
    if (d3 && !divu(d3, mm))                    // beq.s: 0
        return false;
    d0 = (d0 & 0xffff0000u) | (d3 & 0xffff);    // move.w d3,d0
    d0 = (d0 << 16) | (d0 >> 16);               // swap d0
    d3 = (d3 & 0xffff0000u) | (d0 & 0xffff);    // move.w d0,d3: r:lo
    if (!divu(d3, mm))
        return false;
    d0 = (d0 & 0xffff0000u) | (d3 & 0xffff);    // the whole quotient
    d3 &= 0xffff0000u;                          // clr.w d3: r:0
    if (!divu(d3, mm))
        return false;
    uint32_t hi = d0 >> 16;                     // swap d0, move.w d0,d1
    d0 = (d0 << 16) | (d3 & 0xffff);            // move.w d3,d0
    uint64_t q = ((uint64_t)hi << 32) | d0;
    if ((int32_t)d1 < 0) {
        if (down && (d3 >> 16))
            q++;
        q = 0 - q;
    }
    *out = (int64_t)q;
    return true;
}

bool wdiv_ok(int64_t n, int32_t mraw, bool plant = false)
{
    int64_t got, want = q48(ETO_DIV, n, (int64_t)mraw);

    return fast_wdiv(n, mraw, &got, plant) && got == want && fast_wdiv(n, mraw, &got, plant, true)
           && got == q48d(ETO_DIV, n, (int64_t)mraw);
}

bool wdivl_ok(int32_t l, int32_t mraw)
{
    int64_t got, want = q48(ETO_DIV, exprarith_whole_q48(l), (int64_t)mraw);

    return fast_wdivl(l, mraw, &got) && got == want && fast_wdivl(l, mraw, &got, true)
           && got == q48d(ETO_DIV, exprarith_whole_q48(l), (int64_t)mraw);
}

} // namespace

TEST_CASE("exprarith: a whole divisor at run time equals q48div", "[exprarith]")
{
    uint64_t seed = 0x77aull;
    std::vector<int64_t> ns = { 0, 1, -1, 0x8000, -0x8000, 0x10000, -0x10000, 0x7fffffff, -0x7fffffffLL - 1,
                                0x7fffffffLL << 16, -(0x7fffffffLL << 16), (int64_t)0x00007fffffffffffLL << 16,
                                -((int64_t)0x00007fffffffffffLL << 16), 0x7fffffffffffffffLL, -0x7fffffffffffffffLL,
                                0x123456789abcLL, -0x123456789abcLL, 0xffffffffLL, -0xffffffffLL, 0x100000000LL,
                                -0x100000000LL, 0xffff00000000LL, 0x1000000000000LL, -0x1000000000000LL,
                                (int64_t)0x8000000000000000ULL };
    std::vector<int32_t> ls = { 0, 1, -1, 2, 0xffff, -0xffff, 0x10000, -0x10000, 0x7fffffff, -0x7fffffff,
                                (int32_t)0x80000000u, 100, -100, 100000, -100000, 0x7fff, -0x8000, 0x12345678 };
    for (int i = 0; i < 40; i++) {
        uint64_t v = ((uint64_t)rnd32(seed) << 32) | rnd32(seed);
        ns.push_back((int64_t)v >> (rnd32(seed) % 40));
        ns.push_back((int64_t)(int32_t)rnd32(seed));
        ls.push_back((int32_t)rnd32(seed));
        ls.push_back((int32_t)rnd32(seed) >> (rnd32(seed) % 31));
    }
    for (int32_t l : ls)
        ns.push_back(exprarith_whole_q48(l));
    bool ok = true;
    int64_t badn = 0;
    int32_t badm = 0;
    for (int32_t m : word_values(-32768, 32767)) {
        if (!m)
            continue;
        int32_t mraw = (int32_t)((uint32_t)m << 16);
        for (int64_t n : ns)
            if (ok && !wdiv_ok(n, mraw)) {
                ok = false;
                badn = n;
                badm = m;
            }
        for (int32_t l : ls)
            if (ok && !wdivl_ok(l, mraw)) {
                ok = false;
                badn = l;
                badm = m;
            }
    }
    INFO("n ", badn, " m ", badm);
    CHECK(ok);
    // every Long dividend in steps for the divisors 1, -1, 3, 32767, -32768
    for (int32_t m : { 1, -1, 3, 32767, -32768 }) {
        int32_t mraw = (int32_t)((uint32_t)m << 16);
        for (int64_t l = INT32_MIN; l <= INT32_MAX && ok; l += 4194301)
            ok = wdivl_ok((int32_t)l, mraw) && wdivl_ok((int32_t)(l | 0xffff), mraw);
    }
    CHECK(ok);
    for (int i = 0; i < 600 && ok; i++) {
        uint64_t v = ((uint64_t)rnd32(seed) << 32) | rnd32(seed);
        int64_t n = (int64_t)v >> (rnd32(seed) % 48 + 1);
        int32_t l = (int32_t)rnd32(seed) >> (rnd32(seed) % 32);
        int32_t m = (int32_t)(rnd32(seed) & 0xffff) - 32768;
        if (!m)
            continue;
        int32_t mraw = (int32_t)((uint32_t)m << 16);
        ok = wdiv_ok(n, mraw) && wdivl_ok(l, mraw);
    }
    CHECK(ok);
    // a planted error is seen: the sign of the divisor dropped, the high
    // digits skipped when they are not 0
    int64_t got = 0;
    CHECK(fast_wdiv(-0x30000, 2 << 16, &got));
    CHECK(got != q48(ETO_DIV, -0x30000, (int64_t)(-2 * 65536)));
    CHECK(!wdiv_ok(0x123456789abcLL, 3 << 16, true));
}

// ------------------------------------------ Mod by a whole divisor (task 4.3)
// eval.c's p5qmod (two 16.16 values; the same steps for a constant m and
// a divisor tested at run time) and p5wholemod (a 48.16 dividend in
// p5callin's frame) step by step: the whole part of |a| by |m| <= 32768
// with DIVU (a word quotient per step: an overflow fails), the remainder
// above |a|'s fraction, a's sign, b added when that is not 0 and b's sign
// is not a's (the floor Mod, #1197); against exprarith_q48's Mod (q48mod)
// and, for 16.16, exprarith_q16's.

namespace {

// p5qmod: Dt = |a|, Du = |m|:fraction, one DIVU of 0:W (plant: b not
// added, the planted error)
bool fast_qmod(int32_t a, int32_t b, int32_t *out, bool plant = false)
{
    uint32_t t = mag32(a), u = mag32(b);        // move.l, neg.l: |a|, |m|:0

    u = (u & 0xffff0000u) | (t & 0xffff);       // move.w Dt,Du: the fraction
    u = (u << 16) | (u >> 16);                  // swap Du
    t = t >> 16;                                // clr.w Dt, swap Dt
    if (!(u & 0xffff) || t / (u & 0xffff) > 0xffff)
        return false;                           // DIVU's overflow
    t = ((t % (u & 0xffff)) << 16) | ((t / (u & 0xffff)) & 0xffff);
    u = (u << 16) | (u >> 16);                  // swap Du
    t = (t & 0xffff0000u) | (u & 0xffff);       // move.w Du,Dt
    if (a < 0) {
        t = 0u - t;                             // neg.l Dt
        if ((int32_t)t < 0 && b >= 0 && !plant)
            t += (uint32_t)b;                   // tst.l Db, bmi.s; add.l Db,Dt
    } else if (b < 0 && t && !plant)
        t += (uint32_t)b;                       // .apos: tst.l Db, tst.l Dt; add.l Db,Dt
    *out = (int32_t)t;
    return true;
}

// p5wholemod: d1:d0 = |a|, d3 = |m|, the high digits skipped when d1 is 0
// (tst.l d1) and the first one when it is 0 (beq.s), one DIVU per digit of
// the whole part (w2, w1, w0; the remainder above each in d2), d0 =
// r:fraction, a's sign in 64 bits, b sign-extended added when the
// remainder is not 0 and of the other sign
bool fast_wmod(int64_t n, int32_t b, int64_t *out, bool plant = false)
{
    uint64_t u = n < 0 ? 0 - (uint64_t)n : (uint64_t)n;
    uint32_t d1 = (uint32_t)(u >> 32), d3 = mag32(b) >> 16, d2 = 0;

    if (!d3)
        return false;
    if (d1) {                                   // tst.l d1: beq.s .low
        d2 = d1 >> 16;                          // swap d1, move.w d1,d2: 0:w2
        if (d2 && !divu(d2, d3))                // beq.s: 0
            return false;
        d2 = (d2 & 0xffff0000u) | (d1 & 0xffff);    // swap d1, move.w d1,d2: r:w1
        if (!divu(d2, d3))
            return false;
    }
    d2 = (d2 & 0xffff0000u) | (uint32_t)((u >> 16) & 0xffff);  // .low: swap d0, move.w d0,d2: r:w0
    if (!divu(d2, d3))
        return false;
    uint64_t v = (d2 & 0xffff0000u) | (uint32_t)(u & 0xffff);
    if (n < 0) {
        v = 0 - v;                              // neg.l d0, moveq #-1,d1
        if ((int64_t)v < 0 && b >= 0 && !plant)
            v += (uint64_t)(int64_t)b;          // tst.l d2, bmi.s; add.l d2,d0, addx.l d3,d1
    } else if (b < 0 && v && !plant)
        v += (uint64_t)(int64_t)b;              // .apos: tst.l d2, tst.l d0; the add
    *out = (int64_t)v;
    return true;
}

// p5wholemod with a whole dividend l in d0, not widened: d3 = a's high
// word : |m|, the digits hi and lo of |l| in d0 (hi skipped when 0)
bool fast_wmodl(int32_t l, int32_t b, int64_t *out)
{
    uint32_t d3 = mag32(b), d1 = mag32(l), d0;

    d3 = (d3 & 0xffff0000u) | ((uint32_t)l >> 16);  // swap d0, move.w d0,d3
    d3 = (d3 << 16) | (d3 >> 16);               // swap d3: the sign of a : |m|
    if (!(d3 & 0xffff))
        return false;
    d0 = d1 >> 16;                              // moveq #0,d0, swap d1, move.w d1,d0: 0:hi
    if (d0 && !divu(d0, d3 & 0xffff))           // beq.s: 0
        return false;
    d0 = (d0 & 0xffff0000u) | (d1 & 0xffff);    // swap d1, move.w d1,d0: r:lo
    if (!divu(d0, d3 & 0xffff))
        return false;
    d0 &= 0xffff0000u;                          // clr.w d0
    uint32_t hi = 0;                            // moveq #0,d1
    if ((int32_t)d3 < 0) {                      // tst.l d3
        d0 = 0u - d0;                           // neg.l d0
        if ((int32_t)d0 < 0) {
            uint64_t v = ((uint64_t)0xffffffffu << 32) | d0;     // moveq #-1,d1
            if (b >= 0)                         // tst.l d2, bmi.s .done
                v += (uint64_t)(int64_t)b;      // add.l d2,d0, addx.l d3,d1
            *out = (int64_t)v;
            return true;
        }
    } else if (b < 0 && d0) {                   // .apos: tst.l d2, tst.l d0
        *out = (int64_t)((uint64_t)d0 + (uint64_t)(int64_t)b);
        return true;
    }
    *out = (int64_t)(((uint64_t)hi << 32) | d0);
    return true;
}

// p5qmod for the 16.16 value a and the whole divisor m (not 0) against
// q48mod's low 32 bits and the 16.16 Mod
bool qmod_ok(int32_t a, int32_t m, bool plant = false)
{
    int32_t b = (int32_t)((uint32_t)m << 16), got;
    unsigned f = 0;

    return fast_qmod(a, b, &got, plant) && got == exprarith_q16(ETO_MOD, a, b, &f)
           && got == (int32_t)(uint32_t)(uint64_t)q48(ETO_MOD, exprarith_q16_q48(a), exprarith_q16_q48(b));
}

// p5wholemod for the 48.16 value n and the whole divisor m (not 0)
bool wmod_ok(int64_t n, int32_t m, bool plant = false)
{
    int32_t b = (int32_t)((uint32_t)m << 16);
    int64_t got;

    return fast_wmod(n, b, &got, plant) && got == q48(ETO_MOD, n, exprarith_q16_q48(b));
}

// p5wholemod for the whole dividend l (not widened) and the whole divisor m
bool wmodl_ok(int32_t l, int32_t m)
{
    int32_t b = (int32_t)((uint32_t)m << 16);
    int64_t got;

    return fast_wmodl(l, b, &got) && got == q48(ETO_MOD, exprarith_whole_q48(l), exprarith_q16_q48(b));
}

} // namespace

TEST_CASE("exprarith: Mod by a whole divisor equals q48mod", "[exprarith]")
{
    uint64_t seed = 0x3d1ull;
    std::vector<int32_t> qs = { 0, 1, -1, 0xffff, -0xffff, 0x8000, -0x8000, 0x10000, -0x10000, 0x7fffffff,
                                -0x7fffffff, (int32_t)0x80000000u, 0x7fff0000, -0x7fff0000, 0x7fff8000,
                                -0x7fff8000, 0x30000, -0x30000, 0x2c000, -0x1c000 };
    std::vector<int32_t> ls = { 0, 1, -1, 7, -7, 0xffff, -0xffff, 0x10000, -0x10000, 0x7fffffff, -0x7fffffff,
                                (int32_t)0x80000000u, 100000, -100000, 0x7fff, -0x8000, 0x12345678 };
    std::vector<int64_t> ns = { 0, 1, -1, 0x10000, -0x10000, 0x7fffffffLL << 16, -(0x7fffffffLL << 16),
                                -(0x80000000LL << 16), (int64_t)0x00007fffffffffffLL << 16,
                                -((int64_t)0x00007fffffffffffLL << 16), 0x7fffffffffffffffLL,
                                -0x7fffffffffffffffLL, (int64_t)0x8000000000000000ULL, 0x123456789abcLL,
                                -0x123456789abcLL, 0xffffffffLL, -0xffffffffLL, 0x7fff8000LL << 16 };
    for (int i = 0; i < 40; i++) {
        uint64_t v = ((uint64_t)rnd32(seed) << 32) | rnd32(seed);
        qs.push_back((int32_t)rnd32(seed));
        qs.push_back((int32_t)rnd32(seed) >> (rnd32(seed) % 31));
        ns.push_back((int64_t)v >> (rnd32(seed) % 40));
        ls.push_back((int32_t)rnd32(seed));
        ls.push_back((int32_t)rnd32(seed) >> (rnd32(seed) % 31));
    }
    for (int32_t l : ls)
        ns.push_back(exprarith_whole_q48(l));
    for (int32_t a : qs)
        ns.push_back(exprarith_q16_q48(a));
    bool ok = true;
    int64_t bad = 0;
    int32_t badm = 0;
    for (int32_t m : word_values(-32768, 32767)) {
        if (!m)
            continue;
        for (int32_t a : qs)
            if (ok && !qmod_ok(a, m)) {
                ok = false;
                bad = a;
                badm = m;
            }
        for (int64_t n : ns)
            if (ok && !wmod_ok(n, m)) {
                ok = false;
                bad = n;
                badm = m;
            }
        for (int32_t l : ls)
            if (ok && !wmodl_ok(l, m)) {
                ok = false;
                bad = l;
                badm = m;
            }
    }
    INFO("a ", bad, " m ", badm);
    CHECK(ok);
    // every Long dividend in steps for the divisors 1, -1, 3, 32767, -32768
    for (int32_t m : { 1, -1, 3, 32767, -32768 })
        for (int64_t l = INT32_MIN; l <= INT32_MAX && ok; l += 4194301)
            ok = wmodl_ok((int32_t)l, m) && wmodl_ok((int32_t)(l | 0xffff), m);
    CHECK(ok);
    for (int i = 0; i < 600 && ok; i++) {
        uint64_t v = ((uint64_t)rnd32(seed) << 32) | rnd32(seed);
        int64_t n = (int64_t)v >> (rnd32(seed) % 48);
        int32_t a = (int32_t)rnd32(seed);
        int32_t l = (int32_t)rnd32(seed) >> (rnd32(seed) % 32);
        int32_t m = (int32_t)(rnd32(seed) & 0xffff) - 32768;
        if (m)
            ok = qmod_ok(a, m) && wmod_ok(n, m) && wmodl_ok(l, m);
    }
    CHECK(ok);
    // a planted error is seen: the divisor not added to a remainder of the
    // other sign (both signs of the divisor)
    bool qseen = false, wseen = false;
    for (int32_t a : qs)
        qseen |= !qmod_ok(a, 3, true) || !qmod_ok(a, -3, true);
    for (int64_t n : ns)
        wseen |= !wmod_ok(n, 3, true) || !wmod_ok(n, -3, true);
    CHECK(qseen);
    CHECK(wseen);
}

// --------------------------------- the 16.16 Mod with a fraction (speed review)
// compilerlib's q16mod step by step: |b| below $10000 two DIVU; else |a|
// and |b| shifted right until b' fits a word, one DIVU for the estimate q
// (a word quotient: an overflow fails), q * |b| by two MULU modulo 2^32,
// the borrow of |a| - q |b| and the adds of |b| until the sum carries
// (counted: more than two fail), a's sign, b added when the remainder is
// not 0 and a's sign is not b's (the floor Mod, #1197); against
// exprarith_q16's Mod and q48mod's low 32 bits.

namespace {

// plant: no add-back after the borrow (the planted error)
bool fast_q16mod(int32_t a, int32_t b, int32_t *out, bool plant = false)
{
    uint32_t d4 = mag32(b), d2 = mag32(a), d3;

    if (!b)
        return false;
    if (d4 <= 0xffff) {
        d3 = d2 >> 16;                          // moveq #0, swap, move.w: 0:hi
        if (d3 && !divu(d3, d4))                // beq.s: 0
            return false;
        d3 = (d3 & 0xffff0000u) | (d2 & 0xffff);    // swap, move.w: r:lo
        if (!divu(d3, d4))
            return false;
        d3 >>= 16;                              // clr.w, swap: the remainder
    } else {
        uint32_t bs = d4, as = d2;
        while (bs > 0xffff) {                   // lsr.l #1 both, cmp.l #$ffff
            bs >>= 1;
            as >>= 1;
        }
        if (!divu(as, bs))
            return false;
        uint32_t q = as & 0xffff;
        uint32_t p = ((q * (d4 >> 16)) << 16) + q * (d4 & 0xffff);  // two MULU, modulo 2^32
        d3 = d2 - p;
        if (d2 < p && !plant) {                 // bcc.s
            int adds = 0;
            for (;;) {
                uint32_t s = d3 + d4;
                bool c = s < d3;
                d3 = s;
                adds++;
                if (c)
                    break;
            }
            if (adds > 2)
                return false;
        }
    }
    if (d3) {                                   // tst.l d3, beq.s
        if (a < 0)
            d3 = 0u - d3;                       // neg.l d3
        if ((int32_t)((uint32_t)a ^ (uint32_t)b) < 0)
            d3 += (uint32_t)b;                  // eor.l d1,d0, bpl.s; add.l d1,d3
    }
    *out = (int32_t)d3;
    return true;
}

bool q16mod_ok(int32_t a, int32_t b, bool plant = false)
{
    int32_t got;
    unsigned f = 0;

    return fast_q16mod(a, b, &got, plant) && got == exprarith_q16(ETO_MOD, a, b, &f)
           && got == (int32_t)(uint32_t)(uint64_t)q48(ETO_MOD, exprarith_q16_q48(a), exprarith_q16_q48(b));
}

} // namespace

TEST_CASE("exprarith: q16mod equals the exact 16.16 Mod", "[exprarith]")
{
    uint64_t seed = 0x6e5ull;
    std::vector<int32_t> bs = { 1, -1, 2, 0x8000, -0x8000, 0xffff, -0xffff, 0x10001, -0x10001, 0x18000, -0x18000,
                                0x34000, 0xc000, 0x7fffffff, -0x7fffffff, (int32_t)0x80000000u, 0x40004000,
                                0x7fff0001, 0x1ffff, 0x20000 - 1, 0x40000001, -0x40000001 };
    // every place of the divisor's top bit with the values around it
    for (int k = 16; k < 31; k++)
        for (int32_t d : { -1, 0, 1 }) {
            bs.push_back((int32_t)((1u << k) + (uint32_t)d));
            bs.push_back(-(int32_t)((1u << k) + (uint32_t)d));
        }
    for (int i = 0; i < 24; i++)
        bs.push_back((int32_t)rnd32(seed) >> (rnd32(seed) % 31));
    bool ok = true;
    int32_t bada = 0, badb = 0;
    for (int32_t b : bs) {
        if (!b)
            continue;
        ok = each_quick(seed, [&](int32_t a) {
            if (!q16mod_ok(a, b) || !q16mod_ok(-a, b)) {
                bada = a;
                badb = b;
                return false;
            }
            return true;
        });
        if (!ok)
            break;
    }
    INFO("a ", bada, " b ", badb);
    CHECK(ok);
    // the dividend's edges for the chosen divisors below 1 and every 33554393rd above
    const int32_t as[] = { 0, 1, -1, 0x7fffffff, -0x7fffffff, (int32_t)0x80000000u, 0x7fff0000, 0x12345 };
    std::vector<int32_t> bsl = word_values(-65535, 65535);
    for (int64_t b = INT32_MIN; b <= INT32_MAX; b += 33554393)
        bsl.push_back((int32_t)b);
    for (int32_t b : bsl)
        for (int32_t a : as)
            if (b && ok && !q16mod_ok(a, b)) {
                ok = false;
                bada = a;
                badb = b;
            }
    INFO("a ", bada, " b ", badb);
    CHECK(ok);
    for (int i = 0; i < 600 && ok; i++) {
        int32_t a = (int32_t)rnd32(seed) >> (rnd32(seed) % 32), b = (int32_t)rnd32(seed) >> (rnd32(seed) % 32);
        if (b)
            ok = q16mod_ok(a, b);
    }
    CHECK(ok);
    // a planted error is seen: the estimate too large left uncorrected
    bool seen = false;
    for (int i = 0; i < 200000 && !seen; i++) {
        int32_t a = (int32_t)rnd32(seed), b = (int32_t)rnd32(seed) >> (rnd32(seed) % 16);
        if (b)
            seen = !q16mod_ok(a, b, true);
    }
    CHECK(seen);
}

// ------------------------------- a Long times a Quick in 48.16 (speed review)
// compilerlib's q48mull step by step: the magnitudes, two MULU when a
// factor is below $10000 (swapped to the second place), else four (the
// cross products' sum stays below 2^32: a carry fails), the sign in 64 bits; against
// q48mul's product of the Long widened (exprarith_q48).

namespace {

// plant: the carry of the low long dropped (the planted error)
int64_t fast_q48mull(int32_t a, int32_t b, bool plant = false)
{
    uint32_t x = mag32(a), y = mag32(b);
    uint32_t hi, lo;

    if ((y >> 16) && !(x >> 16))
        std::swap(x, y);                        // exg: y below $10000
    if (!(y >> 16)) {
        uint32_t t = (x >> 16) * y, l0 = (x & 0xffff) * y;
        lo = l0 + (t << 16);
        hi = (t >> 16) + (lo < l0);             // addx
    } else {
        uint32_t c1 = (x >> 16) * (y & 0xffff), h = (x >> 16) * (y >> 16);
        uint32_t c2 = (x & 0xffff) * (y >> 16), l0 = (x & 0xffff) * (y & 0xffff);
        uint32_t c = c1 + c2;
        if (c < c1)
            return INT64_MIN;                   // no carry in the code
        hi = h + (c >> 16);
        lo = l0 + (c << 16);
        hi += lo < l0 && !plant;                // addx
    }
    uint64_t v = ((uint64_t)hi << 32) | lo;
    if ((int32_t)((uint32_t)a ^ (uint32_t)b) < 0)
        v = 0 - v;
    return (int64_t)v;
}

// l a whole number, q a 16.16 value, in both orders
bool q48mull_ok(int32_t l, int32_t q, bool plant = false)
{
    int64_t want = q48(ETO_MUL, exprarith_whole_q48(l), exprarith_q16_q48(q));

    return fast_q48mull(l, q, plant) == want && fast_q48mull(q, l, plant) == want;
}

} // namespace

TEST_CASE("exprarith: q48mull equals q48mul of a Long and a Quick", "[exprarith]")
{
    uint64_t seed = 0x2b7ull;
    std::vector<int32_t> ls = { 0, 1, -1, 2, 100, -100, 0x7fff, -0x8000, 0xffff, -0xffff, 0x10000, -0x10000,
                                100000, -100000, 0x7fffffff, -0x7fffffff, (int32_t)0x80000000u, 0x12345678 };
    for (int i = 0; i < 30; i++)
        ls.push_back((int32_t)rnd32(seed) >> (rnd32(seed) % 32));
    bool ok = true;
    int32_t badl = 0, badq = 0;
    for (int32_t l : ls) {
        ok = each_quick(seed, [&](int32_t q) {
            if (!q48mull_ok(l, q) || !q48mull_ok(l, -q)) {
                badl = l;
                badq = q;
                return false;
            }
            return true;
        });
        if (!ok)
            break;
    }
    INFO("l ", badl, " q ", badq);
    CHECK(ok);
    for (int i = 0; i < 600 && ok; i++) {
        int32_t l = (int32_t)rnd32(seed) >> (rnd32(seed) % 32), q = (int32_t)rnd32(seed) >> (rnd32(seed) % 32);
        ok = q48mull_ok(l, q);
    }
    CHECK(ok);
    // a planted error is seen: the low long's carry dropped
    CHECK(!q48mull_ok(0x7fffffff, 0x7fffffff, true));
}

// ------------------------------------- two Quicks under a wanted Long (speed review)
// a product of two 16.16 values at the top under a wanted Long, or with a
// whole number added there, is qqmult's floor(q * p) (exprarith_mixed, the
// routine of #1178): with the cut of #1221 it is the 48.16 product rounded
// down (exprarith_q48_down, exprarith_q48_floor), floor(x + l) = floor(x) +
// l for a whole l.

namespace {

bool qqmult_ok(int32_t a, int32_t b, int32_t l, bool plant = false)
{
    unsigned f = 0;
    int64_t x = (plant ? exprarith_q48 : exprarith_q48_down)(ETO_MUL, exprarith_q16_q48(a), exprarith_q16_q48(b), &f);
    int32_t m = exprarith_mixed(ETO_MUL, a, 1, b, 1, &f);

    return m == exprarith_q48_floor(x, ET_LONG, &f)
           && (int32_t)((uint32_t)m + (uint32_t)l)
                  == exprarith_q48_floor(exprarith_q48(ETO_ADD, x, exprarith_whole_q48(l), &f), ET_LONG, &f);
}

} // namespace

TEST_CASE("exprarith: qqmult equals the 48.16 product rounded down (#1221)", "[exprarith]")
{
    uint64_t seed = 0x9c3ull;
    int32_t bs[24] = { 1, -1, 0x8000, -0x8000, 0xffff, -0xffff, 0x10000, -0x10000, 0x18000, -0x18000,
                       0x7fffffff, (int32_t)0x80000000u, 0x7fff0001, -0x7fff0001, 0x14000, 0x30000 };
    for (int i = 16; i < 24; i++)
        bs[i] = (int32_t)rnd32(seed);
    bool ok = true;
    int32_t bada = 0, badb = 0;
    for (int32_t b : bs) {
        ok = each_quick(seed, [&](int32_t a) {
            if (!qqmult_ok(a, b, 5) || !qqmult_ok(a, b, (int32_t)rnd32(seed))) {
                bada = a;
                badb = b;
                return false;
            }
            return true;
        });
        if (!ok)
            break;
    }
    INFO("a ", bada, " b ", badb);
    CHECK(ok);
    for (int i = 0; i < 600 && ok; i++) {
        int32_t a = (int32_t)rnd32(seed) >> (rnd32(seed) % 24), b = (int32_t)rnd32(seed) >> (rnd32(seed) % 24);
        ok = qqmult_ok(a, b, (int32_t)rnd32(seed) >> (rnd32(seed) % 32));
    }
    CHECK(ok);
    // a planted error is seen: q48mul's cut towards zero (-0.5 * 1/65536:
    // 0 instead of -1)
    CHECK(!qqmult_ok(1, -0x8000, 5, true));
    CHECK(qqmult_ok(1, -0x8000, 5));
}

// ------------------------------------- the conversions (type-system-rework 4.3)
// exprarith_q48_quick, exprarith_ffp_whole and exprarith_ffp_quick (the
// values of compilerlib's q48sat, f2l and f2q, libs/tests/libtest_q48.c)
// against the exact value of the Float as a double (a 24-bit mantissa
// times a power of 2 is exact in a double), for every exponent, mantissas
// with bit 31 set or not, both signs.

namespace {

double ffpvalue(uint32_t f)
{
    double v = std::ldexp((double)(f >> 8), (int)(f & 0x7f) - 64 - 24);

    return f & 0x80 ? -v : v;
}

// cut towards zero, the low 32 bits
int32_t ffp_whole_want(uint32_t f, bool *ovf)
{
    double t = std::trunc(ffpvalue(f));     // |t| < 2^63

    *ovf = t > 2147483647.0 || t < -2147483648.0;
    return (int32_t)(uint32_t)(uint64_t)(int64_t)t;
}

// cut towards zero to 1/65536, saturated
int32_t ffp_quick_want(uint32_t f, bool *ovf)
{
    double q = std::trunc(ffpvalue(f) * 65536.0);

    *ovf = q > 2147483647.0 || q < -2147483648.0;
    return q > 2147483647.0 ? INT32_MAX : q < -2147483648.0 ? INT32_MIN : (int32_t)q;
}

}  // namespace

TEST_CASE("exprarith: 48.16 to a Quick saturates (P2)", "[exprarith]")
{
    const struct { int64_t v; int32_t want; bool ovf; } c[] = {
        {0, 0, false},
        {1, 1, false},
        {-1, -1, false},
        {0x7fffffff, 0x7fffffff, false},
        {0x80000000ll, 0x7fffffff, true},
        {-0x80000000ll, INT32_MIN, false},
        {-0x80000001ll, INT32_MIN, true},
        {0x100000000ll, 0x7fffffff, true},
        {-0x100000000ll, INT32_MIN, true},
        {INT64_MAX, 0x7fffffff, true},
        {INT64_MIN, INT32_MIN, true},
        {exprarith_whole_q48(100000), 0x7fffffff, true},   // z.q=l, l.l=100000
        {exprarith_whole_q48(-32768), INT32_MIN, false},
        {exprarith_whole_q48(32767) + 0xffff, 0x7fffffff, false},
        {-0x18000, -0x18000, false},
    };

    for (const auto &k : c) {
        unsigned f = 0;

        CAPTURE((long long)k.v);
        CHECK(exprarith_q48_quick(k.v, &f) == k.want);
        CHECK(f == (k.ovf ? (unsigned)EXA_OVF : 0u));
    }
    {
        unsigned f = 0;
        // y.q=q*40000 with q=1.5: 60000 beyond the Quick range
        int64_t p = exprarith_q48(ETO_MUL, exprarith_q16_q48(0x18000), exprarith_whole_q48(40000), &f);

        CHECK(exprarith_q48_quick(p, &f) == 0x7fffffff);
    }
}

TEST_CASE("exprarith: a Float to a whole number and a Quick", "[exprarith]")
{
    std::vector<uint32_t> mant = {0x80000000, 0x80000100, 0x80008000, 0xc0000000, 0xaaaaaa00, 0xffffff00,
                                  0xfffffe00, 0x80ffff00, 0xe6666600, 0x95029000, 0xffff0000, 0x80010000,
                                  0x00000100, 0x7fffff00, 0x00800000, 0};
    uint32_t seed = 0x4f2a1d3b;

    for (int k = 0; k < 24; k++) {
        seed = seed * 1103515245u + 12345u;
        mant.push_back((seed ^ (seed << 7)) & 0xffffff00u);
    }
    for (uint32_t e = 0; e < 128; e++)
        for (uint32_t m : mant)
            for (uint32_t sg = 0; sg < 2; sg++) {
                uint32_t v = m | e | (sg ? 0x80u : 0u);
                bool ovf;
                unsigned f = 0;
                int32_t want = ffp_whole_want(v, &ovf);

                CAPTURE(hex((int32_t)v));
                CHECK(exprarith_ffp_whole(v, ET_LONG, &f) == want);
                CHECK(f == (ovf ? (unsigned)EXA_OVF : 0u));
                f = 0;
                CHECK(exprarith_ffp_whole(v, ET_WORD, &f) == (int16_t)(uint16_t)(uint32_t)want);
                CHECK(exprarith_ffp_whole(v, ET_BYTE, &f) == (int16_t)(uint16_t)(uint32_t)want);
                f = 0;
                want = ffp_quick_want(v, &ovf);
                CHECK(exprarith_ffp_quick(v, &f) == want);
                CHECK(f == (ovf ? (unsigned)EXA_OVF : 0u));
            }
}

TEST_CASE("exprarith: the Float conversions of the spec's scenarios", "[exprarith]")
{
    unsigned f = 0;

    // r.l=f with f.f=1e10: cut towards zero, wrapped (I8 A+C)
    CHECK(exprarith_ffp_whole(0x9502f962, ET_LONG, &f) == 1410065408);
    CHECK(f == EXA_OVF);
    f = 0;
    // r1.l=-1.4 (a Float) -1, r2.l=f with f=-2.5 -2, -1.5 as a Float -1
    CHECK(exprarith_ffp_whole(0xb33333c1, ET_LONG, &f) == -1);
    CHECK(exprarith_ffp_whole(0xa00000c2, ET_LONG, &f) == -2);
    CHECK(exprarith_ffp_whole(0xc00000c1, ET_BYTE, &f) == -1);
    // r3.l=v^n with v=-2.5, n=3: -15.625 -15
    CHECK(exprarith_ffp_whole(0xfa0000c4, ET_LONG, &f) == -15);
    CHECK(f == 0);
    // 2^31 wraps, -2^31 fits; SPFix gives $7FFFFFFF for the first
    CHECK(exprarith_ffp_whole(0x80000060, ET_LONG, &f) == INT32_MIN);
    CHECK(f == EXA_OVF);
    f = 0;
    CHECK(exprarith_ffp_whole(0x800000e0, ET_LONG, &f) == INT32_MIN);
    CHECK(f == 0);
    // x.q=f/10 with f=-144: -14.4 cut towards zero $FFF1999A (rounded down
    // $FFF19999; the decision of 2026-11-30, "review 1's questions")
    CHECK(exprarith_ffp_quick(0xe66666c4, &f) == (int32_t)0xfff1999a);
    CHECK(exprarith_ffp_quick(0xe6666644, &f) == 0x000e6666);
    CHECK(f == 0);
    // saturation: 32768 and -32768.5, -32768 fits
    CHECK(exprarith_ffp_quick(0x80000050, &f) == 0x7fffffff);
    CHECK(f == EXA_OVF);
    f = 0;
    CHECK(exprarith_ffp_quick(0x800080d0, &f) == INT32_MIN);
    CHECK(f == EXA_OVF);
    f = 0;
    CHECK(exprarith_ffp_quick(0x800000d0, &f) == INT32_MIN);
    CHECK(f == 0);
    // x.q=(-3)^3: SPPow's -27.0000057 ($D80003C5) is -27, not -27.0000153
    CHECK(exprarith_ffp_quick(0xd80003c5, &f) == (int32_t)0xffe50000);
    CHECK(exprarith_ffp_quick(0xd8000345, &f) == 0x001b0000);
    // -1.5 and -1.4 (a Float): -1.5 exactly, -1.4 cut to -$16666
    CHECK(exprarith_ffp_quick(0xc00000c1, &f) == -0x18000);
    CHECK(exprarith_ffp_quick(0xb33333c1, &f) == -0x16666);
    CHECK(f == 0);
    // below 1/65536: 0 for both signs; -0 is 0
    CHECK(exprarith_ffp_quick(0x80000030, &f) == 0);
    CHECK(exprarith_ffp_quick(0x800000b0, &f) == 0);
    CHECK(exprarith_ffp_quick(0x80, &f) == 0);
    CHECK(exprarith_ffp_whole(0x80, ET_LONG, &f) == 0);
    CHECK(f == 0);
}

// --------------------------------------------- the exact Float Mod (p5fmod)
// eval.c's p5fmod step by step on two FFP values (the mantissa in bits
// 31-8, the sign bit 7, the exponent in bits 6-0, excess 64): the remainder
// of |a| by |b| on the mantissas, one doubling per step of the exponent
// difference, normalized; against the exact remainder of the two values
// (a 128-bit integer for exponent differences up to 100).  The floor Mod's
// |b| - r of differing signs is SPSub's, not mirrored: its exact value is
// checked instead.

namespace {

// the remainder r of |a| by |b| as p5fmod's code finds it (FFP, positive;
// 0 for 0 or an underflow); a and b not 0; plant: the doublings left out
uint32_t fmod_rem(uint32_t a, uint32_t b, bool plant = false)
{
    int k = (int)(a & 0x7f) - (int)(b & 0x7f);
    uint32_t mb = b >> 8, r = a >> 8;
    int e = (int)(b & 0x7f);

    if (k < 0)
        return a & ~0x80u;                      // .small: |a| below |b|
    if (r >= mb)
        r -= mb;                                // ma mod mb
    while (k-- > 0 && !plant) {                 // .loop
        r += r;
        if (r >= mb)
            r -= mb;
    }
    if (!r)
        return 0;
    while (!(r & 0x800000u)) {                  // .norm
        r += r;
        if (--e < 0)
            return 0;
    }
    return (r << 8) | (uint32_t)e;
}

// an FFP value's magnitude as m * 2^(e - 88), m its 24-bit mantissa
void ffp_parts(uint32_t f, uint64_t *m, int *e)
{
    *m = f >> 8;
    *e = (int)(f & 0x7f);
}

// the exact |a| mod |b| equals fmod_rem's value (exponent differences up
// to 100, the 128-bit product)
bool fmod_rem_ok(uint32_t a, uint32_t b, bool plant = false)
{
    uint64_t ma, mb, mr;
    int ea, eb, er;
    uint32_t r = fmod_rem(a, b, plant);

    ffp_parts(a, &ma, &ea);
    ffp_parts(b, &mb, &eb);
    if (ea < eb)
        return r == (a & ~0x80u) && (ea < eb - 1 || ma < 2 * mb);   // |a| < |b|
    if (ea - eb > 100)
        return true;
    unsigned __int128 A = (unsigned __int128)ma << (ea - eb), R = A % mb;
    if (!r) {
        // 0, or an underflow: the normalization shifts below exponent 0
        int sh = 0;

        while (R && !(R & 0x800000u)) {
            R <<= 1;
            sh++;
        }
        return R == 0 || eb - sh < 0;
    }
    ffp_parts(r, &mr, &er);
    // r = mr * 2^(er - 88) must be R * 2^(eb - 88)
    return er <= eb && (unsigned __int128)mr == R << (eb - er);
}

} // namespace

TEST_CASE("exprarith: the exact Float Mod's remainder (p5fmod)", "[exprarith]")
{
    uint64_t seed = 0xf30dull;
    bool ok = true;
    uint32_t bada = 0, badb = 0;

    for (int i = 0; i < 600 && ok; i++) {
        uint32_t ma = 0x800000u | (rnd32(seed) & 0x7fffffu), mb = 0x800000u | (rnd32(seed) & 0x7fffffu);
        uint32_t ea = 1 + rnd32(seed) % 126, eb = 1 + rnd32(seed) % 126;

        if (i % 3 == 0)
            ea = eb + rnd32(seed) % 40 >= 127 ? 126 : eb + rnd32(seed) % 40;
        uint32_t a = (ma << 8) | (rnd32(seed) & 0x80) | ea, b = (mb << 8) | (rnd32(seed) & 0x80) | eb;
        if (!fmod_rem_ok(a, b)) {
            ok = false;
            bada = a;
            badb = b;
        }
    }
    INFO("a ", bada, " b ", badb);
    CHECK(ok);
    // 1e10 Mod 3 (1e10 = $9502F962, 3 = $C0000042): 1, the value of the
    // fold (before: about 3.56e9, the quotient saturated by SPFix)
    CHECK(fmod_rem(0x9502f962u, 0xc0000042u) == 0x80000041u);
    // 7.5 Mod 2: 1.5; 2 Mod 7.5: 2
    CHECK(fmod_rem(0xf0000043u, 0x80000042u) == 0xc0000041u);
    CHECK(fmod_rem(0x80000042u, 0xf0000043u) == 0x80000042u);
    // a planted error is seen: the remainder taken without the doublings
    CHECK(!fmod_rem_ok(0x9502f962u, 0xc0000042u, true));
}

// exprarith_dec_ffp (#1239): a decimal number sig * 10^dexp as the nearest
// FFP value; the expected patterns computed by hand from the exact value
// (the mantissa's 24 bits, up from the midpoint as SPFlt rounds)
TEST_CASE("exprarith: a decimal number to the nearest Float (#1239)", "[exprarith]")
{
    unsigned f = 0;

    // whole numbers from 2^23: 8388608, 2^31-1 and 2^31 (2^31), 2^32
    CHECK(exprarith_dec_ffp(8388608u, 0, 0, &f) == 0x80000058u);
    CHECK(exprarith_dec_ffp(2147483647u, 0, 0, &f) == 0x80000060u);
    CHECK(exprarith_dec_ffp(2147483648u, 0, 0, &f) == 0x80000060u);
    CHECK(exprarith_dec_ffp(4294967296u, 0, 0, &f) == 0x80000061u);
    CHECK(exprarith_dec_ffp(5000000000u, 0, 0, &f) == 0x9502f961u);
    // 2147483647.0 as its digits 21474836470 * 10^-1; 2.147483647e9
    CHECK(exprarith_dec_ffp(21474836470u, -1, 0, &f) == 0x80000060u);
    CHECK(exprarith_dec_ffp(2147483647u, 0, 0, &f) == 0x80000060u);
    // fractions: 3.14159265 and 3.1415926535 (pi's Float), 0.123456789,
    // 1e-10 (the original: $C2F09922, about 7.09e-10)
    CHECK(exprarith_dec_ffp(314159265u, -8, 0, &f) == 0xc90fdb42u);
    CHECK(exprarith_dec_ffp(31415926535u, -10, 0, &f) == 0xc90fdb42u);
    CHECK(exprarith_dec_ffp(123456789u, -9, 0, &f) == 0xfcd6ea3du);
    CHECK(exprarith_dec_ffp(1u, -10, 0, &f) == 0xdbe6ff1fu);
    // 1.3: the nearest value $A6666641 (the old path's $A6666741)
    CHECK(exprarith_dec_ffp(13u, -1, 0, &f) == 0xa6666641u);
    // exponents: 9000000e1, 1e10 (as facts[10])
    CHECK(exprarith_dec_ffp(9000000u, 1, 0, &f) == 0xaba9505bu);
    CHECK(exprarith_dec_ffp(1u, 10, 0, &f) == 0x9502f962u);
    CHECK(f == 0);

    // the largest Float and above: 2^63 - 2^39; its midpoint with 2^63
    // rounds up (out of range), one below the midpoint rounds down
    CHECK(exprarith_dec_ffp(9223371487098961920u, 0, 0, &f) == 0xffffff7fu);
    CHECK(f == 0);
    CHECK(exprarith_dec_ffp(9223371761976868863u, 0, 0, &f) == 0xffffff7fu);
    CHECK(f == 0);
    CHECK(exprarith_dec_ffp(9223371761976868864u, 0, 0, &f) == 0xffffff7fu);
    CHECK(f == EXA_OVF);
    f = 0;
    CHECK(exprarith_dec_ffp(9223372036854775808u, 0, 0, &f) == 0xffffff7fu);
    CHECK(f == EXA_OVF);
    f = 0;
    CHECK(exprarith_dec_ffp(1u, 19, 0, &f) == 0xffffff7fu);   // 1e19
    CHECK(f == EXA_OVF);
    f = 0;
    CHECK(exprarith_dec_ffp(1u, 400, 0, &f) == 0xffffff7fu);
    CHECK(f == EXA_OVF);
    f = 0;

    // the smallest Float $80000000 (2^-65 = 2.71050543121376108...e-20,
    // reached by rounding) and below it: 0
    CHECK(exprarith_dec_ffp(271050543121376108u, -37, 0, &f) == 0x80000000u);
    CHECK(exprarith_dec_ffp(3u, -20, 0, &f) == 0x8dabc600u);
    CHECK(exprarith_dec_ffp(2u, -20, 0, &f) == 0u);
    CHECK(exprarith_dec_ffp(1u, -24, 0, &f) == 0u);
    CHECK(exprarith_dec_ffp(1u, -400, 0, &f) == 0u);
    CHECK(exprarith_dec_ffp(0u, 5, 0, &f) == 0u);
    CHECK(f == 0);

    // ties: 16777217 and 16777219 round up, as SPFlt rounds the Longs
    // ($80000159, $80000259: measured); also from 167772170e-1
    CHECK(exprarith_dec_ffp(16777217u, 0, 0, &f) == 0x80000159u);
    CHECK(exprarith_dec_ffp(16777219u, 0, 0, &f) == 0x80000259u);
    CHECK(exprarith_dec_ffp(167772170u, -1, 0, &f) == 0x80000159u);
    // below a tie: 16777216.5 rounds down; the rest bit (a digit dropped
    // behind the 19 kept) does not carry a value past the midpoint, and a
    // value on or above it rounds up with or without it
    CHECK(exprarith_dec_ffp(167772165u, -1, 0, &f) == 0x80000059u);
    CHECK(exprarith_dec_ffp(167772165u, -1, 1, &f) == 0x80000059u);
    CHECK(exprarith_dec_ffp(16777216u, 0, 1, &f) == 0x80000059u);
    CHECK(exprarith_dec_ffp(16777217u, 0, 1, &f) == 0x80000159u);

    // 19 digits: with dexp -30, -40 (below the smallest Float) and 0
    CHECK(exprarith_dec_ffp(9999999999999999999u, -30, 1, &f) == 0xafebff1cu);
    CHECK(exprarith_dec_ffp(9999999999999999999u, -40, 1, &f) == 0u);
    CHECK(exprarith_dec_ffp(1234567890123456789u, 0, 1, &f) == 0x8910887du);
    CHECK(f == 0);
    CHECK(exprarith_dec_ffp(9999999999999999999u, 0, 1, &f) == 0xffffff7fu);
    CHECK(f == EXA_OVF);
}

// exprarith_q_ffp: an
// exact rational as the nearest FFP value, rounded once by SPFlt's rule;
// the patterns as exprarith_dec_ffp gives them for the same decimal values,
// the others computed by hand from the exact value
TEST_CASE("exprarith: an exact rational to the nearest Float (R1)", "[exprarith]")
{
    unsigned f = 0;

    // the decimal values of the change's forms: 0.1*3*10, 10^-6
    // (0.001*0.001), 1.3 and -1.3, 1E-6*3, 1.5E3*0.1, .25*0.1, 10^10
    // (1e5*1e5); 2/3 and 1/7
    CHECK(exprarith_q_ffp(3, 1, &f) == 0xc0000042u);
    CHECK(exprarith_q_ffp(1, 1000000, &f) == 0x8637bd2du);
    CHECK(exprarith_q_ffp(1, 1000000, &f) == exprarith_dec_ffp(1u, -6, 0, &f));
    CHECK(exprarith_q_ffp(13, 10, &f) == 0xa6666641u);
    CHECK(exprarith_q_ffp(-13, 10, &f) == 0xa66666c1u);
    CHECK(exprarith_q_ffp(13, -10, &f) == 0xa66666c1u);
    CHECK(exprarith_q_ffp(-13, -10, &f) == 0xa6666641u);
    CHECK(exprarith_q_ffp(3, 1000000, &f) == 0xc9539c2eu);
    CHECK(exprarith_q_ffp(150, 1, &f) == 0x96000048u);
    CHECK(exprarith_q_ffp(1, 40, &f) == 0xcccccd3bu);
    CHECK(exprarith_q_ffp(10000000000, 1, &f) == 0x9502f962u);
    CHECK(exprarith_q_ffp(2, 3, &f) == 0xaaaaab40u);
    CHECK(exprarith_q_ffp(1, 7, &f) == 0x9249253eu);
    // ties as SPFlt rounds the Longs: 16777217 and 16777219 up; 16777216.5
    // below the midpoint down, 16777217.5 above it up
    CHECK(exprarith_q_ffp(16777217, 1, &f) == 0x80000159u);
    CHECK(exprarith_q_ffp(16777219, 1, &f) == 0x80000259u);
    CHECK(exprarith_q_ffp(33554433, 2, &f) == 0x80000059u);
    CHECK(exprarith_q_ffp(33554435, 2, &f) == 0x80000159u);
    // 0, a denominator 0 (no value: 0), 1/(2^63-1) (2^-63, $80000002)
    CHECK(exprarith_q_ffp(0, 5, &f) == 0u);
    CHECK(exprarith_q_ffp(5, 0, &f) == 0u);
    CHECK(exprarith_q_ffp(1, INT64_MAX, &f) == 0x80000002u);
    CHECK(f == 0);
    // 2^63-1 rounds up to 2^63: above the largest Float
    CHECK(exprarith_q_ffp(INT64_MAX, 1, &f) == 0xffffff7fu);
    CHECK(f == EXA_OVF);
}

// exprarith_q48_ffp: a 48.16 value as a Float by qutofl's rule, the values
// of the scenarios of q48-to-float's spec delta (the 48.16 value * 65536);
// every Quick value and the wide values: libs_qutofl
TEST_CASE("exprarith: a 48.16 value to a Float (q48-to-float)", "[exprarith]")
{
    unsigned f = 0;

    // q1/b3 ($5555), its negation, qn/b3 (-$AAAB), q1/b3+q1 ($15555); the
    // fold of 1.0/3 is the same $5555
    CHECK(exprarith_q48_ffp(0x5555) == 0xaaaa003fu);
    CHECK(exprarith_q48_ffp(-0x5555) == 0xaaaa00bfu);
    CHECK(exprarith_q48_ffp(-0xaaab) == 0xaaab00c0u);
    CHECK(exprarith_q48_ffp(0x15555) == 0xaaaa8041u);
    // 1/65536 and -1/65536 (qa*qb), 3/65536
    CHECK(exprarith_q48_ffp(1) == 0x80000031u);
    CHECK(exprarith_q48_ffp(-1) == 0x800000b1u);
    CHECK(exprarith_q48_ffp(3) == 0xc0000032u);
    // 256 + 1/65536: the fraction below the mantissa, cut (the fold's
    // nearest rounding gave $80000149)
    CHECK(exprarith_q48_ffp(0x1000001) == 0x80000049u);
    CHECK(exprarith_q_ffp(0x1000001, 65536, &f) == 0x80000149u);
    // beyond the Quick range: 30000.5*5 = 150002.5; 8388608.5 and
    // 8388608.75 are 8388608.0; 33554433.75: the whole part rounded alone
    CHECK(exprarith_q48_ffp(0x249f28000ll) == 0x927ca052u);
    CHECK(exprarith_q48_ffp(0x8000008000ll) == 0x80000058u);
    CHECK(exprarith_q48_ffp(0x800000c000ll) == 0x80000058u);
    CHECK(exprarith_q48_ffp(0x2000001c000ll) == 0x8000005au);
    CHECK(exprarith_q48_ffp(0) == 0u);
}

// exprarith_dec_q48 (#1250): a decimal number as 48.16 cut down; the
// fraction given as its first digits (after the exponent moved the point)
// and a rest bit; the expected values computed by hand
TEST_CASE("exprarith: a decimal number to 48.16 cut down (#1250)", "[exprarith]")
{
    unsigned f = 0;

    // inexact values below 32768: the written value cut, not the FFP
    // value cut ($75304D00, $34153340, $0080199A)
    CHECK(exprarith_dec_q48(30000u, 3000000000000000u, 16, 0, &f) == 0x75304cccLL);
    CHECK(f == EXA_INEXACT);
    f = 0;
    CHECK(exprarith_dec_q48(13333u, 2000000000000000u, 16, 0, &f) == 0x34153333LL);
    CHECK(exprarith_dec_q48(128u, 1000000000000000u, 16, 0, &f) == 0x00801999LL);
    CHECK(exprarith_dec_q48(0u, 1u, 1, 0, &f) == 0x1999LL);
    CHECK(f == EXA_INEXACT);
    f = 0;
    // at the top of the Quick range: 32767.9999, 32767.99998 and
    // 32767 + 65535/65536 written with its 16 fraction digits (21 digits,
    // exact)
    CHECK(exprarith_dec_q48(32767u, 9999000000000000u, 16, 0, &f) == 0x7ffffff9LL);
    CHECK(exprarith_dec_q48(32767u, 99998u, 5, 0, &f) == 0x7ffffffeLL);
    f = 0;
    CHECK(exprarith_dec_q48(32767u, 9999847412109375u, 16, 0, &f) == 0x7fffffffLL);
    CHECK(f == 0);
    // more than 16 fraction digits: only the rest bit is left of them
    // (1/65536 + 10^-20 and 1/65536 - 10^-19)
    CHECK(exprarith_dec_q48(0u, 152587890625u, 16, 1, &f) == 1);
    CHECK(f == EXA_INEXACT);
    f = 0;
    CHECK(exprarith_dec_q48(0u, 152587890624u, 16, 1, &f) == 0);
    CHECK(f == EXA_INEXACT);
    f = 0;
    // 1e-5: below 1/65536
    CHECK(exprarith_dec_q48(0u, 1u, 5, 0, &f) == 0);
    CHECK(f == EXA_INEXACT);
    f = 0;
    // exact values: 1.5, 0.0625 with 16 digits, 0
    CHECK(exprarith_dec_q48(1u, 5u, 1, 0, &f) == 0x18000LL);
    CHECK(exprarith_dec_q48(0u, 625000000000000u, 16, 0, &f) == 0x1000LL);
    CHECK(exprarith_dec_q48(0u, 0u, 0, 0, &f) == 0);
    CHECK(f == 0);
    // beyond the Long range: 5368709117, 5368709117.5, 2^47-1; 2^47 is
    // beyond 48 signed integer bits
    CHECK(exprarith_dec_q48(5368709117u, 0u, 0, 0, &f) == (int64_t)5368709117LL * 65536);
    CHECK(exprarith_dec_q48(5368709117u, 5u, 1, 0, &f) == (int64_t)5368709117LL * 65536 + 0x8000);
    CHECK(exprarith_dec_q48(140737488355327u, 0u, 0, 0, &f) == (int64_t)140737488355327LL * 65536);
    CHECK(f == 0);
    CHECK(exprarith_dec_q48(140737488355328u, 0u, 0, 0, &f) == 0);
    CHECK(f == EXA_OVF);
}

// ------------------------------- a literal as its consumer's value (D2)
// exprarith_lit_conv (OpenSpec change single-expression-emitter, design D2,
// task 2.1): a literal under its minus signs as the value of the wanted
// type when the program is compiled, against the run-time conversion of
// the literal as the matrix's model computes it (EM_RULES_TSR: the value
// the code gives where the conversion stays), for the constants of the
// matrix's value sets (cb, cw, cl, cf of the sets A, B, I and J and their
// counts) in the destinations db, dw, dl, dq and df; a value that does not
// fit the destination is not converted at compile time (0).

namespace {

// the literal text (digits, perhaps a point) as the compiler reads it
struct exprarith_lit lit_of(const std::string &t)
{
    struct exprarith_lit k = {};
    size_t p = t.find('.');
    unsigned f = 0;

    k.point = p != std::string::npos;
    if (!k.point) {
        k.whole = (uint32_t)std::stoul(t);
        return k;
    }
    std::string w = t.substr(0, p), fr = t.substr(p + 1);
    uint64_t whole = std::stoull(w), frac = fr.empty() ? 0 : std::stoull(fr);

    k.ffp = exprarith_dec_ffp(std::stoull(w + fr), -(int)fr.size(), 0, &f);
    k.q = exprarith_dec_q48(whole, frac, (int)fr.size(), 0, &f);
    k.qset = 1;
    k.quick = !(f & EXA_INEXACT) && k.q < (int64_t)32768 * 65536;
    return k;
}

int litconv(const char *t, int neg, unsigned want, uint32_t *v)
{
    struct exprarith_lit k = lit_of(t);

    return exprarith_lit_conv(&k, neg, want, v);
}

} // namespace

TEST_CASE("exprarith: a literal as its consumer's value (D2)", "[exprarith]")
{
    const char *lits[] = {"3", "1000", "100000", "1.5", "200", "40000", "2", "2.5", "3.5", "20", "30"};
    const enum em_ctx ctxs[] = {EM_DB, EM_DW, EM_DL, EM_DQ, EM_DF};
    const unsigned want[] = {ET_BYTE, ET_WORD, ET_LONG, ET_QUICK, ET_FLOAT};
    int folded = 0, kept = 0;

    for (const char *l : lits)
        for (int neg = 0; neg < 2; neg++) {
            std::string text = std::string(neg ? "-" : "") + l;
            struct exprarith_lit k = lit_of(l);

            for (int i = 0; i < 5; i++) {
                uint32_t v = 0xdeadbeef;
                int ok = exprarith_lit_conv(&k, neg, want[i], &v);
                std::string m = model(text.c_str(), "", ctxs[i], TSR);

                CAPTURE(text, i, m);
                // the ideal value fits the destination: converted at compile time
                double x = std::stod(text);
                bool fits = want[i] == ET_FLOAT || (want[i] == ET_QUICK ? x >= -32768 && x < 32768
                                                    : want[i] == ET_BYTE ? x >= -128 && x < 128
                                                    : want[i] == ET_WORD ? x >= -32768 && x < 32768
                                                                         : true);
                CHECK(ok == (fits ? 1 : 0));
                if (ok) {
                    CHECK(dest(ctxs[i], (int32_t)v, 0) == m);
                    folded++;
                } else {
                    CHECK(v == 0xdeadbeef);
                    kept++;
                }
            }
        }
    CHECK(folded > 80);
    CHECK(kept > 0);
}

// the scenarios of the spec delta compiler/expression-types, "A constant is
// converted to its consumer when the program is compiled" (single-
// expression-emitter): a Quick literal by its digits (#1250), a Float one
// as its FFP value, a Long one of Float class cut towards zero (m.l=-1.9
// is -1, as the previous compiler's f2l gives it)
TEST_CASE("exprarith: the literals of the D2 scenarios", "[exprarith]")
{
    uint32_t v = 0;

    CHECK(litconv("0.9", 0, ET_QUICK, &v) == 1);
    CHECK(v == 0x0000e666u);
    CHECK(litconv("30000.3", 0, ET_QUICK, &v) == 1);
    CHECK(v == 0x75304cccu);
    CHECK(litconv("32767.9999", 0, ET_QUICK, &v) == 1);
    CHECK(v == 0x7ffffff9u);
    CHECK(litconv("32767.9999", 1, ET_QUICK, &v) == 1);
    CHECK(v == 0x80000007u);
    CHECK(litconv("0.5", 0, ET_FLOAT, &v) == 1);
    CHECK(v == 0x80000040u);
    CHECK(litconv("2.5", 1, ET_FLOAT, &v) == 1);
    CHECK(v == 0xa00000c2u);
    CHECK(litconv("1.9", 0, ET_LONG, &v) == 1);
    CHECK(v == 1u);
    CHECK(litconv("1.9", 1, ET_LONG, &v) == 1);
    CHECK(v == (uint32_t)-1);
    // -1.5 is of Quick class: rounded down; 0 as a Float stays 0 negated
    CHECK(litconv("1.5", 1, ET_LONG, &v) == 1);
    CHECK(v == (uint32_t)-2);
    CHECK(litconv("0.0", 1, ET_FLOAT, &v) == 1);
    CHECK(v == 0u);
    // beyond the destination: the conversion stays (40000.5 saturates at
    // run time, 1e10 wraps, 200 is no Byte)
    v = 7;
    CHECK(litconv("40000.5", 0, ET_QUICK, &v) == 0);
    CHECK(litconv("10000000000.0", 0, ET_LONG, &v) == 0);
    CHECK(litconv("200", 0, ET_BYTE, &v) == 0);
    CHECK(v == 7u);
}
