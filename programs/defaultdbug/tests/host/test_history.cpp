// test_history - the history of executed statements in the defaultdbug
// core (dbg_hist_*): the ring as the state handler writes it (a byte index
// of the newest entry, a count up to 1024), << and >> and "AT END OF
// BUFFER" at both ends, the wrap at 1024 entries; and the level test.
#include <array>
#include <snitch/snitch.hpp>
#include "fixture.hpp"

namespace {

// the state handler's write: pos = (pos + 4) & $0FFC, then the entry
struct ring {
    std::array<const dbg_rec *, DBG_RING> e{};
    dbg_hist h{};
    ring() { h.ring = e.data(); }
    void write(const dbg_rec *r)
    {
        h.pos = (h.pos + 4) & 0x0ffc;
        e[h.pos / 4] = r;
        if (h.count < DBG_RING)
            h.count++;
    }
};

} // namespace

TEST_CASE("back and forward", "[history]")
{
    std::array<dbg_rec, 3> r{};
    ring g;
    for (auto &x : r)
        g.write(&x);
    CHECK(dbg_hist_rec(&g.h) == &r[2]);
    CHECK(dbg_hist_back(&g.h) == 0);
    CHECK(dbg_hist_rec(&g.h) == &r[1]);
    CHECK(dbg_hist_back(&g.h) == 0);
    CHECK(dbg_hist_rec(&g.h) == &r[0]);
    CHECK(dbg_hist_back(&g.h) == -1);     // the oldest: AT END OF BUFFER
    CHECK(dbg_hist_rec(&g.h) == &r[0]);
    CHECK(dbg_hist_fwd(&g.h) == 0);
    CHECK(dbg_hist_rec(&g.h) == &r[1]);
    CHECK(dbg_hist_fwd(&g.h) == 0);
    CHECK(dbg_hist_fwd(&g.h) == -1);      // the current: AT END OF BUFFER
    CHECK(dbg_hist_rec(&g.h) == &r[2]);
}

TEST_CASE("an empty ring", "[history]")
{
    ring g;
    CHECK(dbg_hist_rec(&g.h) == nullptr);
    CHECK(dbg_hist_back(&g.h) == -1);
    CHECK(dbg_hist_fwd(&g.h) == -1);
}

TEST_CASE("the wrap at 1024 entries", "[history]")
{
    std::vector<dbg_rec> r(DBG_RING + 10);
    ring g;
    for (auto &x : r)
        g.write(&x);
    CHECK(g.h.count == DBG_RING);
    CHECK(dbg_hist_rec(&g.h) == &r.back());
    unsigned n = 0;
    while (dbg_hist_back(&g.h) == 0)
        n++;
    CHECK(n == DBG_RING - 1);
    CHECK(dbg_hist_rec(&g.h) == &r[10]);  // the oldest kept
}

TEST_CASE("the level test", "[level]")
{
    CHECK(!dbg_level_go(0, 0x1000));      // no level: every statement stops
    CHECK(dbg_level_go(0x2000, 0x1ff8));  // deeper (a For loop, a Gosub): on
    CHECK(!dbg_level_go(0x2000, 0x2000)); // the level: stop
    CHECK(!dbg_level_go(0x2000, 0x2004)); // outer: stop
}
