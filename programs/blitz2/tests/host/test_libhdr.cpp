// test_libhdr - the header of a Blitz library (programs/blitz2/src/libhdr.c,
// change acidlibs-on-demand, design D4 and D5): the walk, the compaction
// without help texts and the help lookup.
//
// [files]: every library of the files of LIBHDR_FILES (the built acidlibs,
// deflibs, compilerlib.big, the RWE variants' groups and userlibs; the
// registration in programs/blitz2/CMakeLists.txt).  The compacted header
// walks to the same entries (kinds, forms, names, token count) with empty
// help texts; every other byte of the header is where the compaction's
// map puts it (a map computed here, apart from the module); every mapped
// long points at the same entry or name; every help lookup gives the
// file's text; a header cut anywhere before its code start is refused.
// The figures of each file (design "Context") are printed.
// [synthetic], [broken]: a small library built here, and broken forms of
// it: a header past the hunk end, a relocation outside the hunk, a cut
// relocation block, the fields and relocations the compaction refuses.
// Every compaction here also runs the compaction as it was before task
// 6.6 (libhdr_ref.c, design D13) and checks the same bytes and the same
// result; random changes of every library and of the synthetic one
// ([files], [synthetic]) compare the two on headers they refuse.
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <snitch/snitch.hpp>
#include "libfiles.h"
extern "C" {
#include "libhdr.h"
#include "libhdr_ref.h"
}

using namespace libfiles;

namespace {

// the walk of a header: its entries and sub records
struct walked {
    std::vector<libhdr_ent> ents;
    std::vector<uint32_t> subs;
    libhdr_info info{};
    bool ok = false;
};

void addsub(void *ctx, uint32_t pos)
{
    static_cast<walked *>(ctx)->subs.push_back(pos);
}

walked walk(const uint8_t *h, uint32_t lim)
{
    walked w;
    libhdr_ent e{};
    uint32_t p = LIBHDR_STRUCT;
    int r;

    while ((r = libhdr_next(h, lim, &p, &e, addsub, &w)) > 0)
        w.ents.push_back(e);
    w.ok = r == 0 && libhdr_walk(h, lim, &w.info) == 0;
    return w;
}

// one library: the image's parts
struct library {
    bytes hunk;
    std::vector<uint32_t> relocs;
    bytes relbytes;                     // as in the file
};

bool split(const bytes &img, library &l)
{
    libhdr_file f{};

    if (libhdr_split(img.data(), (uint32_t)img.size(), &f))
        return false;
    l.hunk.assign(img.begin() + f.hunk, img.begin() + f.hunk + f.hunklen);
    l.relbytes.assign(img.begin() + f.relocs, img.begin() + f.relocs + 4 * f.nrelocs);
    for (uint32_t i = 0; i < f.nrelocs; i++)
        l.relocs.push_back(be32(img.data() + f.relocs + 4 * i));
    return true;
}

// a mapped header long (its value below the code start) that overlaps
// another header relocation: the one case the linear compaction refuses
// and the old one compacted (with a result that depends on the order of
// the relocations)
bool overlapping(const uint8_t *h, uint32_t lim, const uint8_t *rel, uint32_t nrel)
{
    libhdr_info info{};
    std::set<uint32_t> hdr, mapped;

    if (libhdr_walk(h, lim, &info))
        return false;
    for (uint32_t i = 0; i < nrel; i++) {
        uint32_t r = be32(rel + 4 * i);
        if (r >= info.codestart || r > lim - 4)
            continue;
        hdr.insert(r);
        if (be32(h + r) < info.codestart)
            mapped.insert(r);
    }
    for (uint32_t r : mapped)
        if (hdr.count(r - 2) || hdr.count(r + 2))
            return true;
    return false;
}

// libhdr_compact with a work area of LIBHDR_WORK(the code start) longs,
// exactly (the sanitizer build sees a write past it); the old compaction
// on a copy gives the same bytes and the same result, except that the new
// one refuses an overlapping mapped long
uint32_t compactboth(uint8_t *h, uint32_t lim, const uint8_t *rel, uint32_t nrel, int apply)
{
    libhdr_info info{};
    uint32_t cs = libhdr_walk(h, lim, &info) ? lim : info.codestart;
    std::vector<uint32_t> work(LIBHDR_WORK(cs));
    const bytes orig(h, h + lim);
    bytes old = orig;
    bool ov = overlapping(h, lim, rel, nrel);
    uint32_t n = libhdr_compact(h, lim, rel, nrel, apply, work.data(), (uint32_t)work.size());
    uint32_t o = libhdr_compact_ref(old.data(), lim, rel, nrel, apply);

    if (ov) {
        CHECK(n == 0);
        CHECK(std::equal(orig.begin(), orig.end(), h));
    } else {
        CHECK(n == o);
        CHECK(std::equal(old.begin(), old.end(), h));
    }
    return n;
}

uint32_t compact(bytes &h, const library &l, int apply)
{
    return compactboth(h.data(), (uint32_t)h.size(), l.relbytes.data(), (uint32_t)l.relocs.size(), apply);
}

// a small deterministic generator (xorshift32)
struct rng {
    uint32_t s;
    uint32_t next()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    uint32_t below(uint32_t n) { return n ? next() % n : 0; }
};

// count random changes of the header h (code start cs) and its
// relocations, each compacted by both functions (compactboth); the
// changes are of the kinds the refusals are about: a relocation added at
// a header long, a header long pointed somewhere in the header (with its
// relocation), a relocation dropped, a byte of the token table changed,
// an odd or a doubled relocation.  The accepted and the refused cases
// into *acc, *ref.
void mutate(const bytes &h, const std::vector<uint32_t> &relocs, uint32_t cs, rng &g, unsigned count,
            unsigned *acc, unsigned *ref)
{
    for (unsigned t = 0; t < count; t++) {
        bytes m = h;
        std::vector<uint32_t> rl = relocs;
        unsigned kinds = 1 + g.below(3);
        for (unsigned k = 0; k < kinds; k++) {
            uint32_t at = (g.below(cs - 4) + 1) & ~1u;
            switch (g.below(7)) {
            case 0:
                rl.push_back(at);
                break;
            case 1:
                put32(m.data() + at, g.below(cs));
                rl.push_back(at);
                break;
            case 2:
                if (!rl.empty())
                    rl.erase(rl.begin() + g.below((uint32_t)rl.size()));
                break;
            case 3:
                m[48 + g.below(cs - 48)] = (uint8_t)g.next();
                break;
            case 4:
                rl.push_back(at | 1);
                break;
            case 5:
                if (!rl.empty())
                    rl.push_back(rl[g.below((uint32_t)rl.size())]);
                break;
            default:
                put32(m.data() + at, g.below(cs) & ~1u);
                if (!rl.empty())
                    rl[g.below((uint32_t)rl.size())] = at;
                break;
            }
        }
        bytes rel;
        for (uint32_t r : rl) {
            rel.push_back((uint8_t)(r >> 24));
            rel.push_back((uint8_t)(r >> 16));
            rel.push_back((uint8_t)(r >> 8));
            rel.push_back((uint8_t)r);
        }
        bytes c = m;
        uint32_t n0 = compactboth(c.data(), (uint32_t)c.size(), rel.data(), (uint32_t)rl.size(), 0);
        uint32_t n1 = compactboth(c.data(), (uint32_t)c.size(), rel.data(), (uint32_t)rl.size(), 1);
        CHECK(n0 == n1);
        (n1 ? *acc : *ref)++;
    }
}

// the figures of one file (design "Context")
struct figures {
    unsigned libs = 0, refused = 0, entries = 0, tokens = 0;
    uint64_t headers = 0, code = 0, relocbytes = 0, helptext = 0, saved = 0;
    uint32_t maxheader = 0, maxcode = 0, maxhelp = 0;
    unsigned hrelocs = 0, subcode = 0, initfinit = 0, initfinitset = 0, initfinithdr = 0, libfin = 0, errarea = 0,
             otherhdr = 0, flags = 0, toentry = 0, toname = 0, tozero = 0, changedacc = 0, changedref = 0;
    std::vector<std::pair<int, uint32_t>> constok; // library number, code bytes
};

// the old offset x on the compacted header (x not in a removed help text)
uint32_t newoff(const walked &w, uint32_t x)
{
    uint32_t d = 0;

    for (const auto &e : w.ents) {
        if (!e.node)
            continue;
        uint32_t ne = (e.help + 2) & ~1u;
        if (e.end <= x)
            d += e.end - ne;
    }
    return x - d;
}

// in a removed help text (the help text's bytes, its NUL and pad)
bool removed(const walked &w, uint32_t x)
{
    for (const auto &e : w.ents)
        if (e.node && x >= e.help && x < e.end)
            return true;
    return false;
}

void checklib(const std::string &name, const bytes &img, figures &fg)
{
    library l;
    INFO(name);
    REQUIRE(split(img, l));
    const bytes &h = l.hunk;
    walked w = walk(h.data(), (uint32_t)h.size());
    REQUIRE(w.ok);
    const uint32_t cs = w.info.codestart;
    REQUIRE(cs <= h.size());
    REQUIRE(w.info.entries == w.ents.size());

    // the figures
    fg.libs++;
    fg.entries += w.info.entries;
    fg.tokens += w.info.tokens;
    fg.headers += cs;
    fg.code += h.size() - cs;
    fg.relocbytes += 4 * l.relocs.size();
    fg.helptext += w.info.helptext;
    fg.maxheader = std::max(fg.maxheader, cs);
    fg.maxcode = std::max(fg.maxcode, (uint32_t)h.size() - cs);
    if (be16(h.data() + 12) & 0x4000)
        fg.constok.emplace_back((int)be16(h.data() + 4), (uint32_t)h.size() - cs);
    std::set<uint32_t> hrel;
    for (uint32_t r : l.relocs)
        if (r < cs)
            hrel.insert(r);
    for (const auto &e : w.ents)
        if (e.node)
            fg.maxhelp = std::max(fg.maxhelp, (uint32_t)strlen((const char *)h.data() + e.help));
    for (uint32_t r : l.relocs) {
        if (r >= cs)
            continue;
        fg.hrelocs++;
        uint32_t v = be32(h.data() + r);
        bool insub = false;
        for (uint32_t s : w.subs)
            insub |= r >= s && r + 4 <= s + 12;
        if (r == LIBHDR_INITSUB || r == LIBHDR_FINITSUB)
            fg.initfinit++;
        else if (w.info.libfin && r >= w.info.libfin && r < w.info.libfin + 20)
            fg.libfin++;
        else if (r == 44)
            fg.errarea++;
        else if (insub && v >= cs)
            fg.subcode++;
        else
            fg.otherhdr++;
    }
    for (uint32_t s : w.subs)
        for (uint32_t o = 0; o < 12; o += 4)
            if (!hrel.count(s + o) && be32(h.data() + s + o))
                fg.flags++;
    for (uint32_t f : { LIBHDR_INITSUB, LIBHDR_FINITSUB }) {
        uint32_t v = be32(h.data() + f);
        if (v) {
            fg.initfinitset++;
            CHECK(hrel.count(f) == 1);  // with a relocation
            if (v < cs)
                fg.initfinithdr++;      // into the header (else the code)
        }
    }

    // the help lookup on the header as in the file
    for (uint32_t n = 0; n <= w.ents.size(); n++) {
        uint32_t len = 0xdead;
        uint32_t off = libhdr_help(h.data(), (uint32_t)h.size(), (uint16_t)n, &len);
        if (n == w.ents.size() || !w.ents[n].node) {
            CHECK(off == 0);
            continue;
        }
        CHECK(off == w.ents[n].help);
        CHECK(len == strlen((const char *)h.data() + w.ents[n].help));
    }
    // ... also from a buffer that holds only the header
    {
        bytes hb(h.begin(), h.begin() + cs);
        for (uint32_t n = 0; n < w.ents.size(); n++) {
            uint32_t len = 0;
            CHECK(libhdr_help(hb.data(), cs, (uint16_t)n, &len) == (w.ents[n].node ? w.ents[n].help : 0));
        }
    }

    // the compaction: the checks alone change nothing
    bytes c = h;
    uint32_t size = compact(c, l, 0);
    CHECK(c == h);
    REQUIRE(size != 0);
    uint32_t size2 = compact(c, l, 1);
    REQUIRE(size2 == size);
    REQUIRE(size == newoff(w, cs));
    fg.saved += cs - size;
    CHECK(std::equal(c.begin() + cs, c.end(), h.begin() + cs)); // the code as it was
    bytes nh(c.begin(), c.begin() + size);
    walked nw = walk(nh.data(), size);
    REQUIRE(nw.ok);
    CHECK(nw.info.codestart == size);
    CHECK(nw.info.helptext == 0);
    CHECK(nw.info.tokens == w.info.tokens);
    REQUIRE(nw.ents.size() == w.ents.size());
    CHECK(nw.info.libfin == (w.info.libfin ? newoff(w, w.info.libfin) : 0));
    for (size_t i = 0; i < w.ents.size(); i++) {
        const auto &o = w.ents[i], &n = nw.ents[i];
        CHECK(n.kind == o.kind);
        CHECK(n.start == newoff(w, o.start));
        CHECK(n.end == newoff(w, o.end));
        CHECK(n.node == (o.node ? newoff(w, o.node) : 0));
        if (o.node) {
            CHECK(strcmp((const char *)nh.data() + n.node + 6, (const char *)h.data() + o.node + 6) == 0);
            CHECK(nh[n.help] == 0);
        }
    }
    // every byte where the map puts it; the mapped longs at the same entry
    // or name
    std::map<uint32_t, uint32_t> mappedlong; // old offset of the long -> its old value
    for (uint32_t r : hrel)
        if (be32(h.data() + r) < cs)
            mappedlong[r] = be32(h.data() + r);
    for (uint32_t x = 0; x < cs; x++) {
        if (removed(w, x))
            continue;
        auto it = mappedlong.upper_bound(x);
        if (it != mappedlong.begin() && x < std::prev(it)->first + 4)
            continue;
        if (nh[newoff(w, x)] != h[x]) {
            FAIL_CHECK("byte " + std::to_string(x) + " moved wrong");
            break;
        }
    }
    for (auto [r, v] : mappedlong) {
        uint32_t nv = be32(nh.data() + newoff(w, r));
        CHECK(nv == newoff(w, v));
        size_t i;
        for (i = 0; i < w.ents.size(); i++)
            if (w.ents[i].start == v || (w.ents[i].node && w.ents[i].node + 6 == v))
                break;
        if (!v) {
            fg.tozero++;
        } else if (i == w.ents.size()) {
            FAIL_CHECK("mapped long at " + std::to_string(r) + " points at no entry or name");
        } else if (w.ents[i].start == v) {
            fg.toentry++;
            CHECK(nv == nw.ents[i].start);
        } else {
            fg.toname++;
            CHECK(nv == nw.ents[i].node + 6);
        }
    }

    // random changes: the linear compaction as the old one
    rng g{ 0x9e3779b9u ^ (uint32_t)img.size() ^ (uint32_t)l.relocs.size() << 16 };
    mutate(h, l.relocs, cs, g, 24, &fg.changedacc, &fg.changedref);

    // a header cut anywhere before its code start: refused, and nothing
    // read past the cut (the sanitizer build)
    for (uint32_t lim = 0; lim < cs; lim++) {
        bytes t(h.begin(), h.begin() + lim);
        libhdr_info info{};
        if (libhdr_walk(t.data(), lim, &info) != -1) {
            FAIL_CHECK("header cut at " + std::to_string(lim) + " not refused");
            break;
        }
        if (compactboth(t.data(), lim, nullptr, 0, 0) != 0) {
            FAIL_CHECK("compaction of a header cut at " + std::to_string(lim) + " not refused");
            break;
        }
    }
}

} // namespace

TEST_CASE("libhdr: the built libraries", "[files]")
{
    auto list = files("LIBHDR_FILES");
    REQUIRE(!list.empty());
    unsigned groups = 0, single = 0;
    for (const auto &path : list) {
        bytes f = readfile(path);
        std::vector<bytes> imgs;
        INFO(path);
        REQUIRE(!f.empty());
        REQUIRE(images(f, imgs));
        REQUIRE(!imgs.empty());
        (imgs.size() > 1 || be32(f.data()) != 0x3f3 ? groups : single)++;
        figures fg;
        for (size_t i = 0; i < imgs.size(); i++)
            checklib(path + " #" + std::to_string(i), imgs[i], fg);
        std::string co;
        for (auto [n, b] : fg.constok)
            co += " " + std::to_string(n) + ":" + std::to_string(b);
        std::printf("%s: %u libraries, %u entries, %u tokens; headers %llu (largest %u), code %llu (largest %u), "
                    "relocations %llu bytes; help texts %llu bytes (longest %u), compaction saves %llu; "
                    "header relocations %u = %u sub-record code + %u init/finit + %u !libfin + %u error area "
                    "+ %u other; init/finit set %u, into the header %u; unrelocated sub-record longs %u; mapped longs to an entry "
                    "%u, to a name %u, 0: %u; LIBF_CONSTOK (number:code)%s; random changes compacted %u, "
                    "refused %u\n",
                    path.c_str(), fg.libs, fg.entries, fg.tokens, (unsigned long long)fg.headers, fg.maxheader,
                    (unsigned long long)fg.code, fg.maxcode, (unsigned long long)fg.relocbytes,
                    (unsigned long long)fg.helptext, fg.maxhelp, (unsigned long long)fg.saved, fg.hrelocs,
                    fg.subcode, fg.initfinit, fg.libfin, fg.errarea, fg.otherhdr, fg.initfinitset, fg.initfinithdr, fg.flags,
                    fg.toentry, fg.toname, fg.tozero, co.empty() ? " none" : co.c_str(), fg.changedacc,
                    fg.changedref);
    }
    std::printf("%zu files: %u groups, %u single libraries\n", list.size(), groups, single);
}

// ------------------------------------------------------- a synthetic library

namespace {

// a small library: a nullsub, a command with one form, a function (kind
// 8), an Amiga library call (kind 4), a second nullsub (behind every help
// text: finitsub); the !libfin block; 8 bytes of code
struct synth {
    bytes hunk;
    std::vector<uint32_t> relocs;
    uint32_t nullsub, cmd, cmdnode, cmdhelp, fn, amiga, nullsub2, libfin, cs;
};

void str(bytes &b, const char *s)
{
    b.insert(b.end(), s, s + strlen(s) + 1);
}

void even(bytes &b)
{
    if (b.size() & 1)
        b.push_back(0);
}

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

synth makesynth()
{
    synth s;
    bytes &b = s.hunk;
    std::vector<uint32_t> codelongs;    // sub-record code longs, filled in below

    b.assign(LIBHDR_STRUCT, 0);
    put16(b.data() + 4, 0xff00);        // a system library number
    put16(b.data() + 14, 0xff00);       // its token range
    put16(b.data() + 16, 0xff04);
    // the nullsub
    s.nullsub = (uint32_t)b.size();
    w16(b, 0);
    w32(b, 0);                          // link
    w16(b, 0);                          // no registers
    codelongs.push_back((uint32_t)b.size() + 4);
    w32(b, 0), w32(b, 0), w32(b, 0);    // error1, code, error2
    // a command with one form
    s.cmd = (uint32_t)b.size();
    w16(b, 1);
    w32(b, 0);
    w16(b, 3);                          // 3 bytes of parameters
    b.push_back(1), b.push_back(2), b.push_back(3);
    even(b);
    w16(b, 0x8001), w16(b, 0x1234);     // one register pair
    w16(b, 0);
    codelongs.push_back((uint32_t)b.size() + 4);
    w32(b, 0), w32(b, 0), w32(b, 0);
    w16(b, 0xffff);                     // end of the forms
    s.cmdnode = (uint32_t)b.size();
    w32(b, 0), w16(b, 0xff01);
    str(b, "Cmd");
    s.cmdhelp = (uint32_t)b.size();
    str(b, "a help text");
    even(b);
    // a function, kind 8
    s.fn = (uint32_t)b.size();
    w16(b, 8);
    w32(b, 0);
    w32(b, 0), w16(b, 0xff02);
    str(b, "Fn");
    str(b, "x");
    even(b);
    // an Amiga library call
    s.amiga = (uint32_t)b.size();
    w16(b, 4);
    w32(b, 0);
    w32(b, 0xfffe0000);
    b.push_back('A'), b.push_back('b' | 0x80);
    even(b);
    w32(b, 0), w16(b, 0xff03);
    str(b, "Amiga_");
    str(b, "Amiga help");
    even(b);
    // the second nullsub
    s.nullsub2 = (uint32_t)b.size();
    w16(b, 0);
    w32(b, 0);
    w16(b, 0);
    codelongs.push_back((uint32_t)b.size() + 4);
    w32(b, 0), w32(b, 0), w32(b, 0);
    // the end, the !libfin block
    w16(b, 0xffff);
    s.libfin = (uint32_t)b.size();
    w32(b, s.cmdnode + 6);              // toke: the name
    w32(b, s.nullsub);                  // load
    w32(b, 0);                          // save: none
    w32(b, s.cmd);                      // use
    w32(b, s.fn);                       // free
    w16(b, 0), w16(b, 4), w16(b, 2);
    s.cs = (uint32_t)b.size();
    w16(b, 0x7000), w16(b, 0x4e75);     // moveq #0,d0; rts
    w32(b, s.cs);                       // a relocated long in the code
    while (b.size() % 4)
        b.push_back(0);
    put32(b.data() + LIBHDR_INITSUB, s.nullsub);
    put32(b.data() + LIBHDR_FINITSUB, s.nullsub2);
    put32(b.data() + 44, s.cs + 4);     // the error area
    for (uint32_t c : codelongs)
        put32(b.data() + c, s.cs);
    s.relocs = { s.cs + 4, LIBHDR_INITSUB, LIBHDR_FINITSUB, 44, codelongs[0], codelongs[1],
                 codelongs[2], s.libfin, s.libfin + 4, s.libfin + 12, s.libfin + 16 };
    return s;
}

// its image: hunk header, hunk, HUNK_RELOC32, HUNK_END
bytes image(const synth &s)
{
    bytes b;
    for (uint32_t v : { 0x3f3u, 0u, 1u, 0u, 0u, (uint32_t)s.hunk.size() / 4, 0x3e9u, (uint32_t)s.hunk.size() / 4 })
        w32(b, v);
    b.insert(b.end(), s.hunk.begin(), s.hunk.end());
    w32(b, 0x3ec), w32(b, (uint32_t)s.relocs.size()), w32(b, 0);
    for (uint32_t r : s.relocs)
        w32(b, r);
    w32(b, 0), w32(b, 0x3f2);
    return b;
}

uint32_t compactsynth(const synth &s, bytes *out = nullptr)
{
    bytes h = s.hunk, rel;
    for (uint32_t r : s.relocs)
        w32(rel, r);
    uint32_t n = compactboth(h.data(), (uint32_t)h.size(), rel.data(), (uint32_t)s.relocs.size(), 1);
    if (out)
        *out = h;
    return n;
}

} // namespace

TEST_CASE("libhdr: a synthetic library", "[synthetic]")
{
    synth s = makesynth();
    REQUIRE(s.hunk.size() % 4 == 0);
    bytes img = image(s);
    libhdr_file f{};
    REQUIRE(libhdr_split(img.data(), (uint32_t)img.size(), &f) == 0);
    CHECK(f.hunk == 32);
    CHECK(f.hunklen == s.hunk.size());
    CHECK(f.nrelocs == s.relocs.size());
    // a library without relocations: HUNK_END only
    bytes norel(img.begin(), img.begin() + 32 + (long)s.hunk.size());
    w32(norel, 0x3f2);
    REQUIRE(libhdr_split(norel.data(), (uint32_t)norel.size(), &f) == 0);
    CHECK(f.nrelocs == 0);
    CHECK(f.relocs == 0);

    libhdr_info info{};
    REQUIRE(libhdr_walk(s.hunk.data(), (uint32_t)s.hunk.size(), &info) == 0);
    CHECK(info.codestart == s.cs);
    CHECK(info.entries == 5);
    CHECK(info.tokens == 3);
    CHECK(info.libfin == s.libfin);
    CHECK(info.helptext == strlen("a help text") + 1 + strlen("Amiga help"));
    uint32_t len = 0;
    CHECK(libhdr_help(s.hunk.data(), (uint32_t)s.hunk.size(), 0, &len) == 0);
    CHECK(libhdr_help(s.hunk.data(), (uint32_t)s.hunk.size(), 1, &len) == s.cmdhelp);
    CHECK(len == strlen("a help text"));
    CHECK(libhdr_help(s.hunk.data(), (uint32_t)s.hunk.size(), 3, &len) != 0);
    CHECK(len == strlen("Amiga help"));
    CHECK(libhdr_help(s.hunk.data(), (uint32_t)s.hunk.size(), 4, &len) == 0);
    CHECK(libhdr_help(s.hunk.data(), (uint32_t)s.hunk.size(), 5, &len) == 0);

    bytes c;
    uint32_t n = compactsynth(s, &c);
    // "a help text\0" 12 bytes -> 1 + pad; "x\0" 2 -> 2; "Amiga help\0" 11 -> 1 + pad
    REQUIRE(n != 0);
    libhdr_info ni{};
    REQUIRE(libhdr_walk(c.data(), n, &ni) == 0);
    CHECK(ni.codestart == n);
    CHECK(ni.helptext == 0);
    CHECK(ni.tokens == 3);
    CHECK(be32(c.data() + LIBHDR_INITSUB) == s.nullsub); // in front of every help text
    CHECK(be32(c.data() + 44) == s.cs + 4);              // a code offset stays
    uint32_t fn = 0, cmdname = 0, nullsub2 = 0;
    {
        uint32_t p = LIBHDR_STRUCT;
        libhdr_ent e{};
        for (int i = 0; libhdr_next(c.data(), n, &p, &e, nullptr, nullptr) > 0; i++) {
            if (i == 1)
                cmdname = e.node + 6;
            if (i == 2)
                fn = e.start;
            if (i == 4)
                nullsub2 = e.start;
        }
    }
    CHECK(fn < s.fn);                   // moved: behind the command's help text
    CHECK(nullsub2 < s.nullsub2);       // moved: behind every help text
    CHECK(be32(c.data() + LIBHDR_FINITSUB) == nullsub2);
    CHECK(be32(c.data() + ni.libfin) == cmdname);
    CHECK(be32(c.data() + ni.libfin + 16) == fn);
    CHECK(be32(c.data() + ni.libfin + 12) == s.cmd); // in front of every help text
}

TEST_CASE("libhdr: random changes of the synthetic library", "[synthetic]")
{
    synth s = makesynth();
    rng g{ 12345 };
    unsigned acc = 0, ref = 0;

    mutate(s.hunk, s.relocs, s.cs, g, 4000, &acc, &ref);
    INFO(acc, " compacted, ", ref, " refused");
    CHECK(acc > 200);                   // both outcomes are compared
    CHECK(ref > 200);
}

TEST_CASE("libhdr: broken images and refused compactions", "[broken]")
{
    synth s = makesynth();
    bytes img = image(s);
    libhdr_file f{};
    libhdr_info info{};

    SECTION("a hunk past the end of the image")
    {
        bytes b = img;
        put32(b.data() + 28, be32(b.data() + 28) + 100);
        CHECK(libhdr_split(b.data(), (uint32_t)b.size(), &f) == -1);
        CHECK(libhdr_split(img.data(), 31, &f) == -1);
    }
    SECTION("a header past the end of the hunk")
    {
        // the hunk ends inside the token table
        CHECK(libhdr_walk(s.hunk.data(), s.amiga + 4, &info) == -1);
        bytes h = s.hunk;
        CHECK(compactboth(h.data(), s.amiga + 4, nullptr, 0, 1) == 0);
        CHECK(h == s.hunk);
        // a name without its NUL up to the end
        bytes t(s.hunk.begin(), s.hunk.begin() + s.cmdnode + 8);
        CHECK(libhdr_walk(t.data(), (uint32_t)t.size(), &info) == -1);
        // a parameter length past the end
        bytes p = s.hunk;
        p.resize(s.cmd + 8 + 0x80);
        put16(p.data() + s.cmd + 6, 0xff);
        CHECK(libhdr_walk(p.data(), s.cmd + 8 + 0x80, &info) == -1);
    }
    SECTION("a relocation outside the hunk")
    {
        for (uint32_t r : { (uint32_t)s.hunk.size() - 2, (uint32_t)s.hunk.size(), 0xfffffffeu }) {
            synth t = s;
            t.relocs.push_back(r);
            bytes b = image(t);
            CHECK(libhdr_split(b.data(), (uint32_t)b.size(), &f) == -1);
            CHECK(compactsynth(t) == 0);
        }
    }
    SECTION("a cut relocation block")
    {
        for (size_t cut = 1; cut <= 4 * s.relocs.size() + 4; cut++) {
            bytes b(img.begin(), img.end() - 8 - (long)cut); // without the end long and HUNK_END
            if (b.size() - 32 - s.hunk.size() > 12)
                CHECK(libhdr_split(b.data(), (uint32_t)b.size(), &f) == -1);
        }
        bytes b = img;
        put32(b.data() + 32 + s.hunk.size(), 0x3eb); // not HUNK_RELOC32
        CHECK(libhdr_split(b.data(), (uint32_t)b.size(), &f) == -1);
        b = img;
        put32(b.data() + 32 + s.hunk.size() + 4, 0x40000000); // a count that overflows
        CHECK(libhdr_split(b.data(), (uint32_t)b.size(), &f) == -1);
    }
    SECTION("initsub, finitsub, !libfin into the header without a relocation")
    {
        for (uint32_t field : { (uint32_t)LIBHDR_INITSUB, (uint32_t)LIBHDR_FINITSUB, s.libfin, s.libfin + 4,
                                s.libfin + 12, s.libfin + 16 }) {
            synth t = s;
            std::erase(t.relocs, field);
            CHECK(compactsynth(t) == 0);
        }
        // a !libfin long of 0 needs none
        synth t = s;
        CHECK(compactsynth(t) != 0);
    }
    SECTION("a mapped value into a help text")
    {
        for (uint32_t v : { s.cmdhelp, s.cmdhelp + 3 }) {
            synth t = s;
            put32(t.hunk.data() + s.libfin + 8, v);
            t.relocs.push_back(s.libfin + 8);
            CHECK(compactsynth(t) == 0);
        }
    }
    SECTION("a header relocation in a removed help text")
    {
        synth t = s;
        t.relocs.push_back((s.cmdhelp + 2) & ~1u);
        CHECK(compactsynth(t) == 0);
    }
    SECTION("a header relocation at an odd offset")
    {
        synth t = s;
        t.relocs.push_back(s.cmd + 7);
        CHECK(compactsynth(t) == 0);
    }
    SECTION("a header relocation whose long is negative")
    {
        // the error area offset, relocated: its high word would read as a
        // tokejsr form at the file's position
        synth t = s;
        put32(t.hunk.data() + 44, 0x80000000u | (s.cs + 4));
        CHECK(compactsynth(t) == 0);
    }
    SECTION("a mapped header relocation twice")
    {
        synth t = s;
        t.relocs.push_back(LIBHDR_INITSUB);
        CHECK(compactsynth(t) == 0);
    }
    SECTION("a work area too small")
    {
        bytes h = s.hunk, rel;
        for (uint32_t r : s.relocs)
            w32(rel, r);
        std::vector<uint32_t> work(LIBHDR_WORK(s.cs));
        for (uint32_t n : { 0u, 3u, 8u }) {
            CHECK(libhdr_compact(h.data(), (uint32_t)h.size(), rel.data(), (uint32_t)s.relocs.size(), 1,
                                 work.data(), n) == 0);
            CHECK(h == s.hunk);
        }
        CHECK(libhdr_compact(h.data(), (uint32_t)h.size(), rel.data(), (uint32_t)s.relocs.size(), 1, work.data(),
                             (uint32_t)work.size()) != 0);
    }
    SECTION("a mapped header long that overlaps another relocation")
    {
        // initsub (22) is mapped; a relocation at 24 or at 20 overlaps it.
        // The old compaction took them in the order of the relocations;
        // the linear one refuses.
        for (uint32_t r : { (uint32_t)LIBHDR_INITSUB + 2, (uint32_t)LIBHDR_INITSUB - 2 }) {
            synth t = s;
            t.relocs.push_back(r);
            bytes h = t.hunk, rel;
            for (uint32_t x : t.relocs)
                w32(rel, x);
            CHECK(libhdr_compact_ref(h.data(), (uint32_t)h.size(), rel.data(), (uint32_t)t.relocs.size(), 0) != 0);
            CHECK(compactsynth(t) == 0);
        }
    }
    SECTION("a mapped header relocation where the walk reads")
    {
        // the nullsub's kind word and link: 0, a value below the code start
        synth t = s;
        t.relocs.push_back(s.nullsub);
        CHECK(compactsynth(t) == 0);
    }
}
