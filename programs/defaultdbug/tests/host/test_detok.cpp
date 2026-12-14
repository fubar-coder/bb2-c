// test_detok - detokenising a line in the defaultdbug core (dbg_detoke,
// dbg_tokname, dbg_recoff): tokens by the editor's list, an unknown token
// as "?????", the literal pair $90 cc as cc, the umlaut codes 26-31, the
// bound of the buffer, the column of a statement's offset, and which
// records name a statement of an included file.
#include <snitch/snitch.hpp>
#include "fixture.hpp"

namespace {

std::string detoke(const tokens &t, const std::string &src, size_t cap = 512, int stop = -1,
                   int *col = nullptr)
{
    std::vector<char> buf(cap ? cap : 1);
    size_t n = dbg_detoke(t.head, reinterpret_cast<const uint8_t *>(src.c_str()), buf.data(), cap,
                          stop, col);
    return std::string(buf.data(), n);
}

} // namespace

TEST_CASE("tokens by name, unknown ones as ?????", "[detok]")
{
    tokens t;
    t.add(0x0101, "Print");
    t.add(0x0222, "Gosub");
    CHECK(detoke(t, tok(0x0101) + " a") == "Print a");
    CHECK(detoke(t, tok(0x0222) + " sb:" + tok(0x0101)) == "Gosub sb:Print");
    CHECK(detoke(t, "x=" + tok(0x0333)) == "x=?????");
}

TEST_CASE("the literal pair $90 cc is cc, not a token", "[detok]")
{
    tokens t;
    t.add(0x1001, "Lit");                 // $90 $01: a token of library 32's range
    std::string lit = "a\x90\xe9" "b";
    CHECK(detoke(t, lit) == "a\xe9" "b");
    CHECK(detoke(t, std::string("\x90\x01")) == "Lit");   // lo <= $80: a token
}

TEST_CASE("the umlaut codes 26 to 31", "[detok]")
{
    tokens t;
    std::string s = "\x1a\x1b\x1c\x1d\x1e\x1f";
    CHECK(detoke(t, s) == "\xe4\xf6\xfc\xc4\xd6\xdc");
}

TEST_CASE("the buffer bound", "[detok]")
{
    tokens t;
    t.add(0x0101, "Print");
    CHECK(detoke(t, tok(0x0101) + tok(0x0101), 8) == "PrintPr");
    CHECK(detoke(t, "abc", 1).empty());
    CHECK(detoke(t, "abc", 0).empty());
    std::string half = "a\x81";           // a token byte at the end: not read beyond
    CHECK(detoke(t, half) == "a");
}

TEST_CASE("the column of an offset", "[detok]")
{
    tokens t;
    t.add(0x0101, "Print");
    int col = 0;
    // "a=1:Print b": the second statement at byte 4, column 4
    std::string s = "a=1:" + tok(0x0101) + " b";
    detoke(t, s, 512, 4, &col);
    CHECK(col == 4);
    // after the token: byte 6, column 9
    detoke(t, s, 512, 6, &col);
    CHECK(col == 9);
    // the end of the line
    detoke(t, s, 512, static_cast<int>(s.size()), &col);
    CHECK(col == 11);
    detoke(t, s, 512, 40, &col);
    CHECK(col == -1);
}

TEST_CASE("statements of an included file", "[detok]")
{
    tokens t;
    t.add(0x0105, "Include");
    t.add(0x0106, "XInclude");
    dbg_inctoks it{};
    dbg_findinc(t.head, &it);
    CHECK(it.inc == 0x0105);
    CHECK(it.xinc == 0x0106);
    lines l({ "a=1:b=2", "c=1:" + tok(0x0105) + " \"x.bb2\"" });
    dbg_rec r = l.rec(0, 4);
    CHECK(dbg_recoff(&r, &it) == 4);
    r = l.rec(0, 7);                      // the end of the line
    CHECK(dbg_recoff(&r, &it) == 7);
    r = l.rec(0, 8);                      // beyond it: no place (the program's end)
    CHECK(dbg_recoff(&r, &it) == DBG_OFF_NONE);
    r = l.rec(0, -3);
    CHECK(dbg_recoff(&r, &it) == DBG_OFF_NONE);
    r = l.rec(1, 4);                      // the Include statement itself
    CHECK(dbg_recoff(&r, &it) == 4);
    r = l.rec(1, 0);
    CHECK(dbg_recoff(&r, &it) == 0);
    r = l.rec(1, 6);                      // inside the Include line, behind the token
    CHECK(dbg_recoff(&r, &it) == DBG_OFF_INCLUDED);
    r = l.rec(1, -3);                     // in front of the item's text
    CHECK(dbg_recoff(&r, &it) == DBG_OFF_INCLUDED);
    r = l.rec(1, 200);                    // beyond it
    CHECK(dbg_recoff(&r, &it) == DBG_OFF_INCLUDED);
}
