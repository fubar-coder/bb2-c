// test_ffpref - the mathffp reference data (lib/ffpref): the generator's
// text read (repetitions kept once), the binary file written and read back
// equal, and each broken input with its reason: a broken line, a line out
// of order, a repetition with other results, a wrong count, a truncated
// or foreign binary file.
#include <cstdlib>
#include <cstring>
#include <string>
#include <snitch/snitch.hpp>
extern "C" {
#include "ffpref.h"
}

static char err[300];

static int parse(ffpref *r, const std::string &text)
{
    err[0] = 0;
    return ffpref_parse(text.data(), text.size(), r, err, sizeof err);
}

static const std::string head = "ver 40.1\ncount 3\n";
static const std::string uns =
    "U 00000000 neg 00000000/4 abs 00000000/4 tst 0/4 fix 0/4 floor 00000000/4 ceil 00000000/4\n"
    "U 800000c1 neg 80000041/0 abs 80000041/0 tst -1/8 fix -1/9 floor 800000c1/8 ceil 800000c1/8\n"
    "U 800000c1 neg 80000041/0 abs 80000041/0 tst -1/8 fix -1/9 floor 800000c1/8 ceil 800000c1/8\n";
static const std::string bins =
    "B 00000000 800000c1 add 800000c1/8 sub 800000c1/8 mul 00000000/4 div 00000000/0 cmp 1/8\n"
    "B 800000c1 800000c1 add 800000c2/8 sub 00000000/4 mul 80000041/0 div 80000041/0 cmp 0/4\n"
    "B 800000c1 800000c1 add 800000c2/8 sub 00000000/4 mul 80000041/0 div 80000041/0 cmp 0/4\n";
static const std::string flts = "F -27000000 cdfe60d9/8\nF 1 80000041/0\nF 2147483647 80000060/0\n";

TEST_CASE("the text read, the binary file written and read back", "[ffpref]")
{
    ffpref r, back;
    size_t len = 0;

    REQUIRE(parse(&r, head + uns + bins + flts) == 0);
    CHECK(r.version == 40);
    CHECK(r.revision == 1);
    REQUIRE(r.nun == 2);        // the repeated operand once
    REQUIRE(r.nbin == 2);       // the repeated pair once
    REQUIRE(r.nflt == 3);
    CHECK(r.un[1].a == 0x800000c1u);
    CHECK(r.un[1].fix == -1);
    CHECK(r.un[1].cc_fix == 9u);
    CHECK(r.un[1].tst == -1);
    CHECK(r.bin[0].has_div == 0);
    CHECK(r.bin[0].cmp == 1);
    CHECK(r.bin[1].has_div == 1);
    CHECK(r.bin[1].add == 0x800000c2u);
    CHECK(r.flt[0].i == -27000000);
    CHECK(r.flt[0].r == 0xcdfe60d9u);
    CHECK(r.flt[0].cc == 8u);
    unsigned char *bin = ffpref_write(&r, &len);
    REQUIRE(bin != nullptr);
    CHECK(len == 28 + 2 * (4 + 26) + 2 * 24 + 3 * 9);
    CHECK(std::memcmp(bin, "FFPROM01", 8) == 0);
    REQUIRE(ffpref_read(bin, len, &back, err, sizeof err) == 0);
    REQUIRE(back.nun == r.nun);
    REQUIRE(back.nbin == r.nbin);
    REQUIRE(back.nflt == r.nflt);
    CHECK(back.version == 40);
    CHECK(std::memcmp(back.un, r.un, r.nun * sizeof *r.un) == 0);
    CHECK(std::memcmp(back.bin, r.bin, r.nbin * sizeof *r.bin) == 0);
    CHECK(std::memcmp(back.flt, r.flt, r.nflt * sizeof *r.flt) == 0);

    // truncated, and another file
    ffpref bad;
    CHECK(ffpref_read(bin, len - 1, &bad, err, sizeof err) == -1);
    CHECK(std::string(err).find("the header says") != std::string::npos);
    bin[0] = 'X';
    CHECK(ffpref_read(bin, len, &bad, err, sizeof err) == -1);
    CHECK(std::string(err).find("not a reference file") != std::string::npos);
    std::free(bin);
    ffpref_free(&r);
    ffpref_free(&back);
}

TEST_CASE("broken text: the reason and the line", "[ffpref]")
{
    ffpref r;
    struct {
        std::string text, want;
    } cases[] = {
        // a broken line: a result that is no hex number
        { head + "U 00000000 neg 00000000/4 abs zz000000/4 tst 0/4 fix 0/4 floor 00000000/4 ceil 00000000/4\n"
              + bins + flts,
          "line 3: not a U line" },
        // a missing condition code
        { head + uns + "B 00000000 800000c1 add 800000c1 sub 800000c1/8 mul 00000000/4 div 00000000/0 cmp 1/8\n"
              + flts,
          "line 6: not a B line" },
        // two spaces
        { head + uns + bins + "F  1 80000041/0\n", "line 9: not fields separated by single spaces" },
        // a record out of order
        { head + bins + uns + flts, "line 3: 0 U lines, count says 3" },
        { head + uns + flts + bins, "line 6: not an F line" },
        // a repetition with other results
        { head + uns + bins
              + "B 800000c1 800000c1 add 800000c3/8 sub 00000000/4 mul 80000041/0 div 80000041/0 cmp 0/4\n"
              + flts,
          "line 9: pair 800000c1 800000c1 again with other results" },
        // the count
        { "ver 40.1\ncount 2\n" + uns + bins + flts, "line 6: 3 U lines, count says 2" },
        // a division with an operand 0 that names a result
        { head + uns + "B 00000000 800000c1 add 800000c1/8 sub 800000c1/8 mul 00000000/4 div 80000041/0 cmp 1/8\n",
          "line 6: div of an operand 0" },
        // an unknown record, no newline at the end, no F lines
        { head + uns + "X 1\n", "line 6: unknown record \"X\"" },
        { head + uns + bins + "F 1 80000041/0", "line 9: the last line has no newline" },
        { head + uns + bins, "line 8: the text ends before its F lines" },
    };
    for (const auto &c : cases) {
        INFO(c.want);
        CHECK(parse(&r, c.text) == -1);
        CHECK(std::string(err).find(c.want) != std::string::npos);
    }
}

TEST_CASE("the comparison with the reference names the first difference", "[ffpref]")
{
    ffpref want, got;
    char msg[300];

    REQUIRE(parse(&want, head + uns + bins + flts) == 0);
    REQUIRE(parse(&got, head + uns + bins + flts) == 0);
    CHECK(ffpref_diff(&got, &want, msg, sizeof msg) == 0);

    // one result changed, one condition code changed, another operand, a record less, another version
    got.un[1].abs ^= 0x100;
    CHECK(ffpref_diff(&got, &want, msg, sizeof msg) == 1);
    CHECK(std::string(msg) == "U 800000c1 abs: result 80000141/0, reference 80000041/0");
    got.un[1].abs = want.un[1].abs;
    got.bin[1].cc_mul = 4;
    CHECK(ffpref_diff(&got, &want, msg, sizeof msg) == 1);
    CHECK(std::string(msg) == "B 800000c1 800000c1 mul: result 80000041/4, reference 80000041/0");
    got.bin[1].cc_mul = want.bin[1].cc_mul;
    got.flt[2].i = 5;
    CHECK(ffpref_diff(&got, &want, msg, sizeof msg) == 1);
    CHECK(std::string(msg) == "F record 3: operand 5, reference 2147483647");
    got.flt[2].i = want.flt[2].i;
    got.nflt--;
    CHECK(ffpref_diff(&got, &want, msg, sizeof msg) == 1);
    CHECK(std::string(msg).find("2 SPFlt values; reference 2, 2, 3") != std::string::npos);
    got.nflt++;
    got.revision = 2;
    CHECK(ffpref_diff(&got, &want, msg, sizeof msg) == 1);
    CHECK(std::string(msg) == "version 40.2, reference 40.1");
    ffpref_free(&want);
    ffpref_free(&got);
}
