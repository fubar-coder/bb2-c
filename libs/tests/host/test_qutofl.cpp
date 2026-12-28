// test_qutofl - floatquicklib's qutofl ($D300, libs/acidlibs/floatquicklib.c):
// the direct conversion of a Quick to a Float (FFP) that replaced the
// original's way through mathffp (type-system-rework, review 2 option F;
// the user's condition of 2026-11-30: bit-identical to it).  The sweep over
// all 2^32 Quick values that option F asked for is lifted by D-059 (tests
// cover the code paths, not every combination): quick_set() below chooses
// the inputs from the branches of the two models, so that every branch of
// both is taken (checked with gcov; the list is in its comment).  Two
// models in C, each a step-by-step transcription:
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
// every input of quick_set().  The assembler itself is checked against
// the recorded values by libs_emulator (systest_mathstr) and against the
// ROM's mathffp on the a1200 and the a500 by the model test
// tests/blitz2/expr-tsr-quick-to-float.
//
// The conversion of a 48.16 value to a Float (exprarith_q48_ffp,
// programs/blitz2/src/exprarith.c; compilerlib's q48tof and the fold) takes
// the same rule: every value of quick_set(), sign-extended, gives the bits
// of both models above; a wide value the bits of ref_q48, the original's way
// extended to the 48.16 range (the Float of the whole part from up to 64
// bits, the Float of the fraction, SPAdd), over the edges of every bit
// length and pseudo random values.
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

#include "exprarith.h"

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
uint32_t new_qutofl(uint32_t q, bool plant = false)    // plant: no rounding (the planted error)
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
    if (plant || !(d0 & 0x80))               // tst.b d0 / bpl.s: below the half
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

// xorshift64: the pseudo random values (fixed seeds, the same run each time)
uint64_t next(uint64_t &s)
{
    s ^= s << 13;
    s ^= s >> 7;
    s ^= s << 17;
    return s;
}

// The inputs (D-059): a coarse spread of the normal case and the special
// and edge cases, chosen from the branches of both models:
//  - 0 (beq .done, SPFlt of 0 twice), $80000000 (the neg that stays
//    negative: bmi .round, whole part 32768), +-1, +-1/65536 ($ffff,
//    $ffff0000 stay a lone fraction), the largest magnitudes $7fffffff and
//    $80000001;
//  - for every bit length 1..32 of the magnitude (every exponent; the
//    swap d0 / lsl #8 / bit-by-bit normalisation, the whole part 0 or not,
//    the fraction 0 or not, SPAdd with the exponents 24 or more apart),
//    both signs: the top bit alone, all bits set (the carry into the next
//    exponent), and the combinations of the last bit of the 24-bit
//    mantissa, the rounding bit and a bit below it (exact halves with an
//    even and an odd mantissa, above and below the half), with a fraction
//    bit inside the mantissa or none (the beq of lsl d1,d2: no fraction
//    bit in the mantissa, a shift of 32 or more) and the top fraction bit;
//  - fixed pseudo random values of every length (the normal case).
// Taken by gcov (host, -O0): every branch of new_qutofl and of ref_qutofl
// except three that no Quick can reach, because the models are generic
// mathffp operations: SPFlt of a negative value (the callers pass 16-bit
// magnitudes), SPDiv by anything but 65536.0, and the swap in SPAdd (the
// whole part is never below the fraction), and the fault checks of need().
std::vector<uint32_t> quick_set()
{
    std::vector<uint32_t> v = {0u, 0x80000000u, 0x7fffffffu, 0x80000001u, 1u, 0xffffffffu, 0xffffu, 0xffff0000u,
                               0x10000u, 0xffff0001u, 0x8000u, 0x7fff8000u};
    uint64_t s = 0x2545f4914f6cdd1dull;

    for (int len = 1; len <= 32; len++) {
        uint32_t top = 1u << (len - 1);
        uint32_t all = (uint32_t)(((uint64_t)top << 1) - 1);

        for (unsigned c = 0; c < 32; c++) {
            uint32_t m = top;
            int p = len - 25;                    // the rounding bit

            if (p >= 0) {
                if (c & 1)
                    m |= 1u << p;                // the rounding bit: the midpoint
                if (c & 2 && p >= 1)
                    m |= 1u << (p - 1);          // below it
                if (c & 4 && p + 1 < len - 1)
                    m |= 1u << (p + 1);          // the last bit of the mantissa
                if (c & 8 && p + 1 < 16 && p + 1 < len - 1)
                    m |= 1u << 15;               // a fraction bit in the mantissa
            } else if (c & 1)
                m |= (c >> 1) & (top - 1);       // short values: some bits below the top
            if (c & 16) {
                m = all;                         // all bits: the carry into the next exponent
                if (c & 1 && p > 0)
                    m &= ~((1u << p) - 1);       // the exact half of it
            }
            v.push_back(m);
            v.push_back(0u - m);
        }
        for (int i = 0; i < 24; i++) {
            uint32_t m = top | ((uint32_t)next(s) & (top - 1));

            v.push_back(m);
            v.push_back(0u - m);
        }
    }
    return v;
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

TEST_CASE("the routine now equals the routine before for the chosen Quick values", "[qutofl]")
{
    std::vector<uint32_t> set = quick_set();
    uint64_t diffs = 0;
    uint32_t first = 0;

    CHECK(set.size() > 3000u);
    for (uint32_t q : set)
        if (new_qutofl(q) != ref_qutofl(q) && !diffs++)
            first = q;
    INFO("first differing input ", first, " now ", new_qutofl(first), " before ", ref_qutofl(first));
    CHECK(diffs == 0u);
    // a planted error is seen: the routine without its rounding differs
    // from the model for the exact halves and the carries of the set
    uint64_t planted = 0;

    for (uint32_t q : set)
        planted += new_qutofl(q, true) != ref_qutofl(q);
    CHECK(planted > 100u);
    CHECK(!fault.load());
}

// ------------------------------------------------ a 48.16 value to a Float

namespace {

// the rule of exprarith_q48_ffp written the original's way, extended to the
// 48.16 range: the Float of the whole part (SPFlt of up to 64 bits: cut to
// 32 bits from its top bit, rounded half up), the Float of the fraction
// (SPFlt, SPDiv by 65536.0), SPAdd, the sign bit
uint32_t ref_q48(int64_t v)
{
    uint64_t m = v < 0 ? 0 - (uint64_t)v : (uint64_t)v;
    uint64_t whole = m >> 16;
    uint32_t frac = spdiv(spflt((int32_t)(m & 0xffff)), 0x80000051u);
    uint32_t r = spadd(whole ? ffp_pack(whole, 0, 0) : 0, frac);

    return v < 0 && r ? r | 0x80 : r;
}

}  // namespace

TEST_CASE("a 48.16 value in the Quick range converts as qutofl", "[qutofl][q48]")
{
    std::vector<uint32_t> set = quick_set();
    uint64_t diffs = 0;
    uint32_t first = 0;

    for (uint32_t q : set) {
        uint32_t r = exprarith_q48_ffp((int32_t)q);    // sign-extended

        if ((r != new_qutofl(q) || r != ref_qutofl(q)) && !diffs++)
            first = q;
    }
    INFO("first differing Quick ", first, " model ", exprarith_q48_ffp((int32_t)first), " qutofl ",
         new_qutofl(first));
    CHECK(diffs == 0u);
    CHECK(!fault.load());
}

TEST_CASE("a 48.16 value beyond the Quick range converts by the same rule", "[qutofl][q48]")
{
    std::vector<int64_t> vals = {INT64_MIN, INT64_MAX, INT64_MIN + 1, 0, 1, -1};
    unsigned nthreads = std::max(1u, std::thread::hardware_concurrency());
    std::atomic<uint64_t> diffs{0}, wide{0};
    std::atomic<int64_t> first{0};
    std::vector<std::thread> threads;
    uint64_t edgebad = 0;
    int64_t firstedge = 0;

    // the edges: for every bit length of the magnitude, the top bit with the
    // last mantissa bit, the rounding bit, a bit below it and a fraction
    // bit inside the mantissa in every combination, and the largest value
    // of that length (the carry into the next exponent)
    for (int len = 1; len <= 64; len++) {
        uint64_t top = (uint64_t)1 << (len - 1);

        for (unsigned c = 0; c < 32; c++) {
            uint64_t m = top;
            int p = len - 25;                    // the rounding bit

            if (p >= 0) {
                if (c & 1)
                    m |= (uint64_t)1 << p;       // the rounding bit: the midpoint
                if (c & 2 && p >= 1)
                    m |= (uint64_t)1 << (p - 1); // below it
                if (c & 4 && p + 1 < len - 1)
                    m |= (uint64_t)1 << (p + 1); // the last bit of the mantissa
                if (c & 8 && p + 1 < 16 && p + 1 < len - 1)
                    m |= (uint64_t)1 << 15;      // the top fraction bit (in the mantissa)
            }
            if (c & 16)
                m = (top << 1) - 1;              // all bits of the length
            if (len == 64 && m != top)
                continue;                        // only -2^47 has 64 bits
            vals.push_back((int64_t)m);
            vals.push_back((int64_t)(0 - m));
        }
    }
    for (int64_t v : vals)
        if (exprarith_q48_ffp(v) != ref_q48(v) && !edgebad++)
            firstedge = v;
    INFO("first differing edge ", firstedge, " model ", exprarith_q48_ffp(firstedge), " reference ",
         ref_q48(firstedge));
    CHECK(edgebad == 0u);
    CHECK(vals.size() > 3000u);
    // the midpoints around 2^24 of the whole part and the band of
    // 8388608 with a fraction: 8388608.75 is cut to 8388608.0
    CHECK(exprarith_q48_ffp((int64_t)0x800000c000ll) == 0x80000058u);
    CHECK(exprarith_q48_ffp(-(int64_t)0x800000c000ll) == 0x800000d8u);
    CHECK(exprarith_q48_ffp((int64_t)0x1000001ll << 16) == 0x80000159u);    // 2^24 + 1: the midpoint, up
    CHECK(exprarith_q48_ffp((int64_t)0x1000003ll << 16) == 0x80000259u);    // 2^24 + 3: up
    CHECK(exprarith_q48_ffp(INT64_MIN) == 0x800000f0u);                       // -2^47
    CHECK(exprarith_q48_ffp(INT64_MAX) == 0x80000070u);                       // 2^47 - 2^-16: up to 2^47

    for (unsigned t = 0; t < nthreads; t++)
        threads.emplace_back([t, &diffs, &first, &wide] {
            uint64_t s = 0x2545f4914f6cdd1dull * (t + 1), bad = 0, w = 0;

            for (unsigned i = 0; i < 100000; i++) {
                uint64_t r = next(s);
                int64_t v = (int64_t)(r >> (next(s) & 63));    // every length

                if (r & 1)
                    v = (int64_t)(0 - (uint64_t)v);
                if (v < INT32_MIN || v > INT32_MAX)
                    w++;
                if (exprarith_q48_ffp(v) != ref_q48(v) && !bad++)
                    first = v;
            }
            diffs += bad;
            wide += w;
        });
    for (auto &th : threads)
        th.join();
    INFO("first differing value ", first.load(), " model ", exprarith_q48_ffp(first.load()), " reference ",
         ref_q48(first.load()));
    CHECK(diffs.load() == 0u);
    CHECK(wide.load() > 20000u);
    CHECK(!fault.load());
}
