// test_libcode - a library's code read back from its copy in the library
// area (programs/blitz2/src/libcode.c, change acidlibs-on-demand, design
// D3 (a)).
//
// The copy is made as uselib3a (src/asmlibs.c) makes it: word by word from
// the code start into a library area of a given size (when it runs full,
// nomemleft and no relocation applied), up to the error check area without
// runtime error checking; the relocations in file order, without those of
// the error check area then, each through addoff2, which may run out of
// memory (nomemleft: that one and the rest not applied).  Read back at
// every even offset of the code (1, 2 and 4 bytes, and the inline code of
// each $A000 prefix) it must give the file's bytes, the fallback reader
// used only for bytes that were not copied.
// [files]: every library of LIBCODE_FILES (the built acidlibs; the
// registration in programs/blitz2/CMakeLists.txt) with runtime error
// checking on and off, a full and a cut library area and a relocation
// series cut by nomemleft.  Without the list of applied relocations the
// read must differ (the test sees an undone relocation).
// [synthetic]: a small code block, and a fallback that fails.
#include <cstdio>
#include <cstring>
#include <snitch/snitch.hpp>
#include "libfiles.h"
extern "C" {
#include "libcode.h"
#include "libhdr.h"
}

using namespace libfiles;

namespace {

// the copy of one library, as uselib3a makes it
struct copy {
    bytes area;
    uint32_t outaddr = 0;
    uint32_t copyend = 0;
    std::vector<uint32_t> applied;
    bool full = false;                  // the library area ran full
};

// h: the hunk, cs: the code start, debugga: runtime error checking,
// areasize: bytes left in the library area, addoffs: addoff2 calls before
// it runs out of memory
copy makecopy(const bytes &h, uint32_t cs, const std::vector<uint32_t> &relocs, bool debugga,
              uint32_t areasize, uint32_t addoffs, uint32_t outaddr)
{
    copy c;
    uint32_t errchk = be32(h.data() + 44);
    uint32_t end = (uint32_t)h.size(), p = cs, dest = 0, calls = 0;
    bool nomem = false;

    if (errchk && !debugga)
        end = errchk;
    c.outaddr = outaddr;
    c.area.assign(areasize, 0xa5);
    for (;;) {
        if (dest >= areasize) {
            nomem = true;
            c.full = true;
            break;
        }
        c.area[dest] = p < h.size() ? h[p] : 0;
        c.area[dest + 1] = p + 1 < h.size() ? h[p + 1] : 0;
        p += 2;
        dest += 2;
        if (p >= end)
            break;
    }
    c.copyend = cs + dest;
    for (uint32_t r : relocs) {
        if (errchk && !debugga && r >= errchk)
            continue;
        if (r < cs)
            continue;
        if (++calls > addoffs)
            nomem = true;
        if (nomem)
            continue;
        uint8_t *q = c.area.data() + (r - cs);
        put32(q, be32(q) + outaddr - cs);
        c.applied.push_back(r);
    }
    return c;
}

struct reader {
    const bytes *h;
    uint32_t copystart, copyend;
    unsigned calls = 0, inside = 0;
    bool fail = false;
};

int fallback(void *ctx, uint32_t off, uint8_t *buf, uint32_t len)
{
    auto *r = static_cast<reader *>(ctx);
    r->calls++;
    if (off >= r->copystart && off + len <= r->copyend)
        r->inside++;                    // bytes that were copied
    if (r->fail || off + len > r->h->size())
        return 1;
    std::memcpy(buf, r->h->data() + off, len);
    return 0;
}

// reads every even offset of the code back; the number of reads that
// differ from the file
unsigned readback(const bytes &h, uint32_t cs, const copy &c, reader &rd, bool withrelocs)
{
    libcode lc{};
    unsigned bad = 0;
    uint8_t buf[0x10000];

    lc.copy = c.area.data();
    lc.outaddr = c.outaddr;
    lc.codeoff = cs;
    lc.copyend = c.copyend;
    lc.relocs = withrelocs ? c.applied.data() : nullptr;
    lc.nrelocs = withrelocs ? (uint32_t)c.applied.size() : 0;
    lc.read = fallback;
    lc.ctx = &rd;
    auto one = [&](uint32_t off, uint32_t len) {
        if (off + len > h.size() || len > sizeof buf)
            return;
        if (libcode_read(&lc, off, buf, len) != 0 || std::memcmp(buf, h.data() + off, len) != 0)
            bad++;
    };
    for (uint32_t x = cs; x < h.size(); x += 2) {
        one(x, 1);
        one(x, 2);
        one(x, 4);
        if (x + 4 <= h.size() && h[x] == 0xa0 && h[x + 1] == 0)
            one(x + 4, be16(h.data() + x + 2));
    }
    return bad;
}

struct tally {
    unsigned libs = 0, copies = 0, applied = 0, fallbacks = 0, inlines = 0;
};

void checklib(const std::string &name, const bytes &img, tally &t)
{
    libhdr_file f{};
    INFO(name);
    REQUIRE(libhdr_split(img.data(), (uint32_t)img.size(), &f) == 0);
    bytes h(img.begin() + f.hunk, img.begin() + f.hunk + f.hunklen);
    std::vector<uint32_t> relocs;
    for (uint32_t i = 0; i < f.nrelocs; i++)
        relocs.push_back(be32(img.data() + f.relocs + 4 * i));
    libhdr_info info{};
    REQUIRE(libhdr_walk(h.data(), (uint32_t)h.size(), &info) == 0);
    const uint32_t cs = info.codestart, code = (uint32_t)h.size() - cs;
    t.libs++;
    for (uint32_t x = cs; x + 4 <= h.size(); x += 2)
        if (h[x] == 0xa0 && h[x + 1] == 0)
            t.inlines++;

    struct scenario {
        const char *what;
        bool debugga;
        uint32_t area, addoffs;
    };
    const uint32_t all = 0xffffffff, whole = (code + 3) & ~1u;
    std::vector<scenario> scenarios = {
        { "runtime error checking on", true, whole, all },
        { "runtime error checking off", false, whole, all },
        { "a library area that ends inside the library, error checking on", true, (code / 2) & ~1u, all },
        { "a library area that ends inside the library, error checking off", false, (code / 3) & ~1u, all },
        { "a full library area", true, 0, all },
    };
    // the relocation series cut by nomemleft: after half of them
    for (bool dbg : { true, false }) {
        copy probe = makecopy(h, cs, relocs, dbg, whole, all, 0);
        if (probe.applied.size() >= 2)
            scenarios.push_back({ dbg ? "relocations cut by nomemleft, error checking on"
                                      : "relocations cut by nomemleft, error checking off",
                                  dbg, whole, (uint32_t)probe.applied.size() / 2 });
    }
    for (const auto &s : scenarios) {
        INFO(s.what);
        copy c = makecopy(h, cs, relocs, s.debugga, s.area, s.addoffs, 0x00c01234u);
        reader rd{ &h, cs, c.copyend };
        CHECK(readback(h, cs, c, rd, true) == 0);
        CHECK(rd.inside == 0);          // the fallback only for what was not copied
        if (c.copyend < h.size())
            CHECK(rd.calls > 0);
        if (c.full)
            CHECK(c.applied.empty());
        t.copies++;
        t.applied += (unsigned)c.applied.size();
        t.fallbacks += rd.calls;
        // without the applied relocations: the undone relocation is missed
        if (!c.applied.empty()) {
            reader rd2{ &h, cs, c.copyend };
            CHECK(readback(h, cs, c, rd2, false) > 0);
        }
    }
}

} // namespace

TEST_CASE("libcode: every library of the built acidlibs", "[files]")
{
    auto list = files("LIBCODE_FILES");
    REQUIRE(!list.empty());
    for (const auto &path : list) {
        bytes f = readfile(path);
        std::vector<bytes> imgs;
        INFO(path);
        REQUIRE(images(f, imgs));
        REQUIRE(!imgs.empty());
        tally t;
        for (size_t i = 0; i < imgs.size(); i++)
            checklib(path + " #" + std::to_string(i), imgs[i], t);
        std::printf("%s: %u libraries, %u copies read back, %u relocations undone, %u fallback reads, "
                    "%u inline prefixes\n",
                    path.c_str(), t.libs, t.copies, t.applied, t.fallbacks, t.inlines);
    }
}

TEST_CASE("libcode: a synthetic code block", "[synthetic]")
{
    // 48 bytes in front of the code; the code: an inline prefix, a long
    // relocated twice over (to the code start, to the error area), the
    // error area from 48 + 24 on
    bytes h(48, 0);
    const uint32_t cs = 48, errchk = cs + 24;
    for (uint32_t w : { 0xa000u, 4u, 0x7000u, 0x4e75u, 0x4eb9u, 0u, (uint32_t)cs, 0x4e75u, 0x4eb9u,
                        0u, errchk, 0x4e75u, 0x4eb9u, 0u, (uint32_t)cs + 8, 0x4e75u }) {
        h.push_back((uint8_t)(w >> 8));
        h.push_back((uint8_t)w);
    }
    put32(h.data() + 44, errchk);
    const std::vector<uint32_t> relocs = { cs + 10, cs + 18, errchk + 2 };

    copy c = makecopy(h, cs, relocs, true, 64, 0xffffffff, 0x200000);
    CHECK(c.copyend == h.size());
    CHECK(c.applied == relocs);
    reader rd{ &h, cs, c.copyend };
    CHECK(readback(h, cs, c, rd, true) == 0);
    CHECK(rd.calls == 0);

    copy off = makecopy(h, cs, relocs, false, 64, 0xffffffff, 0x200000);
    CHECK(off.copyend == errchk);
    CHECK(off.applied.size() == 2);
    reader rd2{ &h, cs, off.copyend };
    CHECK(readback(h, cs, off, rd2, true) == 0);
    CHECK(rd2.calls > 0);
    CHECK(rd2.inside == 0);

    // the bytes in front of the code, and a range across both ends
    libcode lc{ off.area.data(), off.outaddr, cs, off.copyend, off.applied.data(),
                (uint32_t)off.applied.size(), fallback, &rd2 };
    uint8_t buf[80];
    REQUIRE(libcode_read(&lc, 0, buf, (uint32_t)h.size()) == 0);
    CHECK(std::memcmp(buf, h.data(), h.size()) == 0);

    // a fallback that fails
    rd2.fail = true;
    CHECK(libcode_read(&lc, errchk, buf, 2) == -1);
    CHECK(libcode_read(&lc, 0, buf, 2) == -1);
    CHECK(libcode_read(&lc, cs, buf, 4) == 0); // in the copy: no fallback
}
