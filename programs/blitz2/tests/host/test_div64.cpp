// test_div64 - blitz2's 64-bit division (programs/blitz2/src/div64.c): its
// core and the four libgcc routines it defines in place of libgcc's, against
// the native arithmetic of the host: the edge values with each other
// (0, +-1, the 32-bit and 64-bit limits and their neighbours), operands of
// every bit length, and random ones; INT64_MIN / -1 (undefined in C, the
// routine wraps) and a divisor 0 (in and beyond 32 bits) on their own; the 32-bit
// case with every divisor of 16 bits (two divu.w on the 68000, their C form
// here) and divisors beyond it (one division, the remainder multiplied).
#include <cstdint>
#include <random>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "div64.h"
}

namespace {

// the edge values, as unsigned bit patterns
std::vector<uint64_t> edges()
{
    std::vector<uint64_t> v;
    const uint64_t base[] = { 0, 1, 2, 3, 7, 10, 0x7fff, 0x8000, 0xffff, 0x10000, 0x7fffffffu, 0x80000000u,
                              0xffffffffu, 0x100000000ull, 0x100000001ull, 0x7fffffffffffffffull,
                              0x8000000000000000ull, 0x123456789abcdef0ull };

    for (uint64_t b : base)
        for (uint64_t x : { b, b - 1, b + 1, -b, -b - 1, -b + 1 })
            v.push_back(x);
    return v;
}

// one pair: the unsigned and signed routines and the core against native
bool check(uint64_t a, uint64_t b)
{
    int64_t sa = (int64_t)a, sb = (int64_t)b;
    uint64_t r = 0;

    if (!b)
        return true;
    if (div64_udivmod(a, b, &r) != a / b || r != a % b)
        return false;
    if (div64_udivmod(a, b, nullptr) != a / b)
        return false;
    if (__udivdi3(a, b) != a / b || __umoddi3(a, b) != a % b)
        return false;
    if (sa == INT64_MIN && sb == -1)
        return __divdi3(sa, sb) == INT64_MIN && __moddi3(sa, sb) == 0;
    return __divdi3(sa, sb) == sa / sb && __moddi3(sa, sb) == sa % sb;
}

}  // namespace

TEST_CASE("div64: the edge values with each other", "[div64]")
{
    std::vector<uint64_t> v = edges();
    int bad = 0;

    for (uint64_t a : v)
        for (uint64_t b : v)
            if (!check(a, b) && ++bad < 10) {
                CAPTURE(a, b);
                FAIL_CHECK("edge pair differs");
            }
    CHECK(bad == 0);
}

TEST_CASE("div64: operands of every bit length and random ones", "[div64]")
{
    std::mt19937_64 rng(1234);
    int bad = 0;

    for (int la = 0; la <= 64; la++)
        for (int lb = 1; lb <= 64; lb++)
            for (int k = 0; k < 400; k++) {
                uint64_t a = la == 64 ? rng() : rng() & ((1ull << la) - 1);
                uint64_t b = lb == 64 ? rng() : rng() & ((1ull << lb) - 1);

                if (la)
                    a |= 1ull << (la - 1);
                b |= 1ull << (lb - 1);
                if (!check(a, b) && ++bad < 10) {
                    CAPTURE(a, b);
                    FAIL_CHECK("pair differs");
                }
            }
    for (int k = 0; k < 1000000; k++)
        if (!check(rng(), rng()) && ++bad < 10)
            FAIL_CHECK("random pair differs");
    CHECK(bad == 0);
}

TEST_CASE("div64: the 32-bit case, every 16-bit divisor and divisors beyond", "[div64]")
{
    std::mt19937_64 rng(5678);
    const uint32_t as[] = { 0, 1, 0xffff, 0x10000, 0x12345678u, 0x7fffffffu, 0x80000000u, 0xfffffffeu, 0xffffffffu };
    int bad = 0;

    for (uint32_t b = 1; b <= 0xffff; b++)
        for (uint32_t a : as)
            if (!check(a, b) && ++bad < 10) {
                CAPTURE(a, b);
                FAIL_CHECK("16-bit divisor differs");
            }
    for (int k = 0; k < 200000; k++) {
        uint32_t a = (uint32_t)rng(), b = (uint32_t)rng() | 0x10000;

        if (!check(a, b) && ++bad < 10) {
            CAPTURE(a, b);
            FAIL_CHECK("divisor beyond 16 bits differs");
        }
        if (!check(a, b >> (k & 15)) && ++bad < 10) {
            CAPTURE(a, b >> (k & 15));
            FAIL_CHECK("divisor differs");
        }
    }
    CHECK(bad == 0);
}

TEST_CASE("div64: INT64_MIN / -1 and a divisor 0", "[div64]")
{
    uint64_t r = 0;

    CHECK(__divdi3(INT64_MIN, -1) == INT64_MIN);
    CHECK(__moddi3(INT64_MIN, -1) == 0);
    CHECK(__divdi3(INT64_MIN, 1) == INT64_MIN);
    CHECK(__divdi3(INT64_MIN, INT64_MIN) == 1);
    CHECK(__moddi3(INT64_MIN, INT64_MAX) == -1);
    CHECK(__divdi3(-7, 2) == -3);
    CHECK(__moddi3(-7, 2) == -1);
    CHECK(__moddi3(7, -2) == 1);
    CHECK(div64_udivmod(0x100000000ull, 0, &r) == UINT64_MAX);
    CHECK(r == 0x100000000ull);
    CHECK(div64_udivmod(5, 0, &r) == UINT64_MAX);
    CHECK(r == 5);
}
