/*
 * blitzlib regparm - no function that assembler calls changes its
 * interface with -mregparm (tools/lib/rpcheck):
 *
 *   blitzlib regparm --with ASM... --without ASM...
 *
 * The --with files are the compiler's assembler output of the library's
 * sources (gcc -S -mmangle-regparm with the library's options), the
 * --without files the same with -mregparm=0; a file of one list belongs
 * to the file of the same name of the other.  Silent if all is right;
 * exit status 1 with the findings on stderr.
 */
#include <stdio.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "cli.hpp"
extern "C" {
#include "rpcheck.h"
}
#include "cmds.h"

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

void cmd_regparm(CLI::App &app, int &status)
{
    auto with = std::make_shared<std::vector<std::string>>();
    auto without = std::make_shared<std::vector<std::string>>();
    CLI::App *sub = app.add_subcommand(
        "regparm", "check that -mregparm changes no function that a library's assembler calls");
    sub->add_option("--with", *with,
                    "the assembler output of a source (gcc -S -mmangle-regparm, the "
                    "library's options)")
        ->type_name("ASM")
        ->required();
    sub->add_option("--without", *without,
                    "the same with -mregparm=0, named like its --with file")
        ->type_name("ASM")
        ->required();
    sub->footer("A function of the library's sources that its assembler calls (a thunk's "
                "jsr, a bsr in an assembler block, a BLITZ_ALIAS) must take its arguments "
                "where it takes them without -mregparm: BL_REG on every parameter. A "
                "function whose -mmangle-regparm name differs between the two outputs is "
                "refused when the assembler text of a source names it. Silent if all is "
                "right. Exit status 0, 1 a finding (on stderr) or an unreadable file, 2 "
                "usage error.");
    sub->callback([sub, with, without, &status] {
        const std::string name = cli::name(*sub);
        std::map<std::string, std::string> wtext, wotext;
        std::vector<std::string> names;
        std::vector<rpcheck_unit> units;
        long found;

        for (int pass = 0; pass < 2; pass++)
            for (const std::string &path : pass ? *without : *with) {
                std::string text, base = std::filesystem::path(path).filename().string();

                if (!slurp(path, text)) {
                    fprintf(stderr, "%s: %s: cannot read\n", name.c_str(), path.c_str());
                    status = 1;
                    return;
                }
                (pass ? wotext : wtext)[base] = std::move(text);
                if (!pass)
                    names.push_back(base);
            }
        for (const auto &[base, text] : wotext)
            if (!wtext.count(base)) {
                fprintf(stderr, "%s: --without %s has no --with file of that name\n",
                        name.c_str(), base.c_str());
                status = 1;
                return;
            }
        for (const std::string &base : names) {
            auto wo = wotext.find(base);

            if (wo == wotext.end()) {
                fprintf(stderr, "%s: --with %s has no --without file of that name\n",
                        name.c_str(), base.c_str());
                status = 1;
                return;
            }
            units.push_back({ base.c_str(), wtext[base].c_str(), wo->second.c_str() });
        }
        found = rpcheck_text(units.data(), units.size(), stderr);
        if (found < 0) {
            fprintf(stderr, "%s: out of memory\n", name.c_str());
            status = 1;
        } else if (found) {
            fprintf(stderr, "%s: %ld functions called from assembler change with -mregparm\n",
                    name.c_str(), found);
            status = 1;
        } else
            status = 0;
    });
}
