// fixture.hpp - the editor's data for the host tests of the defaultdbug
// core: a token list and a line list built like the editor's (host
// layouts of struct dbg_tok and struct dbg_item), records pointing into it.
#ifndef DEFAULTDBUG_FIXTURE_HPP
#define DEFAULTDBUG_FIXTURE_HPP

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
extern "C" {
#include "dbgcore.h"
}

struct tokens {
    std::vector<dbg_tok *> nodes;
    dbg_tok *head = nullptr;
    void add(unsigned num, const char *name)
    {
        auto *t = static_cast<dbg_tok *>(std::calloc(1, sizeof(dbg_tok) + std::strlen(name) + 1));
        t->num = static_cast<uint16_t>(num);
        std::strcpy(t->name, name);
        t->next = head;
        head = t;
        nodes.push_back(t);
    }
    tokens() = default;
    tokens(const tokens &) = delete;
    tokens &operator=(const tokens &) = delete;
    ~tokens()
    {
        for (auto *t : nodes)
            std::free(t);
    }
};

// the lines of a text, each a tokenised byte string (without its 0)
struct lines {
    std::vector<dbg_item *> items;
    explicit lines(const std::vector<std::string> &text)
    {
        for (const auto &l : text) {
            auto *it = static_cast<dbg_item *>(std::calloc(1, sizeof(dbg_item) + l.size() + 1));
            it->numchars = static_cast<uint8_t>(l.size());
            std::memcpy(it->chars, l.data(), l.size());
            if (!items.empty()) {
                items.back()->next = it;
                it->prev = items.back();
            }
            items.push_back(it);
        }
    }
    lines(const lines &) = delete;
    lines &operator=(const lines &) = delete;
    ~lines()
    {
        for (auto *it : items)
            std::free(it);
    }
    // the record of the statement at byte offset off of line n
    dbg_rec rec(size_t n, int off) const
    {
        dbg_rec r{};
        r.item = items[n];
        r.off = static_cast<uint16_t>(DBG_CHARS + off);
        r.dist = 8;
        return r;
    }
};

// a token as its two bytes (bit 15 set)
inline std::string tok(unsigned num)
{
    return std::string{ static_cast<char>(0x80 | (num >> 8)), static_cast<char>(num & 0xff) };
}

#endif
