// test_strdirect - the string routines of compilerlib ($D61C-$D623,
// libs/compilerlib/compilerlib.c; OpenSpec change string-direct-paths,
// task 2.1): the model of each 68000 sequence, register by register,
// against a model of the general path, the string protocol through the work
// area (copstring for each operand, then lastring/astring or strcomp).
//
// Both run on a small memory of their own with memlib's allocator: a freed
// block is overwritten at once and the next allocation of its size gets it
// back, so a sequence that reads a string after its memory was freed gives
// wrong characters; new memory is filled with a pattern, so the final 0
// has to be written.  The model's accesses are checked: a long at an odd
// address (an address error on the 68000), an access outside a live block
// (also -4(0), the length of a string that was never assigned) or a
// `free` of anything but a live block is a fault.
//
//   asg   strasg/gstrasg    the target's memory reused or freed first
//   cat2  strcat2/gstrcat2  two parts, allocation as asg
//   catn  strcatn/gstrcatn  two parts, always new memory, the old memory
//                           freed last; the target can be an operand
//   cmp   strcmph, strcmpl  the CCR as strcomp leaves it
//
// The Amiga side, the assembler itself on the same cases:
// libs/tests/systest_strdirect.c.
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include <snitch/snitch.hpp>

namespace {

using u32 = uint32_t;

// ---------------------------------------------------------------- memory

class memory {
public:
    bool fault = false;

    // memlib's localloc: the size in, the address out (even)
    u32 alloc(u32 size)
    {
        u32 at;
        auto f = freed.find(size);
        if (f != freed.end() && !f->second.empty()) {
            at = f->second.back();
            f->second.pop_back();
        } else {
            at = next;
            next += (size + 8 + 7) & ~7u;
            bytes.resize(next + 8, 0xee);
        }
        for (u32 i = 0; i < size; i++)
            bytes[at + i] = 0xa5;
        blocks[at] = size;
        allocs++;
        return at;
    }
    void free(u32 at)
    {
        auto b = blocks.find(at);
        if (b == blocks.end()) {
            fault = true;
            return;
        }
        for (u32 i = 0; i < b->second; i++)
            bytes[at + i] = 0xdd;
        freed[b->second].push_back(at);
        blocks.erase(b);
        last = lastend = 0;
        frees++;
    }
    uint8_t rb(u32 a) { return ok(a, 1) ? bytes[a] : 0; }
    void wb(u32 a, uint8_t v)
    {
        if (ok(a, 1))
            bytes[a] = v;
    }
    u32 rl(u32 a)
    {
        if (!ok(a, 4) || (a & 1)) {
            fault = true;
            return 0;
        }
        return (u32)bytes[a] << 24 | (u32)bytes[a + 1] << 16 | (u32)bytes[a + 2] << 8 | bytes[a + 3];
    }
    void wl(u32 a, u32 v)
    {
        if (!ok(a, 4) || (a & 1)) {
            fault = true;
            return;
        }
        for (int i = 0; i < 4; i++)
            bytes[a + i] = (uint8_t)(v >> (24 - 8 * i));
    }
    size_t live() const { return blocks.size(); }
    int allocs = 0, frees = 0;

private:
    bool ok(u32 a, u32 n)
    {
        if (a >= last && a + n <= lastend)
            return true;                        // the block of the last access
        auto b = blocks.upper_bound(a);
        if (b != blocks.begin()) {
            --b;
            if (a >= b->first && a + n <= b->first + b->second) {
                last = b->first;
                lastend = last + b->second;
                return true;
            }
        }
        fault = true;
        return false;
    }
    std::vector<uint8_t> bytes;
    std::map<u32, u32> blocks;                  // address, size
    std::map<u32, std::vector<u32>> freed;      // by size
    u32 next = 0x1000, last = 0, lastend = 0;
};

// a string in memory as a variable's: the address of its characters
u32 make(memory &m, const std::string &s, u32 allocated)
{
    u32 b = m.alloc(allocated + 9);
    m.wl(b, allocated);
    m.wl(b + 4, (u32)s.size());
    for (size_t i = 0; i < s.size(); i++)
        m.wb(b + 8 + (u32)i, (uint8_t)s[i]);
    m.wb(b + 8 + (u32)s.size(), 0);
    return b + 8;
}

std::string text(memory &m, u32 p)
{
    std::string s;
    if (p)
        for (u32 i = 0, n = m.rl(p - 4); i < n && !m.fault; i++)
            s += (char)m.rb(p + i);
    return s;
}

// ------------------------------------------- the general path (the oracle)

// stvar/litemit: the length (0 without memory), the copy behind a3
u32 copstring(memory &m, u32 src, u32 &a3)
{
    u32 len = src ? m.rl(src - 4) : 0;
    for (u32 i = 0; i < len; i++)
        m.wb(a3++, m.rb(src + i));
    m.wb(a3, 0);
    return len;
}

// stringass (strings2lib): the string at a3 to the variable at a2
void stringass(memory &m, u32 a2, u32 a3, u32 len)
{
    u32 p = m.rl(a2);
    if (!p || len > m.rl(p - 8)) {
        if (p)
            m.free(p - 8);
        p = m.alloc(len + 9) + 8;
        m.wl(p - 8, len);
        m.wl(a2, p);
    }
    m.wl(p - 4, len);
    for (u32 i = 0; i < len; i++)
        m.wb(p + i, m.rb(a3 + i));
    m.wb(p + len, 0);
}

// strcomp: the original's loop
int strcomp(const std::string &a, const std::string &b)
{
    for (size_t i = 0;; i++) {
        if (i == a.size())
            return b.size() > i ? -1 : 0;
        if (i == b.size())
            return 1;
        if ((uint8_t)a[i] != (uint8_t)b[i])
            return (uint8_t)a[i] < (uint8_t)b[i] ? -1 : 1;
    }
}

// ------------------------------------------------------------ the models

struct regs {
    u32 d0 = 0, d1 = 0, a0 = 0, a1 = 0, a2 = 0;
};

// CL_STRLEN: the length of the string at p, 0 without memory
u32 strlen_(memory &m, u32 p) { return p ? m.rl(p - 4) : 0; }

// CL_STRCPYL: len characters from a0 to a1, both even: longs, then 0 to 3
// bytes; `odd` (CL_STRCPY, a1 odd): 4 bytes instead of each long
void copy(memory &m, regs &r, u32 len, bool odd)
{
    u32 rest = len & 3, n = len >> 2;

    if (n) {
        n--;
        for (;;) {                                  // dbf, then sub.l #$10000
            do {
                if (odd)
                    for (int i = 0; i < 4; i++)
                        m.wb(r.a1++, m.rb(r.a0++));
                else {
                    m.wl(r.a1, m.rl(r.a0));
                    r.a0 += 4;
                    r.a1 += 4;
                }
                n = (n & 0xffff0000) | ((n - 1) & 0xffff);
            } while ((n & 0xffff) != 0xffff);
            if (n < 0x10000)
                break;
            n -= 0x10000;
        }
    }
    while (rest--)
        m.wb(r.a1++, m.rb(r.a0++));
}

// CL_STRNEW: new memory for d1 characters, both lengths, the variable
void strnew(memory &m, regs &r)
{
    u32 b = m.alloc(r.d1 + 9);
    m.wl(b, r.d1);
    m.wl(b + 4, r.d1);
    r.a1 = b + 8;
    m.wl(r.a2, r.a1);
}

// CL_STRMEM: the target's memory for d1 characters: reused, or freed and
// allocated again; a1 = its characters
void strmem(memory &m, regs &r)
{
    u32 old = m.rl(r.a2);
    if (old && r.d1 <= m.rl(old - 8)) {
        r.a1 = old;
        m.wl(old - 4, r.d1);
        return;
    }
    if (old)
        m.free(old - 8);
    strnew(m, r);
}

void asg(memory &m, regs r)
{
    r.d1 = strlen_(m, r.a0);
    strmem(m, r);
    copy(m, r, r.d1, false);
    m.wb(r.a1, 0);
}

// the two parts behind each other to a1, then the 0
void parts(memory &m, regs &r, u32 second)
{
    copy(m, r, strlen_(m, r.a0), false);
    r.a0 = second;
    if (second)
        copy(m, r, m.rl(second - 4), r.a1 & 1);
    m.wb(r.a1, 0);
}

void cat2(memory &m, regs r)
{
    u32 second = r.a1;
    r.d1 = strlen_(m, r.a1) + strlen_(m, r.a0);
    strmem(m, r);
    parts(m, r, second);
}

void catn(memory &m, regs r)
{
    u32 old = m.rl(r.a2), second = r.a1;
    r.d1 = strlen_(m, r.a1) + strlen_(m, r.a0);
    strnew(m, r);
    parts(m, r, second);
    if (old)
        m.free(old - 8);
}

// strcmpl: a0/d0 the left string, a1 the right one's characters
int cmpl(memory &m, regs r)
{
    r.d1 = strlen_(m, r.a1) - r.d0;                 // right - left
    if ((int32_t)r.d1 < 0)
        r.d0 += r.d1;                               // the shorter one
    for (; r.d0; r.d0--) {
        uint8_t a = m.rb(r.a0++), b = m.rb(r.a1++);
        if (a != b)
            return a > b ? 1 : -1;
    }
    r.d1 = 0 - r.d1;                                // neg.l, tst.l
    return r.d1 == 0 ? 0 : (int32_t)r.d1 < 0 ? -1 : 1;
}
int cmph(memory &m, regs r)
{
    r.d0 = strlen_(m, r.a0);
    return cmpl(m, r);
}

// ------------------------------------------------------------- the cases

// n characters, all byte values from the start value on (with 0 and $80-)
std::string chars(u32 n, u32 from)
{
    std::string s;
    for (u32 i = 0; i < n; i++)
        s += (char)(uint8_t)(from + i * 37);
    return s;
}

constexpr u32 NOMEM = ~0u;                          // never assigned
const u32 lens[] = {NOMEM, 0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 33};

u32 operand(memory &m, u32 len, u32 from)
{
    return len == NOMEM ? 0 : make(m, chars(len, from), len);
}

struct result {
    std::string text;
    u32 allocated, live;
    int allocs, frees;
    bool fault;
    bool operator==(const result &) const = default;
};

result state(memory &m, u32 var)
{
    result r;
    u32 p = m.rl(var);
    r.text = text(m, p);
    r.allocated = m.rl(p - 8);
    if (m.rb(p + (u32)r.text.size()) != 0)
        m.fault = true;
    r.live = (u32)m.live();
    r.allocs = m.allocs;
    r.frees = m.frees;
    r.fault = m.fault;
    return r;
}

// one assignment of one or two parts: `op` (a model) against the general
// path; `alias` 1: the first part is the target, 2: the second, 3: both.
// Checks the operands that are not the target, too.
enum class rule { reuse, always };
bool same(void (*op)(memory &, regs), rule how, int nparts, u32 target, u32 room, u32 l0, u32 l1, int alias)
{
    result res[2];
    for (int general = 0; general < 2; general++) {
        memory m;
        regs r;
        u32 var = m.alloc(4);
        u32 t = target == NOMEM ? 0 : make(m, chars(target, 200), target + room);
        m.wl(var, t);
        r.a2 = var;
        r.a0 = alias & 1 ? t : operand(m, l0, 1);
        if (nparts == 2)
            r.a1 = alias & 2 ? t : operand(m, l1, 90);
        std::string s0 = text(m, r.a0), s1 = text(m, r.a1);
        u32 work = m.alloc((u32)(s0.size() + s1.size()) + 1), a3 = work;
        m.allocs = m.frees = 0;
        if (general) {
            u32 len = copstring(m, r.a0, a3);
            if (nparts == 2)
                len += copstring(m, r.a1, a3);
            stringass(m, var, work, len);
        } else
            op(m, r);
        res[general] = state(m, var);
        if (res[general].text != s0 + s1)
            return false;
        if (!(alias & 1) && text(m, r.a0) != s0)
            return false;
        if (nparts == 2 && !(alias & 2) && text(m, r.a1) != s1)
            return false;
        if (m.fault)
            return false;
    }
    if (how == rule::always) {
        // its own allocation: always one, the old memory freed
        if (res[0].allocs != 1 || res[0].frees != (target != NOMEM)
            || res[0].allocated != res[0].text.size())
            return false;
        res[0].allocs = res[1].allocs;
        res[0].frees = res[1].frees;
        res[0].allocated = res[1].allocated;
    }
    return res[0] == res[1];
}

} // namespace

TEST_CASE("assign: the general path's target for every length", "[strdirect]")
{
    for (u32 t : lens)
        for (u32 room : {0u, 1u, 6u})
            for (u32 l : lens) {
                CAPTURE(t, room, l);
                CHECK(same(asg, rule::reuse, 1, t, room, l, 0, 0));
            }
    // around the allocated length
    for (u32 l = 18; l <= 25; l++)
        CHECK(same(asg, rule::reuse, 1, 10, 12, l, 0, 0));
}

TEST_CASE("assign: a source in the target's own memory", "[strdirect]")
{
    for (u32 t : lens)
        for (u32 room : {0u, 5u})
            CHECK(same(asg, rule::reuse, 1, t, room, 0, 0, 1));
}

TEST_CASE("concat2: the general path's target for every pair of lengths", "[strdirect]")
{
    for (u32 t : {NOMEM, 0u, 1u, 9u, 16u, 40u})
        for (u32 room : {0u, 3u})
            for (u32 a : lens)
                for (u32 b : lens) {
                    CAPTURE(t, room, a, b);
                    CHECK(same(cat2, rule::reuse, 2, t, room, a, b, 0));
                }
}

TEST_CASE("concat2 with new memory: also with the target as an operand", "[strdirect]")
{
    for (u32 t : lens)
        for (u32 room : {0u, 3u, 40u})
            for (u32 a : lens)
                for (int alias = 0; alias < 4; alias++) {
                    CAPTURE(t, room, a, alias);
                    CHECK(same(catn, rule::always, 2, t, room, a, a == NOMEM ? 4 : a + 1, alias));
                    CHECK(same(catn, rule::always, 2, t, room, 6, a, alias));
                }
}

// what the always-allocating entry is for; it also shows that the checks
// above see a string read after it was overwritten or freed
TEST_CASE("concat2 that reuses the memory is wrong for the target as an operand", "[strdirect]")
{
    CHECK_FALSE(same(cat2, rule::reuse, 2, 5, 20, 7, 0, 2));    // x$+a$, fits
    CHECK_FALSE(same(cat2, rule::reuse, 2, 5, 0, 7, 0, 2));     // does not fit
    CHECK_FALSE(same(cat2, rule::reuse, 2, 5, 0, 0, 7, 1));     // a$+x$
}

TEST_CASE("more than 64K longs", "[strdirect]")
{
    CHECK(same(asg, rule::reuse, 1, 3, 0, 0x40000, 0, 0));
    CHECK(same(asg, rule::reuse, 1, NOMEM, 0, 0x40007, 0, 0));
    CHECK(same(cat2, rule::reuse, 2, NOMEM, 0, 3, 0x40006, 0));
    CHECK(same(catn, rule::always, 2, 0x40005, 0, 1, 0, 2));
}

TEST_CASE("compare: strcomp's result", "[strdirect]")
{
    using namespace std::string_literals;
    const std::vector<std::string> s = {
        ""s, "a"s, "b"s, "ab"s, "abc"s, "abd"s, "abc\0"s, "ABC"s, "\xff"s, "\x80"s, "\x7f"s,
        "a\0b"s, "a\0c"s, "hello world"s, "hello worle"s, "hello"s, "\xff\xff"s, "\0"s,
    };
    auto check = [](const std::string &x, const std::string &y) {
        memory m;
        regs r;
        u32 work = m.alloc((u32)x.size() + 2);
        r.a0 = make(m, x, (u32)x.size());
        r.a1 = make(m, y, (u32)y.size());
        bool ok = cmph(m, r) == strcomp(x, y);
        // the left string in the work area, at an odd address
        for (size_t i = 0; i < x.size(); i++)
            m.wb(work + 1 + (u32)i, (uint8_t)x[i]);
        r.a0 = work + 1;
        r.d0 = (u32)x.size();
        return ok && cmpl(m, r) == strcomp(x, y) && !m.fault;
    };

    for (const std::string &x : s)
        for (const std::string &y : s)
            CHECK(check(x, y));
    // more than 64K characters: equal, a prefix, a difference at the end
    std::string l = chars(70000, 3), d = l;
    d[69999] ^= (char)0x80;
    CHECK(check(l, l));
    CHECK(check(l, chars(70001, 3)));
    CHECK(check(chars(65536, 3), l));
    CHECK(check(l, d));
    CHECK(check(d, l));
}

TEST_CASE("compare: a string that was never assigned is empty", "[strdirect]")
{
    memory m;
    regs r;
    u32 a = make(m, "a", 1), empty = make(m, "", 0);
    auto cmp = [&](u32 x, u32 y) {
        r.a0 = x;
        r.a1 = y;
        return cmph(m, r);
    };
    CHECK(cmp(0, 0) == 0);
    CHECK(cmp(0, empty) == 0);
    CHECK(cmp(empty, 0) == 0);
    CHECK(cmp(0, a) == -1);
    CHECK(cmp(a, 0) == 1);
    CHECK_FALSE(m.fault);
}
