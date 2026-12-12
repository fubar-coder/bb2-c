// test_libent - the entry table of a library (programs/blitz2/src/libent.c,
// change acidlibs-on-demand, design D14).
//
// [files]: every library of the files of LIBENT_FILES (the built acidlibs
// and deflibs; the registration in programs/blitz2/CMakeLists.txt), its
// header compacted as the loader does: the table built from it holds the
// file's word at each of its offsets, and every read of 2 or 4 bytes the
// readers make at a routine of a sub record (a model of tokecode, doajsr2
// and ajsruse here, apart from the module: Amiga and Blitz mode, the
// inline code) is answered from the table with the file's bytes.  The
// figures of each file (routines, plain routines, $A000 and $A001
// prefixes, inline code, the table's bytes) are printed.
// The tokejsr table of each library (design D15), built from the header
// compacted and from the header as in the file (helptexts=keep): its
// entries are the distinct (form, token, error check area) of the token
// calls uselib3a and handlejsrs find in the image, in the order of their
// first relocation, and the calls it gives with and without runtime error
// checking are those of the image, each (form, token) once in the order
// of its first call; tables changed on purpose (a flag, a token, an entry
// left out, one doubled, no table) must differ.  Its figures are printed.
// [synthetic]: a small library built here: a plain routine, $A000 and
// $A001 prefixes, a cycle, a way out of the code, a work area too small.
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <set>
#include <snitch/snitch.hpp>
#include "libfiles.h"
extern "C" {
#include "libent.h"
#include "libhdr.h"
}

using namespace libfiles;

namespace {

// the reads of the model of the readers at the routine s: (offset,
// length) of each read of the code
struct reads {
    std::vector<std::pair<uint32_t, uint32_t>> r;
    unsigned a000 = 0, a001 = 0, body = 0;
    bool plain = true;
};

// doajsr2 in Amiga mode (blitz 0) or Blitz mode (blitz 1); ajsruse reads
// the same without the inline code, tokecode the first word
void model(const bytes &h, uint32_t cs, uint32_t s, bool blitz, reads &rd)
{
    uint32_t off = s;
    uint16_t len = 0;

    for (int depth = 0; depth < 16; depth++) {
        if (off < cs || off + 2 > h.size() || (off & 1))
            return;
        rd.r.emplace_back(off, 2);
        uint16_t w = be16(h.data() + off);
        if ((w >> 8) != 0xa0) {
            if (len) {
                int32_t end = (int32_t)off + (int16_t)len;
                uint32_t o = off;
                do {
                    if (o != off)
                        rd.r.emplace_back(o, 2);
                    rd.body += 2;
                    o += 2;
                } while ((int32_t)o < end);
            }
            return;
        }
        rd.plain = false;
        if ((w & 0xff) != 1) {
            rd.a000++;
            rd.r.emplace_back(off + 2, 2);
            len = be16(h.data() + off + 2);
            off += 4;
            continue;
        }
        rd.a001++;
        if (blitz) {
            rd.r.emplace_back(off + 2, 4);
            off = be32(h.data() + off + 2);
        } else {
            off += 6;
        }
    }
}

// the table of hunk h (header hdrlen bytes in front, code from cs on)
bytes table(const bytes &h, uint32_t hdrlen, uint32_t cs, uint32_t *n)
{
    std::vector<uint32_t> work(LIBENT_WORK(hdrlen));
    uint32_t size = 0;
    *n = libent_build(h.data(), (uint32_t)h.size(), hdrlen, cs, work.data(), (uint32_t)work.size(), &size);
    bytes t(size);
    if (size)
        libent_write(h.data(), cs, work.data(), *n, t.data());
    return t;
}

// the figures of the libraries whose code is read from the file (not
// LIBF_CONSTOK: resident, the loader builds no table for them)
struct figures {
    unsigned libs = 0, constok = 0, tables = 0, routines = 0, plain = 0, a000 = 0, a001 = 0, words = 0;
    uint64_t body = 0, bytes = 0;
    unsigned toklibs = 0, tokjsrs = 0, tokents = 0, toknone = 0;
    uint64_t tokbytes = 0;
};

// ------------------------------------------------------ the tokejsr table

// a token call: the form (bit 14 Blitz mode), the token, in the error
// check area
struct tcall {
    uint16_t form, tok;
    bool err;
    bool operator==(const tcall &) const = default;
};

// the token calls of the image as uselib3a and handlejsrs find them: the
// relocations in order, the word at each (relocw: 0 below the code start
// of a compacted header (hdrlen != cs), else the header's or the code's),
// negative: a tokejsr, its form and the token behind it; in the error
// check area from errchkoff on
std::vector<tcall> imagecalls(const bytes &h, const bytes &rel, uint32_t cs, uint32_t hdrlen)
{
    std::vector<tcall> r;
    uint32_t errchk = be32(h.data() + 44);
    for (size_t i = 0; i < rel.size(); i += 4) {
        uint32_t off = be32(rel.data() + i);
        uint16_t w = off < cs && hdrlen != cs ? 0 : be16(h.data() + off);
        if (!(w & 0x8000))
            continue;
        r.push_back({ (uint16_t)(w & 0x7fff), be16(h.data() + off + 2), errchk && off >= errchk });
    }
    return r;
}

// the entries of a tokejsr table; *none: LIBTOK_NONE
std::vector<tcall> tabcalls(const bytes &t, bool *none)
{
    std::vector<tcall> r;
    uint32_t n = libtok_count(t.data());
    *none = n == LIBTOK_NONE;
    if (*none)
        return r;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *q = t.data() + 2 + 4 * i;
        r.push_back({ (uint16_t)(be16(q) & 0x7fff), be16(q + 2), (be16(q) & 0x8000) != 0 });
    }
    return r;
}

// each (form, token[, flag]) once, in the order of its first one; with
// debugga false those of the error check area left out (handlejsrs)
std::vector<tcall> firsts(const std::vector<tcall> &c, bool flag, bool debugga)
{
    std::vector<tcall> r;
    for (tcall x : c) {
        if (x.err && !debugga)
            continue;
        if (!flag)
            x.err = false;
        if (std::find(r.begin(), r.end(), x) == r.end())
            r.push_back(x);
    }
    return r;
}

// no table: a header not compacted with a relocation whose word in
// memory may differ from the file's (negative in the file; a field of the
// structure the compiler sets, all but initsub, finitsub and errchkoff;
// the max-info block's varoff and maximum)
bool tokrefused(const bytes &h, const bytes &rel, uint32_t cs, uint32_t hdrlen)
{
    if (hdrlen != cs)
        return false;
    for (size_t i = 0; i < rel.size(); i += 4) {
        uint32_t off = be32(rel.data() + i);
        if (off >= cs)
            continue;
        if (be16(h.data() + off) & 0x8000)
            return true;
        if (off < 48 ? off != 22 && off != 28 && off != 44 : off + 6 >= cs)
            return true;
    }
    return false;
}

// the table t of the library (header h, relocations rel) gives what the
// image gives; a table with LIBTOK_NONE exactly where the loader must
// read the code (tokrefused)
bool tokmatch(const bytes &t, const bytes &h, const bytes &rel, uint32_t cs, uint32_t hdrlen)
{
    bool none = false;
    std::vector<tcall> tc = tabcalls(t, &none), ic = imagecalls(h, rel, cs, hdrlen);
    if (t.size() != libtok_size(t.data()))
        return false;
    if (none != tokrefused(h, rel, cs, hdrlen))
        return false;
    if (none)
        return true;
    if (tc != firsts(ic, true, true))
        return false;
    for (bool debugga : { false, true })
        if (firsts(tc, false, debugga) != firsts(ic, false, debugga))
            return false;
    return true;
}

bytes toktable(const bytes &h, const bytes &rel, uint32_t cs, uint32_t hdrlen)
{
    uint32_t nrel = (uint32_t)rel.size() / 4;
    uint32_t size = libtok_build(h.data(), (uint32_t)h.size(), hdrlen, cs, rel.data(), nrel, nullptr);
    bytes t(size, 0xee);
    CHECK(libtok_build(h.data(), (uint32_t)h.size(), hdrlen, cs, rel.data(), nrel, t.data()) == size);
    return t;
}

void checktok(const bytes &h, const bytes &ch, const bytes &rel, uint32_t cs, uint32_t hdrlen, figures &fg)
{
    bytes t = toktable(ch, rel, cs, hdrlen);
    CHECK(tokmatch(t, ch, rel, cs, hdrlen));
    bytes tf = toktable(h, rel, cs, cs);  // the header as in the file
    CHECK(tokmatch(tf, h, rel, cs, cs));
    bool none = false;
    tabcalls(t, &none);
    fg.tokbytes += t.size();
    fg.toknone += none;
    fg.tokjsrs += (unsigned)imagecalls(ch, rel, cs, hdrlen).size();
    uint32_t n = libtok_count(t.data());
    if (none || !n)
        return;
    fg.toklibs++;
    fg.tokents += n;
    // the twins: tables changed on purpose differ
    auto broken = [&](auto change) {
        bytes b = t;
        change(b);
        CHECK(!tokmatch(b, ch, rel, cs, hdrlen));
    };
    broken([](bytes &b) { b[2] ^= 0x80; });                     // the flag of the first
    broken([](bytes &b) { b[5] ^= 0x01; });                     // its token
    broken([](bytes &b) { b[3] ^= 0x01; });                     // its form
    broken([&](bytes &b) {                                      // the last left out
        put16(b.data(), n - 1);
        b.resize(b.size() - 4);
    });
    broken([&](bytes &b) {                                      // the first doubled
        put16(b.data(), n + 1);
        b.insert(b.end(), b.begin() + 2, b.begin() + 6);
    });
    broken([](bytes &b) {                                       // no table
        put16(b.data(), LIBTOK_NONE);
        b.resize(2);
    });
}

void checklib2(const bytes &h, const bytes &img, const libhdr_file &f, uint32_t cs, figures &fg);

void checklib(const std::string &name, const bytes &img, figures &fg)
{
    libhdr_file f{};
    libhdr_info info{};
    INFO(name);
    REQUIRE(libhdr_split(img.data(), (uint32_t)img.size(), &f) == 0);
    bytes h(img.begin() + f.hunk, img.begin() + f.hunk + f.hunklen);
    REQUIRE(libhdr_walk(h.data(), (uint32_t)h.size(), &info) == 0);
    const uint32_t cs = info.codestart;
    figures none;
    if (be16(h.data() + 12) & 0x4000) { // LIBF_CONSTOK: checked, not counted
        fg.constok++;
        checklib2(h, img, f, cs, none);
    } else {
        fg.libs++;
        checklib2(h, img, f, cs, fg);
    }
}

void checklib2(const bytes &h, const bytes &img, const libhdr_file &f, uint32_t cs, figures &fg)
{
    // the routines of the sub records, from the header as in the file
    std::set<uint32_t> routines;
    {
        struct ctx {
            const bytes *h;
            uint32_t cs;
            std::set<uint32_t> *r;
        } c{ &h, cs, &routines };
        uint32_t p = LIBHDR_STRUCT;
        libhdr_ent e{};
        while (libhdr_next(h.data(), cs, &p, &e,
                           [](void *x, uint32_t pos) {
                               auto *cx = static_cast<ctx *>(x);
                               for (uint32_t k = 0; k < 12; k += 4) {
                                   uint32_t v = be32(cx->h->data() + pos + k) & ~1u;
                                   if (v >= cx->cs && v + 2 <= cx->h->size())
                                       cx->r->insert(v);
                               }
                           },
                           &c) > 0)
            ;
    }

    // the header compacted as the loader does it (the code stays)
    bytes ch = h, rel;
    for (uint32_t i = 0; i < f.nrelocs; i++)
        for (int k = 0; k < 4; k++)
            rel.push_back(img[f.relocs + 4 * i + k]);
    std::vector<uint32_t> cwork(LIBHDR_WORK(cs));
    uint32_t hdrlen = libhdr_compact(ch.data(), (uint32_t)ch.size(), rel.data(), f.nrelocs, 1, cwork.data(),
                                     (uint32_t)cwork.size());
    if (!hdrlen)
        hdrlen = cs;
    checktok(h, ch, rel, cs, hdrlen, fg);
    uint32_t n = 0, n2 = 0;
    bytes t = table(ch, hdrlen, cs, &n);
    bytes t2 = table(h, cs, cs, &n2);
    CHECK(t == t2);                     // the same from the header as in the file
    if (routines.empty()) {
        CHECK(t.empty());
        return;
    }
    REQUIRE(!t.empty());
    fg.tables++;
    fg.words += n;
    fg.bytes += t.size();
    CHECK(((uint32_t)t[0] << 8 | t[1]) == n);

    // every word of the table is the file's
    {
        const uint8_t *q = t.data() + 2;
        uint32_t o = cs;
        for (uint32_t i = 0; i < n; i++) {
            if (*q) {
                o += (uint32_t)*q++ << 1;
            } else {
                o = (uint32_t)q[1] << 8 | q[2];
                q += 3;
            }
            REQUIRE(o + 2 <= h.size());
            CHECK(q[0] == h[o]);
            CHECK(q[1] == h[o + 1]);
            q += 2;
        }
        CHECK((uint32_t)(q - t.data()) <= t.size());
    }
    // every read of the readers from the table, the file's bytes
    for (uint32_t s : routines) {
        reads am, bm;
        model(h, cs, s, false, am);
        model(h, cs, s, true, bm);
        fg.routines++;
        fg.plain += am.plain;
        fg.a000 += am.a000;
        fg.a001 += am.a001;
        fg.body += am.body;
        for (const reads *rd : { &am, &bm })
            for (auto [off, len] : rd->r) {
                uint8_t buf[4] = { 0xee, 0xee, 0xee, 0xee };
                if (!libent_get(t.data(), cs, off, buf, len)) {
                    FAIL_CHECK("read " + std::to_string(off) + "+" + std::to_string(len) + " of the routine "
                               + std::to_string(s) + " not in the table");
                    continue;
                }
                CHECK(std::memcmp(buf, h.data() + off, len) == 0);
            }
    }
    // what it does not hold: a word in front of the code, an odd offset,
    // 0 bytes, a word behind the last
    uint8_t buf[4];
    CHECK(!libent_get(t.data(), cs, cs - 2, buf, 2));
    CHECK(!libent_get(t.data(), cs, *routines.begin() + 1, buf, 2));
    CHECK(!libent_get(t.data(), cs, *routines.begin(), buf, 0));
    CHECK(!libent_get(t.data(), cs, (uint32_t)h.size(), buf, 2));
}

} // namespace

TEST_CASE("libent: the built libraries", "[files]")
{
    auto list = files("LIBENT_FILES");
    REQUIRE(!list.empty());
    for (const auto &path : list) {
        bytes f = readfile(path);
        std::vector<bytes> imgs;
        INFO(path);
        REQUIRE(images(f, imgs));
        figures fg;
        for (size_t i = 0; i < imgs.size(); i++)
            checklib(path + " #" + std::to_string(i), imgs[i], fg);
        std::printf("%s: %u libraries without LIBF_CONSTOK (%u with), %u with a table; %u routines, %u plain, "
                    "%u $A000 and %u $A001 prefixes (Amiga mode), %llu bytes of inline code; %u words in the "
                    "tables, %llu bytes\n",
                    path.c_str(), fg.libs, fg.constok, fg.tables, fg.routines, fg.plain, fg.a000, fg.a001,
                    (unsigned long long)fg.body, fg.words, (unsigned long long)fg.bytes);
        std::printf("%s: tokejsr tables: %u tokejsr relocations, %u libraries with entries, %u entries, %u "
                    "without a table, %llu bytes\n",
                    path.c_str(), fg.tokjsrs, fg.toklibs, fg.tokents, fg.toknone, (unsigned long long)fg.tokbytes);
    }
}

// ------------------------------------------------------- a synthetic library

namespace {

void w16(bytes &b, uint32_t v)
{
    b.push_back((uint8_t)(v >> 8));
    b.push_back((uint8_t)v);
}

void w32(bytes &b, uint32_t v)
{
    w16(b, v >> 16);
    w16(b, v);
}

// a header with one sub entry per routine (kind 0, no registers, the sub
// record: before 0, the routine, after 0), the end word, max-info 0; then
// the code
struct synth {
    bytes h;
    uint32_t cs;
};

synth makesynth(const std::vector<uint32_t> &routines, const bytes &code)
{
    synth s;
    bytes &b = s.h;
    b.assign(LIBHDR_STRUCT, 0);
    std::vector<size_t> at;
    for (size_t i = 0; i < routines.size(); i++) {
        w16(b, 0), w32(b, 0), w16(b, 0);
        at.push_back(b.size() + 4);
        w32(b, 0), w32(b, 0), w32(b, 0);
    }
    w16(b, 0xffff);
    w32(b, 0);
    s.cs = (uint32_t)b.size();
    for (size_t i = 0; i < routines.size(); i++)
        put32(b.data() + at[i], s.cs + routines[i]);
    b.insert(b.end(), code.begin(), code.end());
    return s;
}

} // namespace

TEST_CASE("libent: a synthetic library", "[synthetic]")
{
    // code offsets from the code start:
    //  0: plain routine (moveq, rts)
    //  4: $A000 4, inline code of 4 bytes (two words)
    // 12: $A001 -> 24 (Blitz mode), Amiga mode behind: $A000 2, one word
    // 24: $A000 6 then a plain word: inline code of 6 bytes
    // 34: $A001 -> 34 (a cycle)
    // 40: $A001 -> 0x7000 (out of the code), Amiga mode: plain word
    bytes code;
    w16(code, 0x7000), w16(code, 0x4e75);
    w16(code, 0xa000), w16(code, 4), w16(code, 0x1111), w16(code, 0x2222);
    w16(code, 0xa001), w32(code, 0), w16(code, 0xa000), w16(code, 2), w16(code, 0x3333);
    w16(code, 0xa000), w16(code, 6), w16(code, 0x4444), w16(code, 0x5555), w16(code, 0x6666);
    w16(code, 0xa001), w32(code, 0);
    w16(code, 0xa001), w32(code, 0x7000), w16(code, 0x7777);
    w16(code, 0x4e75);
    synth s = makesynth({ 0, 4, 12, 34, 40, 4 }, code);
    const uint32_t cs = s.cs;
    put32(s.h.data() + cs + 14, cs + 24);
    put32(s.h.data() + cs + 36, cs + 34);
    REQUIRE(be16(s.h.data() + cs + 46) == 0x7777);

    uint32_t n = 0;
    bytes t = table(s.h, cs, cs, &n);
    REQUIRE(!t.empty());
    std::set<uint32_t> want;
    for (uint32_t o : { 0u, 4u, 6u, 8u, 10u, 12u, 14u, 16u, 18u, 20u, 22u, 24u, 26u, 28u, 30u, 32u, 34u, 36u, 38u,
                        40u, 42u, 44u, 46u })
        want.insert(cs + o);
    CHECK(n == want.size());
    uint8_t buf[4];
    for (uint32_t o = cs; o < s.h.size(); o += 2) {
        bool in = libent_get(t.data(), cs, o, buf, 2);
        INFO(o - cs);
        CHECK(in == (want.count(o) == 1));
        if (in)
            CHECK(std::memcmp(buf, s.h.data() + o, 2) == 0);
    }
    REQUIRE(libent_get(t.data(), cs, cs + 14, buf, 4));
    CHECK(be32(buf) == cs + 24);
    CHECK(!libent_get(t.data(), cs, cs + 46, buf, 4)); // 48 is not read
    CHECK(!libent_get(t.data(), cs, cs + 5, buf, 2));
    CHECK(!libent_get(t.data(), cs, cs + 4, buf, 3));

    SECTION("a work area too small: no table")
    {
        std::vector<uint32_t> work(8);
        uint32_t size = 1;
        CHECK(libent_build(s.h.data(), (uint32_t)s.h.size(), cs, cs, work.data(), (uint32_t)work.size(), &size)
              == 0);
        CHECK(size == 0);
    }
    SECTION("no routine: no table")
    {
        synth e = makesynth({}, code);
        uint32_t m = 7;
        CHECK(table(e.h, e.cs, e.cs, &m).empty());
        CHECK(m == 0);
    }
    SECTION("a broken header: no table")
    {
        uint32_t m = 0;
        CHECK(table(s.h, LIBHDR_STRUCT + 10, cs, &m).empty());
    }
    SECTION("offsets far apart: items with the offset")
    {
        bytes far = code;
        far.resize(4000, 0);
        w16(far, 0x4e75);
        synth fs = makesynth({ 0, 4000, 3000 }, far);
        uint32_t m = 0;
        bytes ft = table(fs.h, fs.cs, fs.cs, &m);
        REQUIRE(m == 3);
        for (uint32_t o : { 0u, 3000u, 4000u }) {
            REQUIRE(libent_get(ft.data(), fs.cs, fs.cs + o, buf, 2));
            CHECK(std::memcmp(buf, fs.h.data() + fs.cs + o, 2) == 0);
        }
    }
}

// --------------------------------------------- a synthetic tokejsr table

TEST_CASE("libtok: a synthetic library", "[synthetic]")
{
    // code offsets from the code start: a plain routine, then six longs
    // (relocation sites): tokejsrs (form | $8000, token) and plain offsets;
    // the error check area from 16 on
    bytes code;
    w16(code, 0x7000), w16(code, 0x4e75);
    w16(code, 0x8001), w16(code, 0x0123);   //  4: form 1, token $123
    w16(code, 0x0000), w16(code, 0x0010);   //  8: a plain offset
    w16(code, 0xc002), w16(code, 0x0456);   // 12: form 2 Blitz mode, token $456
    w16(code, 0x8001), w16(code, 0x0123);   // 16: form 1, token $123, error area
    w16(code, 0x8003), w16(code, 0x0789);   // 20: form 3, token $789, error area
    w16(code, 0x8001), w16(code, 0x0123);   // 24: form 1, token $123, error area
    synth s = makesynth({ 0 }, code);
    const uint32_t cs = s.cs;
    put32(s.h.data() + 44, cs + 16);        // errchkoff
    bytes rel;
    for (uint32_t o : { 24u, 4u, 8u, 12u, 4u, 16u, 20u })
        w32(rel, cs + o);
    w32(rel, 22);                           // a header relocation (finitsub)

    bytes t = toktable(s.h, rel, cs, LIBHDR_STRUCT);   // as compacted
    REQUIRE(libtok_count(t.data()) == 4);
    CHECK(t.size() == 2 + 4 * 4);
    bool none = true;
    CHECK(tabcalls(t, &none)
          == std::vector<tcall>{ { 1, 0x123, true }, { 1, 0x123, false }, { 0x4002, 0x456, false },
                                 { 3, 0x789, true } });
    CHECK(!none);
    CHECK(tokmatch(t, s.h, rel, cs, LIBHDR_STRUCT));
    bytes tf = toktable(s.h, rel, cs, cs);  // not compacted: finitsub taken
    CHECK(tf == t);
    CHECK(tokmatch(tf, s.h, rel, cs, cs));

    SECTION("not compacted, a relocation of a field the compiler sets: no table")
    {
        for (uint32_t off : { 10u, 40u, cs - 6 }) {
            bytes r = rel;
            w32(r, off);
            bytes tn = toktable(s.h, r, cs, cs);
            INFO(off);
            CHECK(libtok_count(tn.data()) == LIBTOK_NONE);
            CHECK(tn.size() == 2);
            CHECK(tokmatch(tn, s.h, r, cs, cs));
            // compacted, the same relocation is not read
            CHECK(libtok_count(toktable(s.h, r, cs, LIBHDR_STRUCT).data()) == 4);
        }
    }
    SECTION("not compacted, a negative word in the header: no table")
    {
        bytes h = s.h;
        put16(h.data() + 22, 0x8000);
        CHECK(libtok_count(toktable(h, rel, cs, cs).data()) == LIBTOK_NONE);
    }
    SECTION("no tokejsr: no entry")
    {
        bytes r;
        w32(r, cs + 8);
        bytes te = toktable(s.h, r, cs, LIBHDR_STRUCT);
        CHECK(libtok_count(te.data()) == 0);
        CHECK(te.size() == 2);
        CHECK(tokmatch(te, s.h, r, cs, LIBHDR_STRUCT));
    }
    SECTION("more than 64 entries: the doubles found all the same")
    {
        bytes c;
        w16(c, 0x7000), w16(c, 0x4e75);
        for (uint32_t k = 0; k < 80; k++)
            w16(c, 0x8000 | (k & 7)), w16(c, 0x100 + k / 2);  // 40 tokens, 8 forms
        synth m = makesynth({ 0 }, c);
        bytes r;
        for (int round = 0; round < 2; round++)
            for (uint32_t k = 0; k < 80; k++)
                w32(r, m.cs + 4 + 4 * ((k * 7) % 80));
        bytes tm = toktable(m.h, r, m.cs, LIBHDR_STRUCT);
        CHECK(libtok_count(tm.data()) == 80);
        CHECK(tokmatch(tm, m.h, r, m.cs, LIBHDR_STRUCT));
    }
    SECTION("broken tables differ")
    {
        bytes b = t;
        b[2] ^= 0x80;
        CHECK(!tokmatch(b, s.h, rel, cs, LIBHDR_STRUCT));
        b = t;
        put16(b.data(), 3);
        b.resize(b.size() - 4);
        CHECK(!tokmatch(b, s.h, rel, cs, LIBHDR_STRUCT));
    }
}
