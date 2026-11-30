// test_qutofl - floatquicklib's qutofl ($D300, libs/acidlibs/floatquicklib.c):
// the direct conversion of a Quick to a Float (FFP) that replaced the
// original's way through mathffp (type-system-rework, review 2 option F;
// the user's condition of 2026-11-30: bit-identical for all 2^32 Quick
// values).  Two models in C, each a step-by-step transcription:
//
//   ref_qutofl  the routine before (the original's code with the sign
//               fixes #146/#147): the magnitude, SPFlt of its fraction,
//               SPDiv by 65536.0, SPFlt of its whole part, SPAdd, the sign
//               bit; mathffp's operations as the ROM computes them (the
//               exact result, cut to 32 bits, rounded half up to the
//               24-bit mantissa; SPAdd gives the larger operand where the
//               exponents differ by 24 or more, so an exact half that is
//               the fraction alone is cut: $01000001 is 256.0)
//   new_qutofl  the assembler of the routine now (normalise the 32 bits,
//               round half up unless no fraction bit is in the
//               mantissa), register by register
//
// The checks: ref_qutofl gives the values the original's qutofl gave on
// the Amiga (every quicktofloat case of libs/tests/expected/
// systest_mathstr.txt: recorded from the original library with the ROM's
// mathffp, among them exact halves with an even and an odd mantissa and
// the carry into the next exponent), and new_qutofl equals ref_qutofl for
// every one of the 2^32 inputs.  The assembler itself is checked against
// the recorded values by libs_emulator (systest_mathstr) and against the
// ROM's mathffp on the a1200 and the a500 by the model test
// tests/blitz2/expr-tsr-quick-to-float.
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include <snitch/snitch.hpp>

namespace {

// a model met an input it does not cover (any thread)
std::atomic<bool> fault{false};

void need(bool ok)
{
    if (!ok)
        fault = true;
}

// ------------------------------------------------ mathffp (Motorola FFP)

// FFP: mantissa in bits 31-8 (bit 31 set unless the value is 0), the sign
// bit 7, the exponent in bits 6-0 (excess 64); the value is
// mantissa/2^24 * 2^(exponent-64), 0 is all bits 0.

// the positive value m * 2^e (m > 0, up to 64 bits), the sign s (0 or
// $80): cut to 32 bits from its top bit, rounded half up to 24 bits
uint32_t ffp_pack(uint64_t m, int e, uint32_t s)
{
    uint32_t m32;
    int x;
    int z = __builtin_clzll(m);              // normalised: bit 63 set

    m <<= z;
    e -= z;
    m32 = (uint32_t)(m >> 32);              // the value is m32 * 2^(e+32)
    e += 64;                                 // m32/2^32 * 2^e
    if ((uint64_t)m32 + 0x80 > 0xffffffffull) {
        m32 = 0x80000000u;
        e++;
    } else
        m32 += 0x80;
    x = e + 64;
    need(x > 0 && x < 128);                  // no input of qutofl leaves the range
    return (m32 & 0xffffff00u) | s | (uint32_t)x;
}

void ffp_unpack(uint32_t f, uint64_t *m, int *e)
{
    *m = f >> 8;                             // the 24-bit mantissa
    *e = (int)(f & 0x7f) - 64 - 24;          // f = m * 2^e
}

uint32_t spflt(int32_t v)                    // SPFlt
{
    if (!v)
        return 0;
    return ffp_pack(v < 0 ? (uint64_t)(-(int64_t)v) : (uint64_t)v, 0, v < 0 ? 0x80 : 0);
}

uint32_t spdiv(uint32_t a, uint32_t b)       // SPDiv of positive values
{
    uint64_t ma, mb;
    int ea, eb;

    if (!(a & 0xffffff00u))
        return 0;
    ffp_unpack(a, &ma, &ea);
    ffp_unpack(b, &mb, &eb);
    if (mb == 0x800000)                      // a power of 2 (65536.0): exact
        return ffp_pack(ma, ea - eb - 23, 0);
    need((ma << 40) % mb == 0);              // only exact quotients here
    return ffp_pack((ma << 40) / mb, ea - 40 - eb, 0);
}

// SPAdd of positive values: the larger where the exponents differ by 24 or
// more (the ROM's, measured by tests/blitz2/expr-tsr-quick-to-float)
uint32_t spadd(uint32_t a, uint32_t b)
{
    uint64_t ma, mb;
    int ea, eb, d;

    if (!(a & 0xffffff00u))
        return b & 0xffffff00u ? b : 0;
    if (!(b & 0xffffff00u))
        return a;
    ffp_unpack(a, &ma, &ea);
    ffp_unpack(b, &mb, &eb);
    if (ea < eb) {
        std::swap(a, b);
        std::swap(ma, mb);
        std::swap(ea, eb);
    }
    d = ea - eb;
    if (d >= 24)                             // the smaller is below the mantissa:
        return a;                            // the larger (no rounding by it)
    return ffp_pack((ma << d) + mb, eb, 0);
}

// ------------------------------------------------ the two routines

// the routine before: tst.l d0 / bpl 'doit2 / neg.l d0 / bsr 'doit2 /
// bset #7,d0; 'doit2: SPFlt of the low word, SPDiv by 65536.0, SPFlt of
// the high word (unsigned: 32768 for $80000000), SPAdd
uint32_t ref_magnitude(uint32_t m)
{
    uint32_t frac = spdiv(spflt((int32_t)(m & 0xffff)), 0x80000051u);    // 65536.0
    uint32_t whole = spflt((int32_t)(m >> 16));

    return spadd(whole, frac);
}

uint32_t ref_qutofl(uint32_t q)
{
    if (!(q & 0x80000000u))
        return ref_magnitude(q);
    return ref_magnitude(0u - q) | 0x80;
}

// the routine now, instruction by instruction (d0, d1; X/C of add.l)
uint32_t new_qutofl(uint32_t q)
{
    uint32_t d0 = q, d1;
    uint64_t sum;

    if (!d0)                                 // tst.l d0 / beq.s .done
        return 0;
    if (d0 & 0x80000000u) {                  // bmi.s .neg
        d1 = 0xd0;                           // move.w #$d0,d1
        d0 = 0u - d0;                        // neg.l d0
        if (d0 & 0x80000000u)                // bmi.s .round
            goto round;
    } else
        d1 = 0x50;                           // moveq #$50,d1
    if (d0 <= 0xffff) {                      // cmp.l #$ffff,d0 / bhi.s
        d0 = d0 << 16 | d0 >> 16;            // swap d0
        d1 -= 16;                            // sub.w #16,d1
    }
    if (d0 <= 0xffffff) {                    // cmp.l #$ffffff,d0 / bhi.s
        d0 <<= 8;                            // lsl.l #8,d0
        d1 -= 8;                             // subq.w #8,d1
    }
    while (!(d0 & 0x80000000u)) {            // tst.l d0 / bmi.s; the loop
        d1 -= 1;                             // subq.w #1,d1
        d0 <<= 1;                            // add.l d0,d0 / bpl.s
    }
round:
    if (!(d0 & 0x80))                        // tst.b d0 / bpl.s: below the half
        goto done;
    {
        uint32_t c = (d1 & 0x7f) - 0x38;     // and.w #$7f,d1 / sub.w #$38,d1: k+8
        uint32_t d2 = d0 >> 8;               // move.l d0,d2 / lsr.l #8,d2

        d2 = c >= 32 ? 0 : d2 << c;          // lsl.l d1,d2
        if (!d2)                             // beq.s: no fraction bit in the mantissa
            goto done;
    }
    sum = (uint64_t)d0 + 0x80;               // add.l #$80,d0
    d0 = (uint32_t)sum;
    if (sum >> 32) {                         // bcc.s
        d0 = 0x80000000u | d0 >> 1;          // roxr.l #1,d0 (X = 1)
        d1 += 1;                             // addq.w #1,d1
    }
done:
    return (d0 & 0xffffff00u) | (d1 & 0xff); // move.b d1,d0
}

}  // namespace

TEST_CASE("the model of the routine before gives the original's recorded values", "[qutofl]")
{
    FILE *f = std::fopen(QUTOFL_EXPECTED, "r");
    char line[512];
    unsigned n = 0, halves = 0, carries = 0;

    REQUIRE(f != nullptr);
    while (std::fgets(line, sizeof line, f)) {
        unsigned q, r;
        const char *tab;
        uint32_t m;

        if (std::strncmp(line, "quicktofloat|d0|$", 17) != 0)
            continue;
        if (std::strstr(line, "[orig]") != nullptr)     // the original's #146
            continue;
        tab = std::strchr(line, '\t');
        REQUIRE(tab != nullptr);
        REQUIRE(std::sscanf(line + 17, "%x", &q) == 1);
        REQUIRE(std::sscanf(tab + 1, "$%x", &r) == 1);
        INFO("q = ", q);
        CHECK(ref_qutofl(q) == r);
        CHECK(new_qutofl(q) == r);
        n++;
        m = q & 0x80000000u ? 0u - q : q;
        while (m && !(m & 0x80000000u))
            m <<= 1;
        if ((m & 0xff) == 0x80)
            halves++;
        if (m >= 0xffffff80u)
            carries++;
    }
    std::fclose(f);
    CHECK(n >= 2000);                        // the vectors of test_floatquick
    CHECK(halves >= 40);                     // exact halves: rounded up
    CHECK(carries >= 1);                     // rounded up into the next exponent
    CHECK(!fault.load());
}

TEST_CASE("the routine now equals the routine before for every Quick", "[qutofl]")
{
    unsigned nthreads = std::max(1u, std::thread::hardware_concurrency());
    std::atomic<uint64_t> diffs{0};
    std::atomic<uint32_t> first{0};
    std::vector<std::thread> threads;

    for (unsigned t = 0; t < nthreads; t++)
        threads.emplace_back([t, nthreads, &diffs, &first] {
            uint64_t lo = (0x100000000ull * t) / nthreads, hi = (0x100000000ull * (t + 1)) / nthreads;
            uint64_t bad = 0;

            for (uint64_t v = lo; v < hi; v++) {
                uint32_t q = (uint32_t)v;

                if (new_qutofl(q) != ref_qutofl(q) && !bad++)
                    first = q;
            }
            diffs += bad;
        });
    for (auto &th : threads)
        th.join();
    INFO("first differing input ", first.load(), " now ", new_qutofl(first.load()), " before ", ref_qutofl(first.load()));
    CHECK(diffs.load() == 0u);
    CHECK(!fault.load());
}
