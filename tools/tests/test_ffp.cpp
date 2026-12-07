// test_ffp - the C FFP (lib/ffp) against the Kickstart ROM's mathffp.library:
// every result and its condition codes of the reference data
// tests/data/ffp-rom-reference.bin (FFP_REFERENCE; tools/ffpref) bit for
// bit, and the comparison itself with a reference record changed on
// purpose (it must find the difference).
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "ffp.h"

#include "ffpref.h"
}

static ffp_t F(uint32_t bits) { return ffp_t{bits}; }

static std::vector<unsigned char> read_all(const char *path)
{
    std::vector<unsigned char> v;
    FILE *f = std::fopen(path, "rb");
    unsigned char buf[65536];
    size_t n;

    if (!f)
        return v;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
        v.insert(v.end(), buf, buf + n);
    std::fclose(f);
    return v;
}

// the differences of the C FFP from the records of r, counted per function;
// the first few printed
struct diffs {
    long n[12] = {};
    long total = 0;
    int shown = 0;
};

static const char *const fname[12] = { "SPNeg", "SPAbs", "SPTst", "SPFix", "SPFloor", "SPCeil",
                                       "SPAdd", "SPSub", "SPMul", "SPDiv", "SPCmp", "SPFlt" };

static void check1(diffs &d, int k, uint32_t a, uint32_t b, uint32_t want, unsigned wcc, uint32_t got, unsigned gcc)
{
    if (want == got && wcc == gcc)
        return;
    d.n[k]++;
    d.total++;
    if (d.shown++ < 10)
        std::printf("%s(%08x, %08x): ROM %08x cc %x, C %08x cc %x\n", fname[k], (unsigned)a, (unsigned)b,
                    (unsigned)want, wcc, (unsigned)got, gcc);
}

static diffs compare(const ffpref &r)
{
    diffs d;
    unsigned cc;

    for (size_t i = 0; i < r.nun; i++) {
        const ffpref_un &u = r.un[i];
        uint32_t g;

        g = ffp_neg(F(u.a), &cc).bits;
        check1(d, 0, u.a, 0, u.neg, u.cc_neg, g, cc);
        g = ffp_abs(F(u.a), &cc).bits;
        check1(d, 1, u.a, 0, u.abs, u.cc_abs, g, cc);
        g = (uint32_t)ffp_tst(F(u.a), &cc);
        check1(d, 2, u.a, 0, (uint32_t)u.tst, u.cc_tst, g, cc);
        g = (uint32_t)ffp_fix(F(u.a), &cc);
        check1(d, 3, u.a, 0, (uint32_t)u.fix, u.cc_fix, g, cc);
        g = ffp_floor(F(u.a), &cc).bits;
        check1(d, 4, u.a, 0, u.floor, u.cc_floor, g, cc);
        g = ffp_ceil(F(u.a), &cc).bits;
        check1(d, 5, u.a, 0, u.ceil, u.cc_ceil, g, cc);
    }
    for (size_t i = 0; i < r.nbin; i++) {
        const ffpref_bin &x = r.bin[i];
        uint32_t g;

        g = ffp_add(F(x.a), F(x.b), &cc).bits;
        check1(d, 6, x.a, x.b, x.add, x.cc_add, g, cc);
        g = ffp_sub(F(x.b), F(x.a), &cc).bits;         // SPSub(d1 = A, d0 = B): B-A
        check1(d, 7, x.a, x.b, x.sub, x.cc_sub, g, cc);
        g = ffp_mul(F(x.a), F(x.b), &cc).bits;
        check1(d, 8, x.a, x.b, x.mul, x.cc_mul, g, cc);
        if (x.has_div) {
            g = ffp_div(F(x.a), F(x.b), &cc).bits;     // SPDiv(d1 = B, d0 = A): A/B
            check1(d, 9, x.a, x.b, x.div, x.cc_div, g, cc);
        }
        g = (uint32_t)ffp_cmp(F(x.a), F(x.b), &cc);
        check1(d, 10, x.a, x.b, (uint32_t)x.cmp, x.cc_cmp, g, cc);
    }
    for (size_t i = 0; i < r.nflt; i++) {
        uint32_t g = ffp_flt(r.flt[i].i, &cc).bits;
        check1(d, 11, (uint32_t)r.flt[i].i, 0, r.flt[i].r, r.flt[i].cc, g, cc);
    }
    return d;
}

TEST_CASE("every result and condition code of the ROM's mathffp", "[ffp]")
{
    std::vector<unsigned char> buf = read_all(FFP_REFERENCE);
    ffpref r;
    char err[300];

    REQUIRE(!buf.empty());
    REQUIRE(ffpref_read(buf.data(), buf.size(), &r, err, sizeof err) == 0);
    CHECK(r.version == 40);
    CHECK(r.revision == 1);
    CHECK(r.nun == 366);
    CHECK(r.nbin == 39400);
    CHECK(r.nflt == 901);
    diffs d = compare(r);
    for (int k = 0; k < 12; k++) {
        INFO(fname[k]);
        CHECK(d.n[k] == 0);
    }

    // the comparison finds a changed result and a changed condition code
    r.bin[123].mul ^= 0x100;
    r.un[7].cc_fix ^= FFP_C;
    r.flt[5].cc ^= FFP_N;
    d = compare(r);
    CHECK(d.total == 3);
    CHECK(d.n[8] == 1);
    CHECK(d.n[3] == 1);
    CHECK(d.n[11] == 1);
    ffpref_free(&r);
}

TEST_CASE("values outside the reference data", "[ffp]")
{
    unsigned cc;

    // a division by 0 (the ROM traps): the overflow with the quotient's sign
    CHECK(ffp_div(F(0x80000041u), F(0), &cc).bits == 0xffffff7fu);
    CHECK(cc == FFP_V);
    CHECK(ffp_div(F(0x800000c1u), F(0), &cc).bits == 0xffffffffu);
    CHECK(cc == (FFP_N | FFP_V));
    // 0.1 * 3 * 10 (side finding 1 of the change: $C0000142 in the emulator)
    CHECK(ffp_mul(ffp_mul(F(0xcccccd3du), ffp_flt(3, nullptr), nullptr), ffp_flt(10, nullptr), nullptr).bits
          == 0xc0000142u);
    // floor and ceil across a power of 2
    CHECK(ffp_floor(F(0xffffffc2u), &cc).bits == 0x800000c3u);    // floor(-3.99999) = -4
    CHECK(ffp_ceil(F(0xffffff42u), &cc).bits == 0x80000043u);     // ceil(3.99999) = 4
}
