// test_blitzlib_compare - blitzlib_compare: what must be equal
// (header, names, structure, set code offsets, relocations of the
// declarations), what may differ (code offsets, run time fields, code).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <snitch/snitch.hpp>
#include "testutil.hpp"
extern "C" {
#include "blitzlib.h"
}

struct variant {
    uint16_t libnum;
    uint32_t sub;               /* code offset of the form */
    uint32_t next;              /* next.l of the name block (run time) */
    const char *name;           /* 4 characters */
    int entries;                /* 1 or 2 */
    uint16_t code;              /* the code behind the table */
    uint8_t nargs[2];           /* the argument types of the form of entry
                                   0 and 1 (0 = none) */
    uint8_t type1;              /* the argument type of entry 1 (entry 0's
                                   are $01) */
    int libfin;                 /* 1: a !libfin behind the table */
};

static const struct variant base = { 100, 0x80, 0, "Test", 1, 0x4E75, { 0, 0 }, 0, 0 };

/* nonzero: cmp compares with the original as declaration data */
static int via_decls;

/* parse declaration data; 0 = ok (message in err) */
static int decls_parse(const char *text, char *err, size_t len)
{
    struct blitzlib_decls d;
    int r = blitzlib_decls_parse(text, strlen(text), &d, err, len);

    if (!r)
        blitzlib_decls_free(&d);
    return r;
}

static buf build(const struct variant *v)
{
    buf b;
    int i;

    put32(b, 0x70004E75);
    put16(b, v->libnum);
    while (b.size() < 0x30)
        put8(b, 0);
    for (i = 0; i < v->entries; i++) {
        put16(b, 1);                   /* statement */
        put32(b, 0);
        put16(b, v->nargs[i]);         /* form: nargs[i] arguments */
        for (int k = 0; k < v->nargs[i]; k++)
            put8(b, i ? v->type1 : 1);
        if (v->nargs[i] & 1)
            put8(b, 0);                /* even */
        put16(b, 0);                   /* no libs */
        put32(b, v->sub); put32(b, 0); put32(b, 0);
        put16(b, 0xFFFF);
        put32(b, v->next);
        put16(b, 0);                   /* nummer */
        putbytes(b, v->name, 4);
        putbytes(b, "\0X\0", 4);       /* help, even */
    }
    put16(b, 0xFFFF);
    if (v->libfin) {
        /* !libfin: toke load save use free, a run time word, defmax, a
           word */
        put32(b, 0x10);
        put32(b, 0); put32(b, 0); put32(b, 0); put32(b, 0);
        put16(b, 0); put16(b, 10); put16(b, 0);
    } else
        put32(b, 0);                   /* no !libfin */
    put16(b, v->code);
    return b;
}

/* compares orig with v; relocs: one at the form's sub (if set) plus
   extra ones; messages into msg */
static int cmp(const struct variant *v, uint32_t extra_reloc, char *msg, size_t len)
{
    buf a = build(&base), b = build(v);
    uint32_t ra[1] = { 0x30 + 10 }, rb[2] = { 0x30 + 10, extra_reloc };
    struct hunk ha = { HUNK_CODE, a.data(), (uint32_t)a.size(), 1, ra, NULL, 0, NULL, 0, 0 };
    struct hunk hb = { HUNK_CODE, b.data(), (uint32_t)b.size(), extra_reloc ? 2u : (v->sub ? 1u : 0u), rb, NULL, 0, NULL, 0, 0 };
    FILE *out = tmpfile();
    struct blitzlib_decls d = { 0, NULL };
    int r;

    REQUIRE(out != NULL);
    if (via_decls) {
        /* the original as declaration data, written and read back */
        FILE *t = tmpfile();
        char text[2000], err[200];
        size_t n;

        REQUIRE(t != NULL);
        CHECK(blitzlib_decls_write(&ha, t, err, sizeof err) == 0);
        rewind(t);
        n = fread(text, 1, sizeof text - 1, t);
        text[n] = 0;
        fclose(t);
        CHECK(blitzlib_decls_parse(text, n, &d, err, sizeof err) == 0 && d.n == 1);
        if (d.n == 1)
            ha = d.hunks[0];
    }
    r = blitzlib_compare(&ha, &hb, "lib", out);
    blitzlib_decls_free(&d);
    rewind(out);
    msg[fread(msg, 1, len - 1, out)] = 0;
    fclose(out);
    return r;
}

/* compares the library of va with that of vb, both without relocations;
   messages into msg */
static int cmp2(const struct variant *va, const struct variant *vb, char *msg, size_t len)
{
    buf a = build(va), b = build(vb);
    struct hunk ha = { HUNK_CODE, a.data(), (uint32_t)a.size(), 0, NULL, NULL, 0, NULL, 0, 0 };
    struct hunk hb = { HUNK_CODE, b.data(), (uint32_t)b.size(), 0, NULL, NULL, 0, NULL, 0, 0 };
    FILE *out = tmpfile();
    int r;

    REQUIRE(out != NULL);
    r = blitzlib_compare(&ha, &hb, "lib", out);
    rewind(out);
    msg[fread(msg, 1, len - 1, out)] = 0;
    fclose(out);
    return r;
}

TEST_CASE("blitzlib_compare: by structure", "[blitzlib_compare]")
{
    struct variant a = base, b;
    char msg[1000];

    /* two entries; entry 1 takes one argument of type $02 */
    a.entries = 2;
    a.nargs[1] = 1;
    a.type1 = 2;
    CHECK(cmp2(&a, &a, msg, sizeof msg) == 0 && !*msg);
    /* broken: entry 0 two bytes longer (two arguments): its first
       difference and its length; entry 1 and the end of the table are
       compared from their own offsets and are equal */
    b = a;
    b.nargs[0] = 2;
    CHECK(cmp2(&a, &b, msg, sizeof msg) == 3);
    CHECK(!strcmp(msg, "lib: entry 0 Test +$7: $00 != $02\n"
                       "lib: entry 0 Test: $26 != $28 bytes\n"
                       "lib: declaration part $84 != $86 bytes\n"));
    /* broken: and the argument type of entry 1 changed: reported behind
       the longer entry 0 */
    b.type1 = 3;
    CHECK(cmp2(&a, &b, msg, sizeof msg) == 4);
    CHECK(strstr(msg, "lib: entry 1 Test +$8: $02 != $03\n") != NULL);
    CHECK(strstr(msg, "end of the table") == NULL);
    /* broken: only the argument type of entry 1 */
    b = a;
    b.type1 = 3;
    CHECK(cmp2(&a, &b, msg, sizeof msg) == 1);
    CHECK(!strcmp(msg, "lib: entry 1 Test +$8: $02 != $03\n"));
    /* broken: a !libfin in only one of them: bytes of different kinds
       are named by their kinds, only a declaration byte with its value;
       the end of the table relative to its start */
    b = a;
    b.libfin = 1;
    CHECK(cmp2(&a, &b, msg, sizeof msg) == 3);
    CHECK(!strcmp(msg, "lib: end of the table +$2: declaration byte $00 != code offset\n"
                       "lib: end of the table: $6 != $1C bytes\n"
                       "lib: declaration part $84 != $9A bytes\n"));
    CHECK(cmp2(&b, &a, msg, sizeof msg) == 3);
    CHECK(strstr(msg, "lib: end of the table +$2: code offset != declaration byte $00\n")
          != NULL);
    /* one entry less: the entries both have and the end of the table */
    b = a;
    b.entries = 1;
    CHECK(cmp2(&a, &b, msg, sizeof msg) == 2);
    CHECK(!strcmp(msg, "lib: 2 entries != 1\n"
                       "lib: declaration part $84 != $5C bytes\n"));
}

TEST_CASE("blitzlib_compare: checks", "[blitzlib_compare]")
{
    struct variant v;
    char msg[1000];

    /* the same */
    CHECK(cmp(&base, 0, msg, sizeof msg) == 0 && !*msg);
    /* allowed: another code offset, run time field, other code */
    v = base;
    v.sub = 0x200;
    v.next = 0x12345678;
    v.code = 0x4E71;
    CHECK(cmp(&v, 0, msg, sizeof msg) == 0 && !*msg);

    /* broken: code offset only in one of them (and its relocation) */
    v = base;
    v.sub = 0;
    CHECK(cmp(&v, 0, msg, sizeof msg) == 2);
    CHECK(strstr(msg, "lib: entry 0 Test +$A: code offset set in only one of them\n") != NULL);
    CHECK(strstr(msg, "relocations in the declaration part 1 != 0") != NULL);
    /* broken: the name */
    v = base;
    v.name = "Tast";
    CHECK(cmp(&v, 0, msg, sizeof msg) == 1);
    CHECK(strstr(msg, "lib: entry 0 Test +$1F: $65 != $61\n") != NULL);
    /* broken: the header */
    v = base;
    v.libnum = 101;
    CHECK(cmp(&v, 0, msg, sizeof msg) == 1);
    CHECK(strstr(msg, "lib: header +$05: $64 != $65\n") != NULL);
    /* broken: one entry more */
    v = base;
    v.entries = 2;
    CHECK(cmp(&v, 0, msg, sizeof msg) >= 2);
    CHECK(strstr(msg, "1 entries != 2") != NULL);
    CHECK(strstr(msg, "declaration part") != NULL);
    /* broken: an extra relocation in the declarations (the help text) */
    CHECK(cmp(&base, 0x30 + 0x1C, msg, sizeof msg) == 1);
    CHECK(strstr(msg, "relocations in the declaration part 1 != 2") != NULL);
    /* a relocation in the code does not count */
    CHECK(cmp(&base, 0x30 + 0x2C, msg, sizeof msg) == 0);
    /* a library that does not read */
    {
        buf a = build(&base);
        uint8_t shorty[8] = { 0 };
        struct hunk ha = { HUNK_CODE, a.data(), (uint32_t)a.size(), 0, NULL, NULL, 0, NULL, 0, 0 };
        struct hunk hb = { HUNK_CODE, shorty, 8, 0, NULL, NULL, 0, NULL, 0, 0 };
        FILE *out = tmpfile();
        REQUIRE(out != NULL);

        CHECK(blitzlib_compare(&ha, &hb, "lib", out) == -1);
        fclose(out);
    }

    /* the list of intended differences: comments and empty lines skipped */
    {
        char text[] = "# fixed (#1)\nlib: header +$05: $64 != $65\n\n#\nlib: x\n";
        char text2[] = "a\nb\nc";
        const char *lines[2];

        CHECK(blitzlib_intended_list(text, lines, 2) == 2);
        CHECK(!strcmp(lines[0], "lib: header +$05: $64 != $65") && !strcmp(lines[1], "lib: x"));
        CHECK(blitzlib_intended_list(text2, lines, 2) == -1);       /* too many */
    }
    /* intended differences: not counted, marked as seen */
    {
        static const char *const intended[2] = {
            "lib: header +$05: $64 != $65", "lib: entry 0 Test +$1F: $65 != $61" };
        unsigned char seen[2] = { 0 };
        FILE *out = tmpfile();
        REQUIRE(out != NULL);

        v = base;
        v.libnum = 101;
        CHECK(cmp(&v, 0, msg, sizeof msg) == 1);
        CHECK(blitzlib_intended(msg, intended, 2, seen, out) == 0);
        CHECK(seen[0] == 1 && seen[1] == 0);            /* the second one is stale */
        rewind(out);
        msg[fread(msg, 1, sizeof msg - 1, out)] = 0;
        CHECK(!strcmp(msg, "intended: lib: header +$05: $64 != $65\n"));
        fclose(out);
        /* broken: a difference that is not in the list is counted */
        v.name = "Tast";
        CHECK(cmp(&v, 0, msg, sizeof msg) == 2);
        seen[0] = seen[1] = 0;
        out = tmpfile();
        REQUIRE(out != NULL);
        CHECK(blitzlib_intended(msg, intended + 1, 1, seen, out) == 1);
        CHECK(seen[0] == 1);
        fclose(out);
        /* a line must match as a whole, not as a prefix */
        seen[0] = 0;
        out = tmpfile();
        REQUIRE(out != NULL);
        CHECK(blitzlib_intended("lib: header +$05: $64 != $650\n", intended, 1, seen, out) == 1);
        CHECK(seen[0] == 0);
        fclose(out);
    }
    /* a whole list as blitzlib compare uses it (libs/GROUP/declarations-
       intended.txt, libs/userlibs/rwe/NAME.declarations-intended.txt):
       correct, with a stale entry, with an entry missing */
    {
        char correct[] = "# #959: d0, not d1\n"
                         "lib: header +$05: $64 != $65\n"
                         "lib: entry 0 Test +$1F: $65 != $61\n";
        char stale[] = "lib: header +$05: $64 != $65\n"
                       "lib: entry 0 Test +$1F: $65 != $61\n"
                       "lib: entry 1 Gone +$0C: $01 != $00\n";
        char missing[] = "lib: header +$05: $64 != $65\n";
        const char *lines[4];
        unsigned char seen[4];
        long n;
        FILE *out;

        v = base;
        v.libnum = 101;
        v.name = "Tast";
        CHECK(cmp(&v, 0, msg, sizeof msg) == 2);
        n = blitzlib_intended_list(correct, lines, 4);
        CHECK(n == 2);
        memset(seen, 0, sizeof seen);
        out = tmpfile();
        REQUIRE(out != NULL);
        CHECK(blitzlib_intended(msg, lines, (size_t)n, seen, out) == 0);
        CHECK(blitzlib_intended_stale(lines, (size_t)n, seen, out) == 0);
        fclose(out);
        /* broken: an entry that does not occur */
        n = blitzlib_intended_list(stale, lines, 4);
        CHECK(n == 3);
        memset(seen, 0, sizeof seen);
        out = tmpfile();
        REQUIRE(out != NULL);
        CHECK(blitzlib_intended(msg, lines, (size_t)n, seen, out) == 0);
        CHECK(blitzlib_intended_stale(lines, (size_t)n, seen, out) == 1);
        rewind(out);
        msg[fread(msg, 1, sizeof msg - 1, out)] = 0;
        CHECK(strstr(msg, "intended difference not found: lib: entry 1 Gone +$0C: $01 != $00\n")
              != NULL);
        fclose(out);
        /* broken: a difference the list does not name */
        CHECK(cmp(&v, 0, msg, sizeof msg) == 2);
        n = blitzlib_intended_list(missing, lines, 4);
        CHECK(n == 1);
        memset(seen, 0, sizeof seen);
        out = tmpfile();
        REQUIRE(out != NULL);
        CHECK(blitzlib_intended(msg, lines, (size_t)n, seen, out) == 1);
        CHECK(blitzlib_intended_stale(lines, (size_t)n, seen, out) == 0);
        fclose(out);
    }

    /* the declaration data (tests/data/declarations): the original
       written as text and read back compares like the library itself,
       with the same messages */
    via_decls = 1;
    CHECK(cmp(&base, 0, msg, sizeof msg) == 0 && !*msg);
    v = base;
    v.sub = 0x200;
    v.next = 0x12345678;
    v.code = 0x4E71;
    CHECK(cmp(&v, 0, msg, sizeof msg) == 0 && !*msg);
    v = base;
    v.sub = 0;
    CHECK(cmp(&v, 0, msg, sizeof msg) == 2);
    CHECK(strstr(msg, "lib: entry 0 Test +$A: code offset set in only one of them\n") != NULL);
    v = base;
    v.name = "Tast";
    CHECK(cmp(&v, 0, msg, sizeof msg) == 1);
    CHECK(strstr(msg, "lib: entry 0 Test +$1F: $65 != $61\n") != NULL);
    v = base;
    v.libnum = 101;
    CHECK(cmp(&v, 0, msg, sizeof msg) == 1);
    CHECK(strstr(msg, "lib: header +$05: $64 != $65\n") != NULL);
    v = base;
    v.entries = 2;
    CHECK(cmp(&v, 0, msg, sizeof msg) >= 2);
    CHECK(cmp(&base, 0x30 + 0x1C, msg, sizeof msg) == 1);
    CHECK(strstr(msg, "relocations in the declaration part 1 != 2") != NULL);
    via_decls = 0;
    /* the text: no code (the code behind the table, the offsets) */
    {
        buf a = build(&base);
        uint32_t ra[1] = { 0x30 + 10 };
        struct hunk ha = { HUNK_CODE, a.data(), (uint32_t)a.size(), 1, ra, NULL, 0, NULL, 0, 0 };
        FILE *t = tmpfile();
        char text[2000], err[200];

        REQUIRE(t != NULL);
        CHECK(blitzlib_decls_write(&ha, t, err, sizeof err) == 0);
        rewind(t);
        text[fread(text, 1, sizeof text - 1, t)] = 0;
        fclose(t);
        CHECK(!strncmp(text, "library\t100\t1\nheader\t70004e7500640000", 36));
        CHECK(strstr(text, "\nentry\t0\tTest\tX\t0001........00000000++++++++"
                           "----------------ffff............\t..\n") != NULL);
        CHECK(strstr(text, "\nend\tffff00000000\n") != NULL);
        CHECK(strstr(text, "4e75\n") == NULL);
    }
    /* texts with bytes that are not printable ASCII: escaped, and read
       back to the same bytes (the text written again is the same) */
    {
        struct variant esc = base;
        buf a;
        uint32_t ra[1] = { 0x30 + 10 };
        struct hunk ha;
        struct blitzlib_decls d;
        FILE *t = tmpfile(), *out;
        char text[2000], again[2000], err[200];
        size_t n;

        esc.name = "\\\xe4\x01" "A";
        a = build(&esc);
        ha = (struct hunk){ HUNK_CODE, a.data(), (uint32_t)a.size(), 1, ra, NULL, 0, NULL, 0, 0 };
        CHECK(blitzlib_decls_write(&ha, t, err, sizeof err) == 0);
        rewind(t);
        n = fread(text, 1, sizeof text - 1, t);
        text[n] = 0;
        fclose(t);
        CHECK(strstr(text, "\nentry\t0\t\\\\\\xe4\\x01A\tX\t0001") != NULL);
        CHECK(blitzlib_decls_parse(text, n, &d, err, sizeof err) == 0 && d.n == 1);
        if (d.n == 1) {
            out = tmpfile();
            REQUIRE(out != NULL);
            CHECK(blitzlib_compare(&d.hunks[0], &ha, "lib", out) == 0);
            fclose(out);
            t = tmpfile();
            REQUIRE(t != NULL);
            CHECK(blitzlib_decls_write(&d.hunks[0], t, err, sizeof err) == 0);
            rewind(t);
            again[fread(again, 1, sizeof again - 1, t)] = 0;
            fclose(t);
            CHECK(!strcmp(text, again));
        }
        blitzlib_decls_free(&d);
    }
    /* broken declaration data */
#define ENTRY0 "library\t100\t0\nheader\t70004e7500640000000000000000000000000000" \
               "0000000000000000000000000000000000000000000000000000\nentry\t0\t"
    CHECK(decls_parse(ENTRY0 "Te\\qt\tX\t00\t\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "line 3: text column 3: expected \\\\ or \\xHH") != NULL);
    CHECK(decls_parse(ENTRY0 "Te\\x5ct\tX\t00\t\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "line 3: text column 3: expected") != NULL);
    CHECK(decls_parse(ENTRY0 "Te\\x00t\tX\t00\t\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "line 3: text column 3: expected") != NULL);
    CHECK(decls_parse(ENTRY0 "Te\\x4\tX\t00\t\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "line 3: text column 3: expected") != NULL);
    CHECK(decls_parse(ENTRY0 "Te\xe4t\tX\t00\t\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "line 3: text column 3: a byte that is not printable") != NULL);
    /* a field missing: NAME HELP TOKENS without the last TOKENS */
    CHECK(decls_parse(ENTRY0 "Test\tX\t00\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "line 3: expected library NUM RELOCS") != NULL);
    CHECK(decls_parse(ENTRY0 "Test\t00\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "line 3: expected library NUM RELOCS") != NULL);
    CHECK(decls_parse(ENTRY0 "Test\tX\t00\t..\t..\n", msg, sizeof msg) == -1);
    CHECK(decls_parse("library\t100\t0\nentry\tTest\tX\t00\t..\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "line 2: expected library NUM RELOCS") != NULL);
#undef ENTRY0
    CHECK(decls_parse("header\t00\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "line 1: expected library NUM RELOCS") != NULL);
    CHECK(decls_parse("library\t100\n", msg, sizeof msg) == -1);
    CHECK(decls_parse("library\t100\t0\nheader\t0g\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "line 2: byte 0: expected two hex digits") != NULL);
    CHECK(decls_parse("library\t100\t0\nheader\t000\n", msg, sizeof msg) == -1);
    CHECK(decls_parse("library\t100\t0\nheader\t0000\n", msg, sizeof msg) == -1);
    CHECK(strstr(msg, "library of line 1: no library header") != NULL);
    CHECK(decls_parse("# nothing\n\n", msg, sizeof msg) == 0);
}
