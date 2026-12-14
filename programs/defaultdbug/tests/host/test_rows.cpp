// test_rows - the rows of the window's text model in the defaultdbug core
// (dbg_rows, dbg_msgrow, dbg_hscroll): the shown line in the middle with
// the lines around it, the ends of the editor's list, the mark's column,
// the part of a long line that holds the statement, a statement of an
// included file, the message row.
#include <snitch/snitch.hpp>
#include "fixture.hpp"

namespace {

std::string text(const dbgm &m, int row) { return m.row[row].text; }

} // namespace

TEST_CASE("the shown line in the middle, the lines around it", "[rows]")
{
    tokens t;
    dbg_inctoks it{};
    lines l({ "a=1", "b=2", "c=3", "d=4", "e=5" });
    static dbgm m;
    dbg_rec r = l.rec(2, 0);
    dbg_rows(&m, 3, 40, &r, DBGM_CUR, t.head, &it);
    CHECK(m.magic == DBGM_MAGIC);
    CHECK(m.nrows == 3);
    CHECK(text(m, 0) == "b=2");
    CHECK(m.row[0].kind == DBGM_LINE);
    CHECK(text(m, 1) == "c=3");
    CHECK(m.row[1].kind == DBGM_CUR);
    CHECK(m.row[1].mcol == 0);
    CHECK(text(m, 2) == "d=4");
    // an even count: the shown line above the middle, as the original
    dbg_rows(&m, 4, 40, &r, DBGM_HIST, t.head, &it);
    CHECK(text(m, 1) == "c=3");
    CHECK(m.row[1].kind == DBGM_HIST);
    CHECK(text(m, 3) == "e=5");
}

TEST_CASE("the ends of the list", "[rows]")
{
    tokens t;
    dbg_inctoks it{};
    lines l({ "a=1", "b=2" });
    static dbgm m;
    dbg_rec r = l.rec(0, 0);
    dbg_rows(&m, 5, 40, &r, DBGM_CUR, t.head, &it);
    CHECK(m.row[0].kind == DBGM_EMPTY);
    CHECK(m.row[1].kind == DBGM_EMPTY);
    CHECK(text(m, 2) == "a=1");
    CHECK(text(m, 3) == "b=2");
    CHECK(m.row[4].kind == DBGM_EMPTY);
    dbg_rows(&m, 1, 40, nullptr, DBGM_CUR, t.head, &it);
    CHECK(m.row[0].kind == DBGM_EMPTY);
}

TEST_CASE("the mark of the second statement", "[rows]")
{
    tokens t;
    dbg_inctoks it{};
    lines l({ "a=1:b=2" });
    static dbgm m;
    dbg_rec r = l.rec(0, 4);
    dbg_rows(&m, 1, 40, &r, DBGM_CUR, t.head, &it);
    CHECK(text(m, 0) == "a=1:b=2");
    CHECK(m.row[0].mcol == 4);
}

TEST_CASE("a long line shows the part with the statement", "[rows]")
{
    CHECK(dbg_hscroll(10, 5, 20) == 0);
    CHECK(dbg_hscroll(100, 5, 21) == 0);
    CHECK(dbg_hscroll(100, 50, 21) == 40);
    CHECK(dbg_hscroll(100, 99, 21) == 80);
    CHECK(dbg_hscroll(100, -1, 20) == 0);
    tokens t;
    dbg_inctoks it{};
    std::string s(60, 'x');
    s += ":y=1";
    lines l({ s });
    static dbgm m;
    dbg_rec r = l.rec(0, 61);
    dbg_rows(&m, 1, 21, &r, DBGM_CUR, t.head, &it);
    CHECK(text(m, 0).size() == 20);
    CHECK(text(m, 0).substr(static_cast<size_t>(m.row[0].mcol), 3) == "y=1");
    // wider than the model: cut to DBGM_COLS
    std::string w(300, 'z');
    lines l2({ w });
    r = l2.rec(0, 0);
    dbg_rows(&m, 1, 400, &r, DBGM_CUR, t.head, &it);
    CHECK(text(m, 0).size() == DBGM_COLS);
}

TEST_CASE("a statement of an included file", "[rows]")
{
    tokens t;
    t.add(0x0105, "Include");
    dbg_inctoks it{};
    dbg_findinc(t.head, &it);
    lines l({ "a=1", tok(0x0105) + " \"x.bb2\"", "b=2" });
    static dbgm m;
    dbg_rec r = l.rec(1, 200);
    dbg_rows(&m, 3, 60, &r, DBGM_CUR, t.head, &it);
    CHECK(text(m, 1) == "Include \"x.bb2\"  (in an included file)");
    CHECK(m.row[1].kind == DBGM_INC);
    CHECK(m.row[1].mcol == -1);
    CHECK(text(m, 0) == "a=1");
    // narrow: the note stays
    dbg_rows(&m, 1, 26, &r, DBGM_CUR, t.head, &it);
    CHECK(text(m, 0) == "Inc  (in an included file)");
}

TEST_CASE("a record without a place in its line", "[rows]")
{
    tokens t;
    dbg_inctoks it{};
    lines l({ "a=1", "b=a+1" });
    static dbgm m;
    dbg_rec r = l.rec(1, 40);             // the records at the program's end
    dbg_rows(&m, 1, 40, &r, DBGM_CUR, t.head, &it);
    CHECK(text(m, 0) == "b=a+1");
    CHECK(m.row[0].kind == DBGM_CUR);
    CHECK(m.row[0].mcol == -1);
}

TEST_CASE("the message row", "[rows]")
{
    static dbgm m;
    dbg_msgrow(&m, 2, 10, "Array Subscript out of Range");
    CHECK(text(m, 2) == "Array Subs");
    CHECK(m.row[2].kind == DBGM_MSG);
    dbg_msgrow(&m, 2, 10, nullptr);
    CHECK(m.row[2].kind == DBGM_EMPTY);
}
