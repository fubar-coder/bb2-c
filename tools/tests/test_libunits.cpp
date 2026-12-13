// test_libunits - the unit table of a library (tools/lib/libunits/lumake.h,
// shared/libunits/libunits.h; change compilerlib-routine-linking): the
// table made from constructed objdump text, map and library, each refusal
// of lumake_build, the table's reader and its match, the placement of a
// unit with its closure on constructed tables ("[place]") and on the built
// test library libs/tests/unitlib ("[files]", ctest libunits_files; the
// test libunits leaves them out).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <string>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "blitzlib.h"
#include "libunits.h"
#include "lumake.h"
}

namespace {

// a section of the constructed object x.o: name, place, size and the
// relocations in it (offset, type, value)
struct rel {
    uint32_t off;
    const char *type;
    const char *value;
};
struct sec {
    const char *name;
    uint32_t addr, size;
    std::vector<rel> rels;
    bool inmap = true;
};

// objdump -h -t -r of x.o, as the toolchain prints an Amiga object
std::string objdump_text(const std::vector<sec> &secs)
{
    std::string t = "In archive libx.a:\n\nx.o:     file format amiga\n\nSections:\n"
                    "Idx Name          Size      VMA       LMA       File off  Algn\n";
    char line[200];
    int i = 0;

    for (const sec &s : secs) {
        snprintf(line, sizeof line, "%3d %-13s %08x  00000000  00000000  00000060  2**2\n", i++,
                 s.name, s.size);
        t += line;
        t += "                  CONTENTS, ALLOC, LOAD, CODE\n";
    }
    t += "SYMBOL TABLE:\n";
    t += "00000000         *UND*      0001 81 _blitz_tok\n";
    for (const sec &s : secs) {
        snprintf(line, sizeof line, "00000000 l       %s 0000 21 _sym%s\n", s.name, s.name + 1);
        t += line;
    }
    t += "\n\n";
    for (const sec &s : secs) {
        if (s.rels.empty())
            continue;
        t += "RELOCATION RECORDS FOR [" + std::string(s.name) + "]:\nOFFSET   TYPE              VALUE\n";
        for (const rel &r : s.rels) {
            snprintf(line, sizeof line, "%08x %-17s %s\n", r.off, r.type, r.value);
            t += line;
        }
        t += "\n";
    }
    return t;
}

// the link map: the sections in their places, the long names on two lines
std::string map_text(const std::vector<sec> &secs)
{
    std::string t = "Archive member included\n\nMemory Configuration\n\n"
                    "\nLinker script and memory map\n\n"
                    "                0x00000000                        . = 0x0\n\n"
                    ".text           0x00000000      0x100\n"
                    "                0x00000000                        _blitz_tok = .\n"
                    " *(.blitzlib.head)\n";
    char line[200];

    for (const sec &s : secs) {
        if (!s.inmap)
            continue;
        if (strlen(s.name) < 14)
            snprintf(line, sizeof line, " %-14s 0x%08x %#10x /build/libx.a(x.o)\n", s.name,
                     s.addr, s.size);
        else
            snprintf(line, sizeof line, " %s\n                0x%08x %#10x /build/libx.a(x.o)\n",
                     s.name, s.addr, s.size);
        t += line;
        snprintf(line, sizeof line, "                0x%08x                _sym%s\n", s.addr,
                 s.name + 1);
        t += line;
    }
    t += " *fill*         0x000000fe        0x2 \n\n/DISCARD/\n *(.comment)\n";
    return t;
}

void wr32(std::vector<uint8_t> &c, uint32_t at, uint32_t v)
{
    c[at] = uint8_t(v >> 24);
    c[at + 1] = uint8_t(v >> 16);
    c[at + 2] = uint8_t(v >> 8);
    c[at + 3] = uint8_t(v);
}

// the constructed library: header up to $40 (its section), the units
//   .text.a   $40-$50  a chain: a -> b
//   .text.b   $50-$60  b -> c
//   .text.c   $60-$70  c -> b (a cycle with b), and a pointer to the end of .rodata.t
//   .rodata.t $70-$80  data, no references
//   .text.e   $80-$90  the error check area from $80 (lib.error), e -> c
// token entries $C000 (a), $C001 (c, error check e)
struct fixture {
    std::vector<sec> secs = {
        { ".blitzlib.head", 0x00, 0x40, { { 0x10, "RELOC32", ".text.a" } } },
        { ".text.a", 0x40, 0x10, { { 2, "RELOC32", ".text.b" } } },
        { ".text.b", 0x50, 0x10, { { 2, "RELOC32", ".text.c" } } },
        { ".text.c", 0x60, 0x10, { { 2, "RELOC32", ".text.b" }, { 8, "RELOC32", ".rodata.t" } } },
        { ".rodata.t", 0x70, 0x10, {} },
        { ".text.e", 0x80, 0x10, { { 2, "RELOC32", ".text.c" } } },
    };
    std::vector<uint8_t> code = std::vector<uint8_t>(0x90, 0);
    std::vector<uint32_t> relocs = { 0x10, 0x42, 0x52, 0x62, 0x68, 0x82 };
    uint32_t subs[2][3] = { { 0, 0x40, 0 }, { 0x80, 0x60, 0 } };
    lumake_entry entries[2] = {};
    lumake_lib lib = {};

    fixture()
    {
        wr32(code, 0x10, 0x40);
        for (uint32_t a = 0x40; a < 0x90; a += 2)       // code: nops
            code[a] = 0x4E, code[a + 1] = 0x71;
        wr32(code, 0x42, 0x50);
        wr32(code, 0x52, 0x60);
        wr32(code, 0x62, 0x54);         // into b, 4 bytes on
        wr32(code, 0x68, 0x80);         // the end of .rodata.t
        for (uint32_t a = 0x70; a < 0x80; a++)
            code[a] = uint8_t(a);
        wr32(code, 0x82, 0x60);
        entries[0] = { 0xC000, 1, &subs[0] };
        entries[1] = { 0xC001, 1, &subs[1] };
        lib.libnum = 0xC000 >> 7;
        lib.codestart = 0x3E;           // the header's padding up to $40 is 0
        lib.error = 0x80;
        lib.entries = entries;
        lib.nentries = 2;
    }

    // lumake_build on the fixture as it is: its result, the messages in msg
    int build(std::string &msg, std::vector<uint8_t> *table = nullptr)
    {
        lumake_objects o = {};
        char err[200];
        uint8_t *t = nullptr;
        uint32_t size = 0;
        char *mem = nullptr;
        size_t memlen = 0;
        FILE *f = open_memstream(&mem, &memlen);
        int r;

        REQUIRE(f != nullptr);
        REQUIRE(lumake_parse_objdump(&o, objdump_text(secs).c_str(), err, sizeof err) == 0);
        REQUIRE(lumake_parse_map(&o, map_text(secs).c_str(), err, sizeof err) == 0);
        lib.code = code.data();
        lib.size = uint32_t(code.size());
        lib.relocs = relocs.data();
        lib.nrelocs = uint32_t(relocs.size());
        r = lumake_build(&o, &lib, &t, &size, f, "x");
        fclose(f);
        msg.assign(mem, memlen);
        free(mem);
        if (table && t)
            table->assign(t, t + size);
        if (r)
            CHECK(t == nullptr);
        free(t);
        lumake_free(&o);
        return r;
    }

    sec &find(const char *name)
    {
        for (sec &s : secs)
            if (!strcmp(s.name, name))
                return s;
        FAIL("no section");
        return secs[0];
    }
};

bool has(const std::string &msg, const char *text)
{
    return msg.find(text) != std::string::npos;
}

// placement callbacks on an output image starting at OUTBASE
constexpr uint32_t OUTBASE = 0x1000;
struct image {
    const std::vector<uint8_t> *lib;
    std::vector<uint8_t> out = std::vector<uint8_t>(0x400, 0xEE);
    uint32_t limit = OUTBASE + 0x400;   // the first address not copied to
    std::vector<uint32_t> relocs;
};

void icopy(void *ctx, uint32_t off, uint32_t len, uint32_t dest)
{
    image *im = static_cast<image *>(ctx);

    for (uint32_t i = 0; i < len; i++)
        if (dest + i < im->limit)
            im->out.at(dest + i - OUTBASE) = im->lib->at(off + i);
}

uint32_t ireadl(void *ctx, uint32_t off)
{
    const std::vector<uint8_t> &c = *static_cast<image *>(ctx)->lib;

    return uint32_t(c.at(off)) << 24 | uint32_t(c.at(off + 1)) << 16 |
           uint32_t(c.at(off + 2)) << 8 | c.at(off + 3);
}

void iwritel(void *ctx, uint32_t dest, uint32_t value)
{
    image *im = static_cast<image *>(ctx);

    if (dest + 4 <= im->limit) {
        std::vector<uint8_t> &o = im->out;
        uint32_t a = dest - OUTBASE;

        o.at(a) = uint8_t(value >> 24);
        o.at(a + 1) = uint8_t(value >> 16);
        o.at(a + 2) = uint8_t(value >> 8);
        o.at(a + 3) = uint8_t(value);
    }
}

void ireloc(void *ctx, uint32_t dest)
{
    static_cast<image *>(ctx)->relocs.push_back(dest);
}

uint32_t outl(const image &im, uint32_t addr)
{
    uint32_t a = addr - OUTBASE;

    return uint32_t(im.out.at(a)) << 24 | uint32_t(im.out.at(a + 1)) << 16 |
           uint32_t(im.out.at(a + 2)) << 8 | im.out.at(a + 3);
}

// a table built directly: units (start, end, flags) and per unit its
// relocations (site, target)
struct tunit {
    uint32_t start, end, flags;
    std::vector<std::pair<uint32_t, uint32_t>> rels;
};

std::vector<uint8_t> make_table(uint16_t libnum, uint32_t codelen, uint32_t crc,
                                const std::vector<tunit> &units)
{
    uint32_t nrel = 0;

    for (const tunit &u : units)
        nrel += uint32_t(u.rels.size());
    std::vector<uint8_t> t(LIBUNITS_HEADSIZE + units.size() * LIBUNITS_UNITSIZE
                               + size_t(nrel) * LIBUNITS_RELOCSIZE,
                           0);
    wr32(t, 0, LIBUNITS_MAGIC);
    t[5] = LIBUNITS_VERSION;
    t[6] = uint8_t(libnum >> 8);
    t[7] = uint8_t(libnum);
    wr32(t, 8, codelen);
    wr32(t, 12, crc);
    wr32(t, 16, uint32_t(units.size()));
    wr32(t, 20, nrel);
    uint32_t r = 0, at = LIBUNITS_HEADSIZE + uint32_t(units.size()) * LIBUNITS_UNITSIZE;
    for (size_t i = 0; i < units.size(); i++) {
        uint32_t q = LIBUNITS_HEADSIZE + uint32_t(i) * LIBUNITS_UNITSIZE;

        wr32(t, q, units[i].start);
        wr32(t, q + 4, units[i].end);
        wr32(t, q + 8, r);
        wr32(t, q + 12, units[i].flags);
        for (const auto &[site, target] : units[i].rels) {
            wr32(t, at, site);
            wr32(t, at + 4, target);
            at += LIBUNITS_RELOCSIZE;
            r++;
        }
    }
    return t;
}

// the library of the placement tests ($100 bytes) and its units:
//   0 $10-$20 a leaf          1 $20-$30 -> 2 (a chain 1 -> 2 -> 3)
//   2 $30-$40 -> 3            3 $40-$50 a leaf
//   4 $50-$60 -> 6            5 $60-$70 -> 6+2 (6 a helper shared by 4 and 5)
//   6 $70-$80 the helper      7 $80-$90 -> 8, 8 $90-$A0 -> 7 (a cycle)
//   9 $A0-$B0 -> 10 and -> the end of 10 (a pointer to its end)
//  10 $B0-$C0 data
struct placelib {
    std::vector<uint8_t> code = std::vector<uint8_t>(0x100, 0);
    std::vector<uint8_t> tab;
    libunits t = {};

    placelib()
    {
        for (uint32_t a = 0; a < 0x100; a++)
            code[a] = uint8_t(a);
        wr32(code, 0x22, 0x30);
        wr32(code, 0x32, 0x40);
        wr32(code, 0x52, 0x70);
        wr32(code, 0x62, 0x72);
        wr32(code, 0x82, 0x90);
        wr32(code, 0x92, 0x80);
        wr32(code, 0xA2, 0xB0);
        wr32(code, 0xA6, 0xC0);
        tab = make_table(100, 0xF0, lumake_crc32(code.data() + 0x10, 0xF0),
                         { { 0x10, 0x20, 0, {} },
                           { 0x20, 0x30, 0, { { 0x22, 2 } } },
                           { 0x30, 0x40, 0, { { 0x32, 3 } } },
                           { 0x40, 0x50, 0, {} },
                           { 0x50, 0x60, 0, { { 0x52, 6 } } },
                           { 0x60, 0x70, 0, { { 0x62, 6 } } },
                           { 0x70, 0x80, 0, {} },
                           { 0x80, 0x90, 0, { { 0x82, 8 } } },
                           { 0x90, 0xA0, 0, { { 0x92, 7 } } },
                           { 0xA0, 0xB0, 0, { { 0xA2, 10 }, { 0xA6, 10 } } },
                           { 0xB0, 0xC0, 0, {} } });
        REQUIRE(libunits_read(&t, tab.data(), uint32_t(tab.size())) == 0);
    }
};

// the placement: an image, the addresses per unit, the next free address
struct placer {
    placelib &pl;
    image im;
    std::vector<uint32_t> addr;
    uint32_t lib = OUTBASE;
    libunits_ops ops;

    explicit placer(placelib &p) : pl(p), addr(p.t.nunits, 0)
    {
        im.lib = &pl.code;
        ops = { &im, icopy, ireadl, iwritel, ireloc };
    }

    uint32_t place(uint32_t u)
    {
        return libunits_place(&pl.t, addr.data(), u, &lib, &ops);
    }

    std::vector<uint32_t> placed() const
    {
        std::vector<uint32_t> v;

        for (uint32_t u = 0; u < addr.size(); u++)
            if (addr[u])
                v.push_back(u);
        return v;
    }

    bool copied(uint32_t u) const
    {
        uint32_t s = libunits_start(&pl.t, u), e = libunits_end(&pl.t, u);

        for (uint32_t i = s; i < e; i++) {
            uint32_t a = addr[u] + (i - s);
            bool rel = false;

            for (uint32_t r = libunits_relfirst(&pl.t, u); r < libunits_relend(&pl.t, u); r++) {
                uint32_t site = libunits_relsite(&pl.t, r);

                if (i >= site && i < site + 4)
                    rel = true;
            }
            if (!rel && im.out.at(a - OUTBASE) != pl.code[i])
                return false;
        }
        return true;
    }
};

} // namespace

TEST_CASE("libunits: crc32", "[libunits]")
{
    CHECK(lumake_crc32(reinterpret_cast<const uint8_t *>("123456789"), 9) == 0xCBF43926u);
    CHECK(lumake_crc32(nullptr, 0) == 0);
}

TEST_CASE("libunits: a good table with references, a chain and a cycle", "[libunits]")
{
    fixture fx;
    std::string msg;
    std::vector<uint8_t> tab;
    libunits t;

    REQUIRE(fx.build(msg, &tab) == 0);
    CHECK(msg.empty());
    REQUIRE(libunits_read(&t, tab.data(), uint32_t(tab.size())) == 0);
    CHECK(t.libnum == (0xC000 >> 7));
    CHECK(t.codelen == 0x90 - 0x3E);
    CHECK(t.crc == lumake_crc32(fx.code.data() + 0x3E, 0x90 - 0x3E));
    REQUIRE(t.nunits == 5);
    REQUIRE(t.nrelocs == 5);
    static const uint32_t start[] = { 0x40, 0x50, 0x60, 0x70, 0x80 };
    for (uint32_t u = 0; u < 5; u++) {
        CHECK(libunits_start(&t, u) == start[u]);
        CHECK(libunits_end(&t, u) == start[u] + 0x10);
        CHECK(libunits_flags(&t, u) == (u == 4 ? LIBUNITS_ERRCHK : 0));
    }
    // a -> b, b -> c, c -> b and c -> .rodata.t, e -> c
    CHECK(libunits_relend(&t, 0) - libunits_relfirst(&t, 0) == 1);
    CHECK(libunits_relsite(&t, 0) == 0x42);
    CHECK(libunits_reltarget(&t, 0) == 1);
    CHECK(libunits_reltarget(&t, 1) == 2);
    CHECK(libunits_relend(&t, 2) - libunits_relfirst(&t, 2) == 2);
    CHECK(libunits_relsite(&t, 2) == 0x62);
    CHECK(libunits_reltarget(&t, 2) == 1);
    CHECK(libunits_relsite(&t, 3) == 0x68);
    CHECK(libunits_reltarget(&t, 3) == 3);
    CHECK(libunits_relfirst(&t, 3) == 4);
    CHECK(libunits_relend(&t, 3) == 4);
    CHECK(libunits_reltarget(&t, 4) == 2);
    CHECK(libunits_find(&t, 0x40) == 0);
    CHECK(libunits_find(&t, 0x5F) == 1);
    CHECK(libunits_find(&t, 0x8F) == 4);
    CHECK(libunits_find(&t, 0x3F) == LIBUNITS_NONE);
    CHECK(libunits_find(&t, 0x90) == LIBUNITS_NONE);
}

TEST_CASE("libunits: the report names each entry's closure", "[libunits]")
{
    fixture fx;
    std::string msg;
    std::vector<uint8_t> tab;
    libunits t;
    char *mem = nullptr;
    size_t len = 0;
    FILE *f = open_memstream(&mem, &len);

    REQUIRE(fx.build(msg, &tab) == 0);
    REQUIRE(libunits_read(&t, tab.data(), uint32_t(tab.size())) == 0);
    fx.lib.code = fx.code.data();
    fx.lib.size = uint32_t(fx.code.size());
    REQUIRE(lumake_report(&t, nullptr, &fx.lib, f) == 0);
    fclose(f);
    std::string rep(mem, len);
    free(mem);
    CHECK(has(rep, "$C000 code: 4 units, 64 bytes: $40-$50 $50-$60 $60-$70 $70-$80\n"));
    CHECK(has(rep, "$C001 code: 3 units, 48 bytes: $50-$60 $60-$70 $70-$80\n"));
    CHECK(has(rep, "$C001 error checks: 4 units, 64 bytes: $50-$60 $60-$70 $70-$80 $80-$90\n"));
}

TEST_CASE("libunits: refusal 1, the units do not cover the code", "[libunits]")
{
    std::string msg;

    {
        fixture fx;             // a section the map does not place: its bytes in no unit
        fx.find(".rodata.t").inmap = false;
        CHECK(fx.build(msg) == 1);
        CHECK(has(msg, "refusal 1: byte $70 at $70 is in no unit"));
    }
    {
        fixture fx;             // a section the map places that objdump did not name
        fx.secs.erase(fx.secs.begin() + 4);
        std::string map = map_text(fx.secs);
        lumake_objects o = {};
        char err[200];
        uint8_t *t = nullptr;
        uint32_t size;
        char *mem = nullptr;
        size_t len = 0;
        FILE *f = open_memstream(&mem, &len);

        map.insert(map.find(" .text.e"), " .rodata.t     0x00000070       0x10 /gcc/libgcc.a(m.o)\n");
        REQUIRE(lumake_parse_objdump(&o, objdump_text(fx.secs).c_str(), err, sizeof err) == 0);
        REQUIRE(lumake_parse_map(&o, map.c_str(), err, sizeof err) == 0);
        fx.lib.code = fx.code.data();
        fx.lib.size = uint32_t(fx.code.size());
        fx.lib.relocs = fx.relocs.data();
        fx.lib.nrelocs = uint32_t(fx.relocs.size());
        CHECK(lumake_build(&o, &fx.lib, &t, &size, f, "x") == 1);
        fclose(f);
        CHECK(has(std::string(mem, len), "refusal 1: section .rodata.t of m.o at $70+$10: no objdump"));
        free(mem);
        lumake_free(&o);
    }
    {
        fixture fx;             // the header's padding is not 0
        fx.code[0x3F] = 1;
        CHECK(fx.build(msg) == 1);
        CHECK(has(msg, "refusal 1: header section .blitzlib.head"));
    }
}

TEST_CASE("libunits: refusal 2, a unit crosses the error check area's start", "[libunits]")
{
    fixture fx;
    std::string msg;

    fx.lib.error = 0x88;
    CHECK(fx.build(msg) == 2);
    CHECK(has(msg, "refusal 2: unit .text.e at $80-$90 crosses the start of the error check area ($88)"));
}

TEST_CASE("libunits: refusal 3, a token entry in no unit", "[libunits]")
{
    fixture fx;
    std::string msg;

    fx.find(".rodata.t").inmap = false;
    for (uint32_t a = 0x70; a < 0x80; a++)
        fx.code[a] = 0;
    fx.subs[1][1] = 0x74;
    fx.find(".text.c").rels.pop_back();         // and nothing references it
    fx.relocs.erase(fx.relocs.begin() + 4);
    CHECK(fx.build(msg) == 3);
    CHECK(has(msg, "refusal 3: token $C001: code at $74 lies in no unit"));
}

TEST_CASE("libunits: refusal 4, a PC-relative reference between units", "[libunits]")
{
    fixture fx;
    std::string msg;

    fx.find(".text.a").rels.push_back({ 6, "DISP16", ".text.b" });
    CHECK(fx.build(msg) == 4);
    CHECK(has(msg, "refusal 4: DISP16 reference at $46 in unit .text.a to .text.b"));
    // one inside its own section is resolved there
    fixture ok;
    ok.find(".text.a").rels.push_back({ 6, "DISP16", ".text.a" });
    CHECK(ok.build(msg) == 0);
}

TEST_CASE("libunits: refusal 5, the relocations are not the library file's", "[libunits]")
{
    std::string msg;

    {
        fixture fx;             // a relocation missing from the library file
        fx.relocs.erase(fx.relocs.begin() + 2);
        CHECK(fx.build(msg) == 5);
        CHECK(has(msg, "refusal 5: the relocation at $52 of unit .text.b is not in the library file"));
    }
    {
        fixture fx;             // one the objects do not have
        fx.relocs.push_back(0x74);
        CHECK(fx.build(msg) == 5);
        CHECK(has(msg, "refusal 5: the library file's relocation at $74 (unit .rodata.t) is not one of the objects"));
    }
    {
        fixture fx;             // a long outside its target
        wr32(fx.code, 0x42, 0x70);
        CHECK(fx.build(msg) == 5);
        CHECK(has(msg, "refusal 5: the long at $42 in unit .text.a holds $70, outside its target .text.b"));
    }
}

TEST_CASE("libunits: refusal 6, a reference to the header or a token", "[libunits]")
{
    std::string msg;

    {
        fixture fx;             // a token call: blitz_tok + placeholder
        fx.find(".text.b").rels.push_back({ 8, "RELOC32", "_blitz_tok" });
        fx.relocs.push_back(0x58);
        wr32(fx.code, 0x58, 0x80010005);
        CHECK(fx.build(msg) == 6);
        CHECK(has(msg, "refusal 6: the long at $58 in unit .text.b references _blitz_tok, which no object"));
    }
    {
        fixture fx;             // the token table
        fx.find(".text.b").rels.push_back({ 8, "RELOC32", ".blitzlib.head" });
        fx.relocs.push_back(0x58);
        CHECK(fx.build(msg) == 6);
        CHECK(has(msg, "refusal 6: the long at $58 in unit .text.b references .blitzlib.head, the header"));
    }
}

TEST_CASE("libunits: refusal 7, init, finit, !libfin and inline entries", "[libunits]")
{
    std::string msg;

    {
        fixture fx;
        fx.lib.init = 0x40;
        CHECK(fx.build(msg) == 7);
        CHECK(has(msg, "refusal 7: the library has init\n"));
    }
    {
        fixture fx;
        fx.lib.finit = 0x40;
        CHECK(fx.build(msg) == 7);
        CHECK(has(msg, "refusal 7: the library has finit\n"));
    }
    {
        fixture fx;
        fx.lib.libfin = 0x30;
        CHECK(fx.build(msg) == 7);
        CHECK(has(msg, "refusal 7: the library has a !libfin block at $30"));
    }
    {
        fixture fx;             // an inline entry: Dc $A000,len
        fx.code[0x40] = 0xA0;
        fx.code[0x41] = 0x00;
        CHECK(fx.build(msg) == 7);
        CHECK(has(msg, "refusal 7: token $C000: code at $40 is an inline or Blitz/Amiga entry ($A000)"));
    }
}

TEST_CASE("libunits: refusal 8, normal code references the error check area", "[libunits]")
{
    fixture fx;
    std::string msg;

    fx.find(".text.a").rels.push_back({ 8, "RELOC32", ".text.e" });
    fx.relocs.push_back(0x48);
    wr32(fx.code, 0x48, 0x80);
    CHECK(fx.build(msg) == 8);
    CHECK(has(msg, "refusal 8: unit .text.a of the normal code references unit .text.e of the error check area (the long at $48)"));
}

TEST_CASE("libunits: the reader refuses a broken table", "[libunits]")
{
    fixture fx;
    std::string msg;
    std::vector<uint8_t> tab;
    libunits t;

    REQUIRE(fx.build(msg, &tab) == 0);
    {
        std::vector<uint8_t> b = tab;   // magic
        b[0] = 'X';
        CHECK(libunits_read(&t, b.data(), uint32_t(b.size())) == -1);
    }
    {
        std::vector<uint8_t> b = tab;   // version
        b[5] = 2;
        CHECK(libunits_read(&t, b.data(), uint32_t(b.size())) == -1);
    }
    {
        std::vector<uint8_t> b = tab;   // cut short
        CHECK(libunits_read(&t, b.data(), uint32_t(b.size() - 1)) == -1);
        CHECK(libunits_read(&t, b.data(), 10) == -1);
    }
    {
        std::vector<uint8_t> b = tab;   // a count beyond the size
        b[16] = 0x7F;
        CHECK(libunits_read(&t, b.data(), uint32_t(b.size())) == -1);
    }
    {
        std::vector<uint8_t> b = tab;   // units out of order: unit 1 starts before unit 0's end
        wr32(b, LIBUNITS_HEADSIZE + LIBUNITS_UNITSIZE, 0x48);
        CHECK(libunits_read(&t, b.data(), uint32_t(b.size())) == -1);
    }
    {
        std::vector<uint8_t> b = tab;   // a relocation's target no unit
        wr32(b, LIBUNITS_HEADSIZE + 5 * LIBUNITS_UNITSIZE + 4, 5);
        CHECK(libunits_read(&t, b.data(), uint32_t(b.size())) == -1);
    }
    {
        std::vector<uint8_t> b = tab;   // a relocation's long outside its unit
        wr32(b, LIBUNITS_HEADSIZE + 5 * LIBUNITS_UNITSIZE, 0x4E);
        CHECK(libunits_read(&t, b.data(), uint32_t(b.size())) == -1);
    }
    CHECK(libunits_read(&t, tab.data(), uint32_t(tab.size())) == 0);
}

TEST_CASE("libunits: place a single unit", "[libunits][place]")
{
    placelib pl;
    placer p(pl);

    CHECK(p.place(0) == OUTBASE);
    CHECK(p.lib == OUTBASE + 0x10);
    CHECK(p.placed() == std::vector<uint32_t>{ 0 });
    CHECK(p.copied(0));
    CHECK(p.im.relocs.empty());
    CHECK(p.addr[0] == OUTBASE);        // done: bit 0 clear
}

TEST_CASE("libunits: place a chain", "[libunits][place]")
{
    placelib pl;
    placer p(pl);

    CHECK(p.place(1) == OUTBASE);
    CHECK(p.placed() == std::vector<uint32_t>{ 1, 2, 3 });
    CHECK(p.addr[2] == OUTBASE + 0x10);
    CHECK(p.addr[3] == OUTBASE + 0x20);
    CHECK(p.lib == OUTBASE + 0x30);
    CHECK(outl(p.im, OUTBASE + 2) == OUTBASE + 0x10);           // 1 -> 2
    CHECK(outl(p.im, OUTBASE + 0x12) == OUTBASE + 0x20);        // 2 -> 3
    CHECK(p.im.relocs == std::vector<uint32_t>{ OUTBASE + 2, OUTBASE + 0x12 });
    CHECK((p.copied(1) && p.copied(2) && p.copied(3)));
}

TEST_CASE("libunits: a shared unit is placed once", "[libunits][place]")
{
    placelib pl;
    placer p(pl);

    p.place(4);
    p.place(5);
    CHECK(p.placed() == std::vector<uint32_t>{ 4, 5, 6 });
    CHECK(p.addr[4] == OUTBASE);
    CHECK(p.addr[6] == OUTBASE + 0x10);
    CHECK(p.addr[5] == OUTBASE + 0x20);
    CHECK(outl(p.im, OUTBASE + 2) == OUTBASE + 0x10);
    CHECK(outl(p.im, OUTBASE + 0x22) == OUTBASE + 0x12);        // the helper + 2
    CHECK(p.lib == OUTBASE + 0x30);
    CHECK(p.im.relocs.size() == 2);
}

TEST_CASE("libunits: a cycle is placed once", "[libunits][place]")
{
    placelib pl;
    placer p(pl);

    p.place(8);
    CHECK(p.placed() == std::vector<uint32_t>{ 7, 8 });
    CHECK(p.addr[8] == OUTBASE);
    CHECK(p.addr[7] == OUTBASE + 0x10);
    CHECK(outl(p.im, OUTBASE + 2) == OUTBASE + 0x10);           // 8 -> 7
    CHECK(outl(p.im, OUTBASE + 0x12) == OUTBASE);               // 7 -> 8
    CHECK(p.lib == OUTBASE + 0x20);
    CHECK(p.im.relocs.size() == 2);
    p.place(7);                         // placing again: nothing
    CHECK(p.lib == OUTBASE + 0x20);
    CHECK(p.im.relocs.size() == 2);
}

TEST_CASE("libunits: a data unit and a pointer to its end", "[libunits][place]")
{
    placelib pl;
    placer p(pl);

    p.place(9);
    CHECK(p.placed() == std::vector<uint32_t>{ 9, 10 });
    CHECK(outl(p.im, OUTBASE + 2) == OUTBASE + 0x10);           // the data
    CHECK(outl(p.im, OUTBASE + 6) == OUTBASE + 0x20);           // its end, not the next unit's
    CHECK(p.copied(10));
    CHECK(p.im.relocs == std::vector<uint32_t>{ OUTBASE + 2, OUTBASE + 6 });
}

TEST_CASE("libunits: placing twice changes nothing", "[libunits][place]")
{
    placelib pl;
    placer p(pl);

    p.place(1);
    std::vector<uint8_t> out = p.im.out;
    uint32_t lib = p.lib;
    CHECK(p.place(1) == OUTBASE);
    CHECK(p.place(3) == OUTBASE + 0x20);
    CHECK(p.lib == lib);
    CHECK(p.im.out == out);
    CHECK(p.im.relocs.size() == 2);
}

TEST_CASE("libunits: without room nothing is copied, sizes and relocations count", "[libunits][place]")
{
    placelib pl;
    placer p(pl);

    p.im.limit = OUTBASE;               // blitz2's data1at at the library area: nomemleft
    p.place(1);
    CHECK(p.placed() == std::vector<uint32_t>{ 1, 2, 3 });
    CHECK(p.lib == OUTBASE + 0x30);
    CHECK(p.im.relocs == std::vector<uint32_t>{ OUTBASE + 2, OUTBASE + 0x12 });
    CHECK(p.im.out == std::vector<uint8_t>(0x400, 0xEE));
}

TEST_CASE("libunits: an odd length keeps the next unit word aligned", "[libunits][place]")
{
    std::vector<uint8_t> code(0x40, 0x11);
    std::vector<uint8_t> tab = make_table(1, 0x30, 0, { { 0x10, 0x13, 0, {} }, { 0x14, 0x20, 0, {} } });
    libunits t;
    image im;
    std::vector<uint32_t> addr(2, 0);
    uint32_t lib = OUTBASE;
    libunits_ops ops = { &im, icopy, ireadl, iwritel, ireloc };

    im.lib = &code;
    REQUIRE(libunits_read(&t, tab.data(), uint32_t(tab.size())) == 0);
    CHECK(libunits_place(&t, addr.data(), 0, &lib, &ops) == OUTBASE);
    CHECK(lib == OUTBASE + 4);
    CHECK(libunits_place(&t, addr.data(), 1, &lib, &ops) == OUTBASE + 4);
    CHECK(im.out.at(3) == 0xEE);        // the 3 bytes copied, no more
}

TEST_CASE("libunits: a table matches only its library", "[libunits][match]")
{
    placelib pl;
    uint32_t crc = lumake_crc32(pl.code.data() + 0x10, 0xF0), other = crc ^ 1;

    CHECK(libunits_match(&pl.t, 100, 0xF0, &crc));
    CHECK(libunits_match(&pl.t, 100, 0xF0, nullptr));           // blitz2: no CRC
    CHECK(!libunits_match(&pl.t, 101, 0xF0, &crc));             // another number
    CHECK(!libunits_match(&pl.t, 100, 0xF2, &crc));             // another length
    CHECK(!libunits_match(&pl.t, 100, 0xF2, nullptr));
    CHECK(!libunits_match(&pl.t, 100, 0xF0, &other));           // other code
}

TEST_CASE("libunits: lumake_match names each mismatch", "[libunits][match]")
{
    fixture fx;
    std::string msg;
    std::vector<uint8_t> tab;
    libunits t;

    REQUIRE(fx.build(msg, &tab) == 0);
    REQUIRE(libunits_read(&t, tab.data(), uint32_t(tab.size())) == 0);
    auto match = [&](std::string &out) {
        char *mem = nullptr;
        size_t len = 0;
        FILE *f = open_memstream(&mem, &len);
        int r = lumake_match(&t, &fx.lib, f, "m");

        fclose(f);
        out.assign(mem, len);
        free(mem);
        return r;
    };
    CHECK(match(msg) == 1);
    CHECK(msg.empty());
    fx.lib.libnum++;
    CHECK(match(msg) == 0);
    CHECK(has(msg, "m: the table is for library 384, the library is 385\n"));
    fx.lib.libnum--;
    fx.code[0x75] ^= 0xFF;              // other code, same length
    CHECK(match(msg) == 0);
    CHECK(has(msg, "m: the table is for code of CRC-32 $"));
    CHECK(!has(msg, "bytes of code"));
    fx.code[0x75] ^= 0xFF;
    fx.code.push_back(0);
    fx.code.push_back(0);
    fx.lib.code = fx.code.data();
    fx.lib.size = uint32_t(fx.code.size());
    CHECK(match(msg) == 0);
    CHECK(has(msg, "m: the table is for $52 bytes of code, the library has $54\n"));
}

// ---------------------------------------------------------------- [files]
// The built test library libs/tests/unitlib (ctest libunits_files: the
// environment LIBUNITS_LIB, LIBUNITS_TABLE, LIBUNITS_MAP): its table
// placed entry by entry and all at once (change compilerlib-routine-
// linking, task 3.3).

namespace {

std::vector<uint8_t> slurp(const char *path)
{
    std::vector<uint8_t> d;
    FILE *f = fopen(path, "rb");
    int c;

    REQUIRE(f != nullptr);
    while ((c = fgetc(f)) != EOF)
        d.push_back(uint8_t(c));
    fclose(f);
    return d;
}

// the units reachable from the units of offs, by a walk of the table
std::vector<uint32_t> reach(const libunits &t, const std::vector<uint32_t> &offs)
{
    std::vector<uint32_t> seen(t.nunits, 0), todo, v;

    for (uint32_t off : offs) {
        uint32_t u = libunits_find(&t, off);

        REQUIRE(u != LIBUNITS_NONE);
        if (!seen[u]) {
            seen[u] = 1;
            todo.push_back(u);
        }
    }
    while (!todo.empty()) {
        uint32_t u = todo.back();

        todo.pop_back();
        for (uint32_t r = libunits_relfirst(&t, u); r < libunits_relend(&t, u); r++) {
            uint32_t w = libunits_reltarget(&t, r);

            if (!seen[w]) {
                seen[w] = 1;
                todo.push_back(w);
            }
        }
    }
    for (uint32_t u = 0; u < t.nunits; u++)
        if (seen[u])
            v.push_back(u);
    return v;
}

struct built {
    std::vector<uint8_t> file, tab, code, map;
    loadfile lf = {};
    blitzlib b = {};
    lumake_lib lib = {};
    lumake_objects o = {};
    libunits t = {};

    built()
    {
        const char *lp = getenv("LIBUNITS_LIB"), *tp = getenv("LIBUNITS_TABLE");
        const char *mp = getenv("LIBUNITS_MAP");
        char err[200];

        REQUIRE(lp != nullptr);
        REQUIRE(tp != nullptr);
        REQUIRE(mp != nullptr);
        file = slurp(lp);
        tab = slurp(tp);
        map = slurp(mp);
        map.push_back(0);
        REQUIRE(load_parse(file.data(), file.size(), &lf, err, sizeof err) == 0);
        REQUIRE(blitzlib_read(&lf.hunks[0], &b, err, sizeof err) == 0);
        REQUIRE(lumake_lib_read(&lf.hunks[0], &b, &lib) == 0);
        code.assign(lf.hunks[0].data, lf.hunks[0].data + lf.hunks[0].size);
        REQUIRE(libunits_read(&t, tab.data(), uint32_t(tab.size())) == 0);
        REQUIRE(lumake_parse_map(&o, reinterpret_cast<const char *>(map.data()), err, sizeof err) == 0);
    }
    ~built()
    {
        lumake_free(&o);
        lumake_lib_free(&lib);
        blitzlib_free(&b);
        load_free(&lf);
    }

    // the name of unit u (its section in the map, without .text.)
    std::string name(uint32_t u) const
    {
        for (uint32_t i = 0; i < o.nsections; i++)
            if (o.sections[i].placed && o.sections[i].size &&
                o.sections[i].addr == libunits_start(&t, u)) {
                std::string n = o.sections[i].name;

                for (const char *pre : { ".text.bl_asm_", ".text.", ".blitzlib.errchk." })
                    if (n.rfind(pre, 0) == 0)
                        return n.substr(strlen(pre));
                return n;
            }
        return "?";
    }

    std::string names(const std::vector<uint32_t> &us) const
    {
        std::string s;

        for (uint32_t u : us)
            s += (s.empty() ? "" : " ") + name(u);
        return s;
    }
};

// place the units of offs in an image; check the copies, the relocated
// longs and the size; the units placed
std::vector<uint32_t> place_checked(const built &bl, const std::vector<uint32_t> &offs,
                                    bool room = true)
{
    image im;
    std::vector<uint32_t> addr(bl.t.nunits, 0), placed;
    uint32_t lib = OUTBASE, bytes = 0, nrel = 0;
    libunits_ops ops = { &im, icopy, ireadl, iwritel, ireloc };

    im.lib = &bl.code;
    im.out.assign(0x1000, 0xEE);
    if (!room)
        im.limit = OUTBASE;
    for (uint32_t off : offs) {
        uint32_t u = libunits_find(&bl.t, off);
        uint32_t a = libunits_place(&bl.t, addr.data(), u, &lib, &ops);

        CHECK(a == addr[u]);
    }
    for (uint32_t u = 0; u < bl.t.nunits; u++) {
        uint32_t s = libunits_start(&bl.t, u), e = libunits_end(&bl.t, u);

        if (!addr[u])
            continue;
        placed.push_back(u);
        CHECK((addr[u] & 1) == 0);
        bytes += (e - s + 1) & ~1u;
        for (uint32_t r = libunits_relfirst(&bl.t, u); r < libunits_relend(&bl.t, u); r++) {
            uint32_t site = libunits_relsite(&bl.t, r), w = libunits_reltarget(&bl.t, r);
            uint32_t dest = addr[u] + (site - s);
            uint32_t value = ireadl(&im, site);
            uint32_t ws = libunits_start(&bl.t, w), we = libunits_end(&bl.t, w);

            nrel++;
            CHECK(std::find(im.relocs.begin(), im.relocs.end(), dest) != im.relocs.end());
            if (room) {
                // the long points into its target's copy (or to its end)
                CHECK(outl(im, dest) == addr[w] + (value - ws));
                CHECK(outl(im, dest) >= addr[w]);
                CHECK(outl(im, dest) <= addr[w] + (we - ws));
            }
        }
        if (room) {
            // the bytes but the relocated longs as in the library
            for (uint32_t i = s; i < e; i++) {
                bool rel = false;

                for (uint32_t r = libunits_relfirst(&bl.t, u); r < libunits_relend(&bl.t, u); r++)
                    if (i >= libunits_relsite(&bl.t, r) && i < libunits_relsite(&bl.t, r) + 4)
                        rel = true;
                if (!rel)
                    CHECK(im.out.at(addr[u] + (i - s) - OUTBASE) == bl.code[i]);
            }
        }
    }
    CHECK(lib - OUTBASE == bytes);              // each unit once
    CHECK(im.relocs.size() == nrel);            // one program relocation per long
    if (!room)
        CHECK(im.out == std::vector<uint8_t>(0x1000, 0xEE));
    return placed;
}

} // namespace

TEST_CASE("libunits: the built test library's table belongs to it", "[files]")
{
    built bl;
    char *mem = nullptr;
    size_t len = 0;
    FILE *f = open_memstream(&mem, &len);

    CHECK(lumake_match(&bl.t, &bl.lib, f, "unitlib") == 1);
    fclose(f);
    CHECK(std::string(mem, len).empty());
    free(mem);
    CHECK(bl.t.libnum == 64029);
    REQUIRE(bl.lib.nentries == 10);
}

TEST_CASE("libunits: each entry of the test library alone and all together", "[files]")
{
    built bl;
    static const char *const want[10] = {
        "unit_b UnitA",                                 // $D640 UnitA: a call
        "chain_c chain_b UnitChain",                    // $D641 a chain of three
        "helper UnitH1",                                // $D642
        "helper UnitH2",                                // $D643
        "UnitCyc cyc_odd",                              // $D644 a cycle
        "UnitCount .data.counter",                      // $D645 the data unit
        "UnitGet .data.counter",                        // $D646 the same data unit
        "UnitTab .rodata.unit_table .rodata.unit_table_end", // $D647 the table, its end
        "unitleaf",                                     // $D648 no reference
        "UnitDiv",                                      // $D649 its code
    };
    std::vector<uint32_t> all;

    for (uint32_t i = 0; i < 10; i++) {
        const lumake_entry &e = bl.lib.entries[i];

        REQUIRE(e.nsubs == 1);
        CAPTURE(e.token);
        std::vector<uint32_t> placed = place_checked(bl, { e.subs[0][1] });
        CHECK(placed == reach(bl.t, { e.subs[0][1] }));         // the closure of the table
        CHECK(bl.names(placed) == want[i]);
        all.push_back(e.subs[0][1]);
    }
    // all at once, in the order of the entries: every unit of the normal code once
    std::vector<uint32_t> placed = place_checked(bl, all);
    CHECK(placed == reach(bl.t, all));
    for (uint32_t u : placed)
        CHECK((libunits_flags(&bl.t, u) & LIBUNITS_ERRCHK) == 0);
    // and in the opposite order: the same units
    std::vector<uint32_t> back(all.rbegin(), all.rend());
    CHECK(place_checked(bl, back) == placed);
}

TEST_CASE("libunits: the error check of UnitDiv brings its helper", "[files]")
{
    built bl;
    const lumake_entry &e = bl.lib.entries[9];
    uint32_t chk = e.subs[0][0] & ~1u;

    REQUIRE(chk != 0);
    REQUIRE(libunits_flags(&bl.t, libunits_find(&bl.t, chk)) & LIBUNITS_ERRCHK);
    std::vector<uint32_t> placed = place_checked(bl, { chk });
    CHECK(bl.names(placed) == "unit_divzero unitdivchk");
    CHECK((libunits_flags(&bl.t, placed[0]) & LIBUNITS_ERRCHK) == 0);
    // with its code: the three units
    CHECK(bl.names(place_checked(bl, { e.subs[0][1], chk })) == "UnitDiv unit_divzero unitdivchk");
}

TEST_CASE("libunits: the test library placed without room", "[files]")
{
    built bl;
    std::vector<uint32_t> all;

    for (uint32_t i = 0; i < bl.lib.nentries; i++)
        all.push_back(bl.lib.entries[i].subs[0][1]);
    CHECK(place_checked(bl, all, false) == reach(bl.t, all));
}
