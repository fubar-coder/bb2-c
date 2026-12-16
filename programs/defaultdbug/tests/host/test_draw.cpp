// test_draw - drawing the rows without clearing the text area first
// (dbg_rowtail, #1424): a grid of cells stands for the window.  Each row
// is drawn over the old one as main.c's drawmodel does; afterwards the
// grid must show the model and nothing of the row before.
#include <array>
#include <string>
#include <snitch/snitch.hpp>
#include "fixture.hpp"

namespace {

constexpr int COLS = 40;

struct window {
    dbg_drawn d{};
    std::array<std::string, DBGM_ROWS> grid;
    int cleared = 0;                            // cells cleared by the last draw

    window()
    {
        dbg_drawn_reset(&d);
        grid.fill(std::string(COLS, ' '));
    }
    // what drawmodel does with one row
    void row(int r, const dbgm_row &w)
    {
        int n, tail = dbg_rowtail(&d, r, &w, &n);
        std::string t = w.kind == DBGM_EMPTY ? "" : w.text;
        if (w.kind != DBGM_EMPTY && w.mcol >= 0)
            t.insert(w.mcol, "#");
        REQUIRE(int(t.size()) == n);
        REQUIRE(n + tail <= COLS);
        grid[r].replace(0, n, t);
        grid[r].replace(n, tail, std::string(tail, ' '));
        cleared += tail;
    }
    void draw(const dbgm &m)
    {
        cleared = 0;
        for (int r = 0; r <= m.nrows; r++)
            row(r, m.row[r]);
    }
    std::string line(int r) const
    {
        auto e = grid[r].find_last_not_of(' ');
        return e == std::string::npos ? "" : grid[r].substr(0, e + 1);
    }
};

// the window with three rows and the message at statement `index`
void show(window &w, lines &l, int index, int off, const char *msg)
{
    static tokens t;
    static dbgm m;
    dbg_inctoks it{};
    dbg_rec r = l.rec(index, off);
    dbg_rows(&m, 3, COLS, &r, DBGM_CUR, t.head, &it);
    dbg_msgrow(&m, 3, COLS, msg);
    w.draw(m);
}

} // namespace

TEST_CASE("the last line of the program: the row below it is cleared", "[draw]")
{
    lines l({ "first=1", "second=2", "third=3" });
    window w;
    show(w, l, 1, 0, "");
    CHECK(w.line(2) == "third=3");
    show(w, l, 2, 0, "");
    CHECK(w.line(0) == "second=2");
    CHECK(w.line(1) == "#third=3");
    CHECK(w.line(2) == "");
}

TEST_CASE("the first line of the program: the row above it is cleared", "[draw]")
{
    lines l({ "first=1", "second=2", "third=3" });
    window w;
    show(w, l, 1, 0, "");
    CHECK(w.line(0) == "first=1");
    show(w, l, 0, 0, "");
    CHECK(w.line(0) == "");
    CHECK(w.line(1) == "#first=1");
    CHECK(w.line(2) == "second=2");
}

TEST_CASE("a shorter line leaves nothing of the longer one", "[draw]")
{
    lines l({ "a=1", "a long line=12345", "b=2", "c=3" });
    window w;
    show(w, l, 1, 0, "");
    CHECK(w.line(1) == "#a long line=12345");
    show(w, l, 2, 0, "");
    CHECK(w.line(0) == "a long line=12345");
    CHECK(w.line(1) == "#b=2");
    CHECK(w.line(2) == "c=3");
}

TEST_CASE("a message that goes away is cleared", "[draw]")
{
    lines l({ "a=1", "b=2", "c=3" });
    window w;
    show(w, l, 1, 0, "***** Interupted *****");
    CHECK(w.line(3) == "***** Interupted *****");
    show(w, l, 1, 0, "");
    CHECK(w.line(3) == "");
    show(w, l, 1, 0, "***** Interupted *****");
    show(w, l, 1, 0, nullptr);
    CHECK(w.line(3) == "");
}

TEST_CASE("the mark moves in its line: nothing to clear", "[draw]")
{
    lines l({ "a=1", "b=2:c=3", "d=4" });
    window w;
    show(w, l, 1, 0, "");
    CHECK(w.line(1) == "#b=2:c=3");
    show(w, l, 1, 4, "");
    CHECK(w.line(1) == "b=2:#c=3");
    CHECK(w.cleared == 0);
}

TEST_CASE("the mark's cell is cleared when the row loses the mark", "[draw]")
{
    window w;
    dbgm_row r{ DBGM_CUR, 0, 3, "a=1" };
    w.row(0, r);
    CHECK(w.line(0) == "a=1#");
    r.kind = DBGM_LINE;
    r.mcol = -1;
    w.row(0, r);
    CHECK(w.line(0) == "a=1");
    CHECK(w.cleared == 1);
}

TEST_CASE("after clearing the whole area nothing is left to clear", "[draw]")
{
    window w;
    dbgm_row r{ DBGM_LINE, 0, -1, "a long line" };
    int n;
    w.row(0, r);
    dbg_drawn_reset(&w.d);
    r = { DBGM_EMPTY, 0, -1, "" };
    CHECK(dbg_rowtail(&w.d, 0, &r, &n) == 0);
    CHECK(n == 0);
}
