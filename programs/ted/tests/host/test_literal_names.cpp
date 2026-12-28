// test_literal_names - the name of a literal character (spec
// editor/literal-characters, "The name of a literal character"; design D3):
// findtoke answers a word $9081-$90FF with the one character, from the
// token list when it holds the entry (the library literallib), from the
// built-in table when it does not (no list: standalone TED, the host
// tests; a list without the library); a word $9000-$9080 stays unknown
// ($9080 is no literal character, decision of 2026-11-13).
// detok and detoka5 give the character.
#include <cstdlib>
#include <cstring>
#include <string>
#include <snitch/snitch.hpp>
extern "C" {
#include "hostenv.h"
#include "fileio.h"
#include "literal.h"
}
#include "oracle.hpp"

namespace {

// a line item holding the bytes s (with its 0)
struct item *mkline(const std::string &s)
{
    auto *it = static_cast<struct item *>(ted_alloc(s.size() + 1 + lenitem, TED_MEMF_PUBLIC));

    it->nextitem = it->lastitem = nullptr;
    it->numchars = static_cast<UBYTE>(s.size() + 1);
    std::memcpy(it->chars, s.data(), s.size());
    it->chars[s.size()] = 0;
    return it;
}

void freeline(struct item *it)
{
    ted_free(it, static_cast<UWORD>(it->numchars + lenitem));
}

// the 127 entries of literallib appended to the list: num = $1080 + n
// (bit 15 cleared, as blitz2 hands it to the editor), name = the character
// with the code $80 + n, marked with '!' behind it so that the test can
// tell the list's entry from the built-in one
struct tokennode *litlist[127];

// the environment, set up once per program (the core keeps its globals),
// with the original's token list or without a list
void setup(bool withlist)
{
    static struct tokennode *list;

    if (!list) {
        hostenv_init(oracle::tokens_file().c_str(), 4);
        list = tokens;
    }
    tokens = withlist ? list : nullptr;
    tokenise = tokens ? 1 : 0;
}

void appendlib(char mark)
{
    struct tokennode *last = tokens;

    while (last && last->next)
        last = last->next;
    for (int n = 0; n < 127; n++) {
        auto *node = static_cast<struct tokennode *>(std::calloc(1, sizeof(struct tokennode) + 4));

        node->num = static_cast<UWORD>(0x1081 + n);
        node->name[0] = static_cast<char>(0x81 + n);
        node->name[1] = mark;
        litlist[n] = node;
        if (last)
            last->next = node;
        else
            tokens = node;
        last = node;
    }
    findtoke_forget();      // the list changed (in TED only by the compiler, edit.c)
}

void droplib()
{
    struct tokennode **p = &tokens;

    while (*p && *p != litlist[0])
        p = &(*p)->next;
    *p = nullptr;
    for (auto *node : litlist)
        std::free(node);
    findtoke_forget();
}

} // namespace

TEST_CASE("findtoke: no token list - the built-in names", "[literal][findtoke]")
{
    setup(false);
    REQUIRE(tokens == nullptr);
    for (int cc = 0x81; cc <= 0xFF; cc++) {
        CAPTURE(cc);
        const char *name = findtoke(static_cast<UWORD>(0x9000 + cc));

        CHECK(static_cast<UBYTE>(name[0]) == cc);
        CHECK(name[1] == 0);
        // bit 15 of the word does not matter (findtoke clears it)
        CHECK(findtoke(static_cast<UWORD>(0x1000 + cc)) == name);
    }
    // library 32 and the words $9000-$9080: unknown
    for (int lo = 0; lo <= 0x80; lo++) {
        CAPTURE(lo);
        CHECK(findtoke(static_cast<UWORD>(0x9000 + lo)) == tokeerr);
    }
    CHECK(findtoke(0x9100) == tokeerr);
    CHECK(findtoke(0x8F80) == tokeerr);
}

TEST_CASE("findtoke: the list's entry wins, a list without them gives the built-in one", "[literal][findtoke]")
{
    setup(true);
    REQUIRE(tokens != nullptr);
    // the original's list has no word $90xx
    for (int cc = 0x81; cc <= 0xFF; cc++) {
        const char *name = findtoke(static_cast<UWORD>(0x9000 + cc));

        CAPTURE(cc);
        CHECK(static_cast<UBYTE>(name[0]) == cc);
        CHECK(name[1] == 0);
    }
    CHECK(findtoke(0x9001) == tokeerr);
    appendlib('!');
    for (int cc = 0x81; cc <= 0xFF; cc++) {
        const char *name = findtoke(static_cast<UWORD>(0x9000 + cc));

        CAPTURE(cc);
        CHECK(name == litlist[cc - 0x81]->name);
        CHECK(std::string(name) == std::string(1, static_cast<char>(cc)) + "!");
    }
    droplib();
    setup(false);
}

TEST_CASE("findtoke keeps the nodes until the list is forgotten or replaced", "[literal][findtoke]")
{
    setup(true);
    REQUIRE(tokens != nullptr);
    const char *builtin = findtoke(0x9081);
    CHECK(builtin[0] == '\x81');
    CHECK(builtin[1] == 0);
    // a name without a node is not kept: the list's new entry wins at once
    struct tokennode *last = tokens;
    while (last->next)
        last = last->next;
    auto *node = static_cast<struct tokennode *>(std::calloc(1, sizeof(struct tokennode) + 4));
    node->num = 0x1081;
    node->name[0] = '\x81';
    node->name[1] = '?';
    last->next = node;
    CHECK(findtoke(0x9081) == node->name);
    // the list changed in place without findtoke_forget: the kept node
    last->next = nullptr;
    CHECK(findtoke(0x9081) == node->name);
    // forgotten: the built-in name again
    findtoke_forget();
    CHECK(findtoke(0x9081) == builtin);
    last->next = node;
    findtoke_forget();
    CHECK(findtoke(0x9081) == node->name);
    // another list (tokens set): forgotten without findtoke_forget
    struct tokennode *list = tokens;
    tokens = node;
    last->next = nullptr;
    CHECK(findtoke(0x9081) == node->name);
    CHECK(findtoke(0x9082) != node->name);
    tokens = list;
    CHECK(findtoke(0x9081) == builtin);
    findtoke_forget();
    std::free(node);
    setup(false);
}

TEST_CASE("detok and detoka5 give the character", "[literal][detok]")
{
    for (int withlist = 0; withlist < 2; withlist++) {
        CAPTURE(withlist);
        setup(withlist != 0);
        if (withlist)
            appendlib('\0');
        for (int cc = 0x81; cc <= 0xFF; cc++) {
            CAPTURE(cc);
            std::string line = std::string("a\x90", 2) + static_cast<char>(cc) + "b";
            struct item *it = mkline(line);
            UBYTE *end = detok(it->chars, charbuff, charbuff4);

            CHECK(end - charbuff == 3);
            CHECK(std::string(reinterpret_cast<char *>(charbuff), 3)
                  == std::string("a") + static_cast<char>(cc) + "b");
            CHECK(litat(charbuff + 1) == cc);           // marked
            CHECK(litat(charbuff) == 0);
            detoka5(it);
            CHECK(charbuff3[0] == 4);                   // length + 1
            CHECK(std::string(reinterpret_cast<char *>(charbuff3 + 1), 3)
                  == std::string("a") + static_cast<char>(cc) + "b");
            CHECK(litat(charbuff3 + 2) == cc);
            freeline(it);
        }
        if (withlist)
            droplib();
    }
    setup(false);
}

namespace {

// a list of the tokens toks behind a sentinel; the sentinel's `next` can
// be cut afterwards, so that the walk finds nothing (a name still given
// then comes from the table)
struct fakelist {
    struct tokennode *sentinel;
    struct tokennode *node[8];
    int count;
    struct tokennode *saved;

    explicit fakelist(std::initializer_list<UWORD> toks) : count(0), saved(tokens)
    {
        sentinel = static_cast<struct tokennode *>(std::calloc(1, sizeof(struct tokennode) + 4));
        sentinel->num = 0x7000;
        tokens = sentinel;
        struct tokennode *last = sentinel;

        for (UWORD t : toks) {
            auto *nd = static_cast<struct tokennode *>(std::calloc(1, sizeof(struct tokennode) + 4));

            nd->num = t;
            nd->name[0] = static_cast<char>('a' + count);
            last->next = nd;
            last = nd;
            node[count++] = nd;
        }
        findtoke_forget();
    }
    ~fakelist()
    {
        tokens = saved;
        findtoke_forget();
        for (int i = 0; i < count; i++)
            std::free(node[i]);
        std::free(sentinel);
    }
};

} // namespace

TEST_CASE("findtoke keeps tokens that share a set", "[findtoke]")
{
    // 0x0001 0x0020 0x0043 0x0062 share one set ((t ^ t >> 5) & 31 = 1)
    // and fill it; 0x0200 and 0x0004 sit in other sets.
    fakelist l{0x0200, 0x0004, 0x0001, 0x0020, 0x0043, 0x0062};

    for (int i = 0; i < l.count; i++)
        CHECK(findtoke(l.node[i]->num) == l.node[i]->name);
    l.sentinel->next = nullptr;                 // the walk finds nothing now
    for (int i = 0; i < l.count; i++) {
        CAPTURE(i);
        CHECK(findtoke(l.node[i]->num) == l.node[i]->name);
    }
    // forgotten: the lookup walks again
    findtoke_forget();
    for (int i = 0; i < l.count; i++) {
        CAPTURE(i);
        CHECK(findtoke(l.node[i]->num) != l.node[i]->name);
    }
}

TEST_CASE("findtoke: a fifth token of a set drops the oldest", "[findtoke]")
{
    UWORD fifth = 0;

    for (UWORD t = 0x0200; t < 0x0400 && !fifth; t++)
        if (((t ^ (t >> 5)) & 31) == 1)
            fifth = t;
    REQUIRE(fifth != 0);
    fakelist l{0x0001, 0x0020, 0x0043, 0x0062, fifth};

    for (int i = 0; i < l.count; i++)
        CHECK(findtoke(l.node[i]->num) == l.node[i]->name);
    l.sentinel->next = nullptr;
    for (int i = 1; i < l.count; i++)
        CHECK(findtoke(l.node[i]->num) == l.node[i]->name);
    CHECK(findtoke(0x0001) != l.node[0]->name);  // the oldest was walked again
}
