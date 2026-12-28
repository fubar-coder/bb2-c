// test_size - the growth of the debugger window for its text (dbg_grow,
// #1387): MoveWindow and SizeWindow are deferred by Intuition, and while
// they are pending the window keeps its old box.  A stub of Intuition
// queues the requests and carries them out only when told; the window must
// grow once, to at most the screen's height, and stay inside the screen.
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "dbgcore.h"
}

namespace {

// the window's box as Intuition has it, and the requests not yet carried out
struct intuition {
    int top, h, sh;
    std::vector<std::pair<int, int>> queue;     // (move, size) deltas
    int calls = 0;

    // what the module's needtext does
    void needtext(dbg_grow &g, int need)
    {
        int dm, ds;
        if (dbg_grow_ask(&g, top, h, need, sh, &dm, &ds)) {
            queue.emplace_back(dm, ds);
            calls++;
        }
    }
    // Intuition at its next input event: the requests in their order
    void carry_out()
    {
        for (auto [dm, ds] : queue) {
            top += dm;
            h += ds;
        }
        queue.clear();
    }
};

} // namespace

TEST_CASE("repeated requests while one is pending: the window grows once", "[size]")
{
    // the gadget row at the top of a PAL screen, a traced line after another
    intuition in{ 12, 30, 256, {} };
    dbg_grow g{};
    for (int i = 0; i < 50; i++)
        in.needtext(g, 47);
    CHECK(in.calls == 1);
    in.carry_out();
    CHECK(in.top == 12);
    CHECK(in.h == 47);
    for (int i = 0; i < 10; i++)
        in.needtext(g, 47);
    CHECK(in.calls == 1);
    CHECK(in.h == 47);
}

TEST_CASE("a window near the bottom is moved up, not past the screen", "[size]")
{
    intuition in{ 220, 30, 256, {} };
    dbg_grow g{};
    for (int i = 0; i < 5; i++)
        in.needtext(g, 47);
    in.carry_out();
    CHECK(in.calls == 1);
    CHECK(in.h == 47);
    CHECK(in.top == 256 - 47);
    CHECK(in.top + in.h <= in.sh);
}

TEST_CASE("at most the screen's height", "[size]")
{
    intuition in{ 40, 30, 100, {} };
    dbg_grow g{};
    for (int i = 0; i < 5; i++)
        in.needtext(g, 150);
    in.carry_out();
    CHECK(in.calls == 1);
    CHECK(in.h == 100);
    CHECK(in.top == 0);
    in.needtext(g, 150);
    CHECK(in.calls == 1);
}

TEST_CASE("carried out at once (Kickstart 2.0 and later): one request", "[size]")
{
    intuition in{ 12, 30, 256, {} };
    dbg_grow g{};
    for (int i = 0; i < 5; i++) {
        in.needtext(g, 47);
        in.carry_out();
    }
    CHECK(in.calls == 1);
    CHECK(in.top == 12);
    CHECK(in.h == 47);
}

TEST_CASE("high enough: nothing asked for", "[size]")
{
    intuition in{ 12, 80, 256, {} };
    dbg_grow g{};
    in.needtext(g, 47);
    CHECK(in.calls == 0);
    CHECK(g.pend == 0);
}

TEST_CASE("made smaller by the user (NEWSIZE): grows again", "[size]")
{
    intuition in{ 12, 30, 256, {} };
    dbg_grow g{};
    in.needtext(g, 47);
    in.carry_out();
    in.h = 30;                                  // the size gadget
    dbg_grow_reset(&g);                         // NEWSIZE
    in.needtext(g, 47);
    in.needtext(g, 47);
    in.carry_out();
    CHECK(in.calls == 2);
    CHECK(in.h == 47);
}
