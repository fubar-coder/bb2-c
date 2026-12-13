/*
 * blitzlib units, blitzlib unitmatch - the unit table of a library built
 * from C (tools/lib/libunits, shared/libunits; change
 * compilerlib-routine-linking):
 *
 *   blitzlib units --objdump OBJDUMP --map MAP --lib LIB.obj [--report]
 *                  OUT.lunits OBJECT...
 *   blitzlib unitmatch [--max-units N] TABLE.lunits LIB
 *
 * units runs the toolchain's objdump (-h -r -t) on the library's objects
 * (an archive or object files), places their sections by the link map
 * and writes the table, or refuses (lumake.h, refusals 1 to 8) and writes
 * nothing.  unitmatch checks that a table belongs to a library (number,
 * code length, CRC-32): LIB a library file or a BigLib holding it.
 */
#include <stdio.h>
#include <string.h>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "cli.hpp"
extern "C" {
#include "biglib.h"
#include "blitzlib.h"
#include "lumake.h"
}
#include "cmds.h"

/* the standard output of cmd, or false */
static bool run(const std::string &cmd, std::string &out)
{
    FILE *p = popen(cmd.c_str(), "r");
    char buf[65536];
    size_t n;

    out.clear();
    if (!p)
        return false;
    while ((n = fread(buf, 1, sizeof buf, p)) > 0)
        out.append(buf, n);
    return pclose(p) == 0;
}

/* a shell word: 'text' with ' as '\'' */
static std::string quote(const std::string &s)
{
    std::string q = "'";

    for (char c : s)
        q += c == '\'' ? std::string("'\\''") : std::string(1, c);
    return q + "'";
}

/* the whole file, or false */
static bool slurp(const std::string &path, std::string &out)
{
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;

    if (!f)
        return false;
    s << f.rdbuf();
    out = s.str();
    return !f.bad();
}

/* a library read: its file, its code hunk and header (lumake_lib) */
struct libfile {
    struct loadfile lf = {};
    struct blitzlib b = {};
    struct lumake_lib lib = {};
    bool loaded = false, read = false, made = false;

    ~libfile()
    {
        if (made)
            lumake_lib_free(&lib);
        if (read)
            blitzlib_free(&b);
        if (loaded)
            load_free(&lf);
    }
};

/* the library of data (a library file); false with the message */
static bool readlib(const std::string &me, const std::string &what, const uint8_t *data,
                    size_t size, libfile &l)
{
    char err[200];

    if (load_parse(data, size, &l.lf, err, sizeof err)) {
        fprintf(stderr, "%s: %s: %s\n", me.c_str(), what.c_str(), err);
        return false;
    }
    l.loaded = true;
    if (!l.lf.nhunks || blitzlib_read(&l.lf.hunks[0], &l.b, err, sizeof err)) {
        fprintf(stderr, "%s: %s: no library: %s\n", me.c_str(), what.c_str(),
                l.lf.nhunks ? err : "no hunk");
        return false;
    }
    l.read = true;
    if (lumake_lib_read(&l.lf.hunks[0], &l.b, &l.lib)) {
        fprintf(stderr, "%s: out of memory\n", me.c_str());
        return false;
    }
    l.made = true;
    return true;
}

void cmd_units(CLI::App &app, int &status)
{
    auto objdump = std::make_shared<std::string>();
    auto map = std::make_shared<std::string>();
    auto libpath = std::make_shared<std::string>();
    auto out = std::make_shared<std::string>();
    auto objects = std::make_shared<std::vector<std::string>>();
    auto report = std::make_shared<bool>(false);
    CLI::App *sub = app.add_subcommand("units", "write the unit table of a library built from C");
    sub->add_option("--objdump", *objdump, "the toolchain's objdump")
        ->type_name("OBJDUMP")
        ->required();
    sub->add_option("--map", *map, "the link map of the library (ld -Map)")
        ->type_name("MAP")
        ->required();
    sub->add_option("--lib", *libpath, "the library file")->type_name("LIB.obj")->required();
    sub->add_flag("--report", *report,
                  "print per token entry the units linked for it (its closure) and their bytes");
    sub->add_option("OUT.lunits", *out, "the table")->required();
    sub->add_option("OBJECT", *objects, "the static library or the objects of the library")
        ->required();
    sub->footer("A unit is a section of the objects with contents, placed by the map, other than "
                "the header. Refused, naming the unit and the reference, and no table written: 1 "
                "the units do not cover the code behind the header or a byte between them is "
                "not 0, 2 a unit crosses the start of the error check area, 3 a token entry "
                "lies in no unit, 4 a reference between sections that is not an absolute long "
                "(PC-relative), 5 the units' relocations are not the library file's (or a long "
                "points outside its target), 6 a reference to the header, blitz_tok (a token "
                "call) or a symbol of no object, 7 init, finit, a !libfin block or an inline "
                "entry, 8 normal code referencing the error check area. Exit status 0, 1 a "
                "refusal (on stderr) or an unreadable file, 2 usage error.");
    sub->callback([sub, objdump, map, libpath, out, objects, report, &status] {
        const std::string name = cli::name(*sub);
        struct lumake_objects o = {};
        std::string text, maptext, libdata;
        char err[300];
        libfile l;
        uint8_t *table = NULL;
        uint32_t size = 0;
        int r;

        status = 1;
        std::filesystem::remove(*out);
        for (const std::string &path : *objects) {
            if (!run(quote(*objdump) + " -h -t -r " + quote(path), text)) {
                fprintf(stderr, "%s: %s: objdump failed\n", name.c_str(), path.c_str());
                lumake_free(&o);
                return;
            }
            if (lumake_parse_objdump(&o, text.c_str(), err, sizeof err)) {
                fprintf(stderr, "%s: %s: %s\n", name.c_str(), path.c_str(), err);
                lumake_free(&o);
                return;
            }
        }
        if (!slurp(*map, maptext) || lumake_parse_map(&o, maptext.c_str(), err, sizeof err)) {
            fprintf(stderr, "%s: %s: %s\n", name.c_str(), map->c_str(),
                    maptext.empty() ? "cannot read" : err);
            lumake_free(&o);
            return;
        }
        if (!slurp(*libpath, libdata)) {
            fprintf(stderr, "%s: %s: cannot read\n", name.c_str(), libpath->c_str());
            lumake_free(&o);
            return;
        }
        if (!readlib(name, *libpath, (const uint8_t *)libdata.data(), libdata.size(), l)) {
            lumake_free(&o);
            return;
        }
        r = lumake_build(&o, &l.lib, &table, &size, stderr,
                         (name + ": " + *libpath).c_str());
        if (r) {
            if (r < 0)
                fprintf(stderr, "%s: out of memory\n", name.c_str());
            lumake_free(&o);
            return;
        }
        {
            FILE *f = fopen(out->c_str(), "wb");

            if (!f || fwrite(table, 1, size, f) != size || fclose(f)) {
                fprintf(stderr, "%s: %s: cannot write\n", name.c_str(), out->c_str());
                std::filesystem::remove(*out);
                free(table);
                lumake_free(&o);
                return;
            }
        }
        if (*report) {
            struct libunits t;

            if (libunits_read(&t, table, size) || lumake_report(&t, &o, &l.lib, stdout)) {
                fprintf(stderr, "%s: the table written does not read\n", name.c_str());
                free(table);
                lumake_free(&o);
                return;
            }
        }
        free(table);
        lumake_free(&o);
        status = 0;
    });
}

void cmd_unitmatch(CLI::App &app, int &status)
{
    auto tablepath = std::make_shared<std::string>();
    auto libpath = std::make_shared<std::string>();
    auto maxunits = std::make_shared<unsigned>(0);
    CLI::App *sub =
        app.add_subcommand("unitmatch", "check that a unit table belongs to a library");
    sub->add_option("--max-units", *maxunits, "refuse a table of more units (0: no limit)")
        ->type_name("N");
    sub->add_option("TABLE.lunits", *tablepath, "the table (blitzlib units)")->required();
    sub->add_option("LIB", *libpath, "the library file, or a BigLib holding the library")
        ->required();
    sub->footer("The table must read and name the library's number, the length of its code "
                "(behind the header to the end of the code hunk) and the CRC-32 of that code; "
                "in a BigLib the library of the table's number. Each mismatch is named. Silent "
                "if all is right. Exit status 0, 1 a mismatch or an unreadable file (on stderr), "
                "2 usage error.");
    sub->callback([sub, tablepath, libpath, maxunits, &status] {
        const std::string name = cli::name(*sub);
        std::string tdata, ldata;
        struct libunits t;
        struct biglib_entry *entries = NULL;
        size_t n = 0;
        const uint8_t *lp;
        size_t lsize;
        char err[200];
        libfile l;

        status = 1;
        if (!slurp(*tablepath, tdata)
            || libunits_read(&t, tdata.data(), (uint32_t)tdata.size())) {
            fprintf(stderr, "%s: %s: %s\n", name.c_str(), tablepath->c_str(),
                    tdata.empty() ? "cannot read" : "no valid unit table");
            return;
        }
        if (*maxunits && t.nunits > *maxunits) {
            fprintf(stderr, "%s: %s: %u units, more than %u\n", name.c_str(),
                    tablepath->c_str(), (unsigned)t.nunits, *maxunits);
            return;
        }
        if (!slurp(*libpath, ldata)) {
            fprintf(stderr, "%s: %s: cannot read\n", name.c_str(), libpath->c_str());
            return;
        }
        lp = (const uint8_t *)ldata.data();
        lsize = ldata.size();
        if (lsize >= 4 && be32(lp) != 0x3F3) {          /* not a load file: a BigLib */
            long k;

            if (biglib_read(lp, lsize, &entries, &n, err, sizeof err)) {
                fprintf(stderr, "%s: %s: %s\n", name.c_str(), libpath->c_str(), err);
                return;
            }
            k = biglib_find(entries, n, t.libnum);
            if (k < 0) {
                fprintf(stderr, "%s: %s: no library %u, the table's\n", name.c_str(),
                        libpath->c_str(), (unsigned)t.libnum);
                free(entries);
                return;
            }
            lp = entries[k].data;
            lsize = entries[k].size;
        }
        if (readlib(name, *libpath, lp, lsize, l)
            && lumake_match(&t, &l.lib, stderr, (name + ": " + *tablepath).c_str()))
            status = 0;
        free(entries);
    });
}
