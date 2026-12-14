// test_gadgets - the gadget row of the defaultdbug core: the labels in
// their order (the IDs 1 to 10 the tests and the release checks use), the
// title with a short help per gadget (shown while the pointer is over the
// gadget), and the hit test of the pointer against the gadget boxes.
#include <cstring>
#include <string>
#include <snitch/snitch.hpp>
#include "fixture.hpp"

TEST_CASE("the labels and their order", "[gadgets]")
{
    const char *want[DBG_NGAD] = { "BRK", "STP", "OVR", "SKP", "TRC", "RUN", "<<", ">>", "EXC", "EVL" };
    for (int i = 0; i < DBG_NGAD; i++)
        CHECK(std::string(dbg_glabel[i]) == want[i]);
}

TEST_CASE("the title and the help per gadget", "[gadgets]")
{
    CHECK(std::string(dbg_title[0]) == "Blitz Debugger");
    for (int i = 0; i < DBG_NGAD; i++) {
        std::string t = dbg_title[i + 1];
        std::string head = std::string("Blitz Debugger - ") + dbg_glabel[i] + ": ";
        CHECK(t.compare(0, head.size(), head) == 0);
        CHECK(t.size() > head.size());
        CHECK(t.size() <= 80);            // fits a title bar of 640 pixels
    }
    CHECK(std::string(dbg_title[3]) == "Blitz Debugger - OVR: step over procedures, Gosub and loops");
}

TEST_CASE("the hit test", "[gadgets]")
{
    const dbg_box b[3] = { { 4, 13, 30, 11 }, { 36, 13, 30, 11 }, { 68, 13, 22, 11 } };
    CHECK(dbg_hit(b, 3, 4, 13) == 0);
    CHECK(dbg_hit(b, 3, 33, 23) == 0);
    CHECK(dbg_hit(b, 3, 34, 13) == -1);   // the gap between two gadgets
    CHECK(dbg_hit(b, 3, 36, 18) == 1);
    CHECK(dbg_hit(b, 3, 89, 20) == 2);
    CHECK(dbg_hit(b, 3, 90, 20) == -1);
    CHECK(dbg_hit(b, 3, 50, 12) == -1);   // above the row
    CHECK(dbg_hit(b, 3, 50, 24) == -1);   // below it
    CHECK(dbg_hit(b, 0, 4, 13) == -1);
}
