// test_offlist - the relocation offsets of a compile in chained blocks of
// 4-byte entries (programs/blitz2/src/offlist.c; change
// acidlibs-on-demand, design D12).  The model is the original's list
// (blitz2.s:7006 addoff2: each entry pushed in front), a vector walked
// from its end.  Tested: thousands of entries across block boundaries
// walked in that order; a mark taken at a block's last entry, at the
// first entry of a block and in the middle of one, the entries after it
// cut off, the walk then as the model's, and new entries after the cut;
// a change of an entry in place by the walk; killing (every block given
// back) and out of memory at a new block (offlist_nomem, the list
// unchanged).
#include <csetjmp>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "offlist.h"
}

namespace {

long blocksleft = -1;           // blocks the system still has (-1: any)
long blocksheld = 0;            // blocks given and not back
long nomemcalls = 0;
std::jmp_buf nomemjmp;

} // namespace

extern "C" {

void *offlist_getblock(void)
{
    if (blocksleft == 0)
        return nullptr;
    if (blocksleft > 0)
        blocksleft--;
    blocksheld++;
    return std::malloc(sizeof(struct offblock));
}

void offlist_freeblock(void *block)
{
    blocksheld--;
    std::free(block);
}

void offlist_nomem(void)
{
    nomemcalls++;
    std::longjmp(nomemjmp, 1);
}

} // extern "C"

namespace {

// the entries of a walk, the newest first
std::vector<uint32_t> walked(const struct offlist &l)
{
    std::vector<uint32_t> v;
    struct offwalk w;
    uint32_t *p;

    offlist_walk(&l, &w);
    while ((p = offlist_next(&w)) != nullptr)
        v.push_back(*p);
    return v;
}

// the model's walk: the entries added, the newest first
std::vector<uint32_t> model(const std::vector<uint32_t> &added)
{
    return std::vector<uint32_t>(added.rbegin(), added.rend());
}

uint32_t value(uint32_t i)
{
    return i * 2654435761u ^ 0x5a5a;
}

// a list of n entries, added to the model too
void fill(struct offlist &l, std::vector<uint32_t> &added, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) {
        uint32_t v = value((uint32_t)added.size());
        offlist_add(&l, v);
        added.push_back(v);
    }
}

// adds first, first + 1, ... up to n entries until offlist_nomem;
// returns the number added (plain C locals only around setjmp)
uint32_t addmany(struct offlist *l, uint32_t first, uint32_t n)
{
    volatile uint32_t i = 0;

    if (setjmp(nomemjmp) == 0)
        for (; i < n; i = i + 1)
            offlist_add(l, first + i);
    return i;
}

long blocksfor(uint32_t n)
{
    return (long)((n + OFFLIST_N - 1) / OFFLIST_N);
}

} // namespace

TEST_CASE("an empty list walks nothing and kills nothing", "[offlist]") {
    struct offlist l = { nullptr, 0 };

    blocksheld = 0;
    REQUIRE(walked(l).empty());
    offlist_cut(&l, 0);
    offlist_kill(&l);
    REQUIRE(l.last == nullptr);
    REQUIRE(l.count == 0);
    REQUIRE(blocksheld == 0);
}

TEST_CASE("thousands of entries across block boundaries", "[offlist]") {
    for (uint32_t n : {1u, (uint32_t)OFFLIST_N - 1, (uint32_t)OFFLIST_N, (uint32_t)OFFLIST_N + 1,
                       2u * OFFLIST_N, 2963u, 10000u}) {
        struct offlist l = { nullptr, 0 };
        std::vector<uint32_t> added;

        blocksheld = 0;
        fill(l, added, n);
        CHECK(l.count == n);
        CHECK(blocksheld == blocksfor(n));
        CHECK(walked(l) == model(added));
        offlist_kill(&l);
        CHECK(l.last == nullptr);
        CHECK(l.count == 0);
        CHECK(blocksheld == 0);
    }
}

TEST_CASE("a mark and the entries after it cut off", "[offlist]") {
    const uint32_t N = OFFLIST_N;
    // the mark at a block's last entry, at the first one of a block, in
    // the middle of one, at the start, at the end; entries after it in
    // the same block, in the next one, several blocks further
    for (uint32_t mark : {0u, 1u, N / 2, N - 1, N, N + 1, 3 * N, 3 * N + 17})
        for (uint32_t after : {0u, 1u, N - 1, N, 5 * N + 3}) {
            struct offlist l = { nullptr, 0 };
            std::vector<uint32_t> added;

            blocksheld = 0;
            fill(l, added, mark);
            REQUIRE(l.count == mark);
            fill(l, added, after);
            offlist_cut(&l, mark);
            added.resize(mark);
            CHECK(l.count == mark);
            CHECK(blocksheld == blocksfor(mark));
            CHECK(walked(l) == model(added));
            // the list goes on after the cut
            fill(l, added, N + 2);
            CHECK(l.count == mark + N + 2);
            CHECK(blocksheld == blocksfor(mark + N + 2));
            CHECK(walked(l) == model(added));
            offlist_kill(&l);
            CHECK(blocksheld == 0);
        }
}

TEST_CASE("a mark at or above the count changes nothing", "[offlist]") {
    struct offlist l = { nullptr, 0 };
    std::vector<uint32_t> added;

    blocksheld = 0;
    fill(l, added, 300);
    offlist_cut(&l, 300);
    offlist_cut(&l, 1000);
    CHECK(l.count == 300);
    CHECK(walked(l) == model(added));
    offlist_kill(&l);
    CHECK(blocksheld == 0);
}

TEST_CASE("a walk changes an entry in place", "[offlist]") {
    struct offlist l = { nullptr, 0 };
    std::vector<uint32_t> added;
    struct offwalk w;
    uint32_t *p;

    blocksheld = 0;
    fill(l, added, 2 * OFFLIST_N + 5);
    offlist_walk(&l, &w);
    while ((p = offlist_next(&w)) != nullptr)
        *p += 7;
    for (auto &v : added)
        v += 7;
    CHECK(walked(l) == model(added));
    offlist_kill(&l);
    CHECK(blocksheld == 0);
}

TEST_CASE("out of memory at a new block", "[offlist]") {
    for (uint32_t n : {0u, 1u, (uint32_t)OFFLIST_N, (uint32_t)OFFLIST_N + 1, 3u * OFFLIST_N}) {
        struct offlist l = { nullptr, 0 };
        std::vector<uint32_t> added;
        uint32_t i = 0;

        blocksheld = 0;
        nomemcalls = 0;
        blocksleft = blocksfor(n);
        fill(l, added, n);
        // the blocks it has are filled up first, then the next entry
        // needs a block the system does not have
        i = addmany(&l, value(n), 2 * OFFLIST_N);
        for (uint32_t k = 0; k < i; k++)
            added.push_back(value(n) + k);
        blocksleft = -1;
        CHECK(nomemcalls == 1);
        CHECK(l.count == (uint32_t)(blocksfor(n) * OFFLIST_N));
        CHECK(l.count == added.size());
        CHECK(walked(l) == model(added));
        offlist_kill(&l);
        CHECK(blocksheld == 0);
    }
}
