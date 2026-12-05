// test_bytepatch - the checked patch of bytes: the patch made where the
// expected bytes are, refused (and the data unchanged) for other bytes, a
// patch outside the data, and a broken hexadecimal text.
#include <cstdlib>
#include <cstring>
#include <snitch/snitch.hpp>
extern "C" {
#include "bytepatch.h"
}

TEST_CASE("hex text to bytes", "[bytepatch]")
{
    uint8_t *p = nullptr;
    size_t n = 0;

    REQUIRE(bytepatch_hex("2039000000Ab", &p, &n) == 0);
    REQUIRE(n == 6);
    CHECK(p[0] == 0x20);
    CHECK(p[1] == 0x39);
    CHECK(p[5] == 0xab);
    free(p);
}

TEST_CASE("broken hex text is refused", "[bytepatch]")
{
    uint8_t *p = nullptr;
    size_t n = 0;

    CHECK(bytepatch_hex("", &p, &n) != 0);
    CHECK(bytepatch_hex("123", &p, &n) != 0);
    CHECK(bytepatch_hex("12 34", &p, &n) != 0);
    CHECK(bytepatch_hex("zz", &p, &n) != 0);
}

TEST_CASE("the patch is made where the expected bytes are", "[bytepatch]")
{
    uint8_t data[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const uint8_t expect[3] = {4, 5, 6}, repl[3] = {0x70, 0, 0x4e};
    char err[100];

    REQUIRE(bytepatch_apply(data, sizeof data, 3, expect, repl, 3, err, sizeof err) == 0);
    CHECK(data[2] == 3);
    CHECK(data[3] == 0x70);
    CHECK(data[4] == 0);
    CHECK(data[5] == 0x4e);
    CHECK(data[6] == 7);
}

TEST_CASE("other bytes at the offset: refused, data unchanged", "[bytepatch]")
{
    uint8_t data[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const uint8_t expect[3] = {4, 5, 7}, repl[3] = {9, 9, 9};
    char err[100];

    REQUIRE(bytepatch_apply(data, sizeof data, 3, expect, repl, 3, err, sizeof err) != 0);
    CHECK(std::strstr(err, "at offset 0x3: expected 040507, found 040506") != nullptr);
    CHECK(data[3] == 4);
    CHECK(data[5] == 6);
}

TEST_CASE("a patch outside the data is refused", "[bytepatch]")
{
    uint8_t data[4] = {1, 2, 3, 4};
    const uint8_t b[2] = {4, 0};
    char err[100];

    CHECK(bytepatch_apply(data, sizeof data, 3, b, b, 2, err, sizeof err) != 0);
    CHECK(std::strstr(err, "lies outside the file") != nullptr);
    CHECK(bytepatch_apply(data, sizeof data, 100, b, b, 2, err, sizeof err) != 0);
    CHECK(bytepatch_apply(data, sizeof data, static_cast<size_t>(-1), b, b, 2, err, sizeof err) != 0);
}
