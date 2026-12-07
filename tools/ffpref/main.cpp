/*
 * ffpref - the mathffp reference data (tools/lib/ffpref/ffpref.h): the
 * text the generator ffpgen writes in the emulator turned into the binary
 * file tests/data/ffp-rom-reference.bin.  README.md here.
 *
 *   ffpref convert TEXT OUT
 *   ffpref check-library --ffpgen EXE --library FILE --reference BIN --work DIR [--amiga-run EXE]
 */
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "cli.hpp"
#include "cmd_library.hpp"
extern "C" {
#include "ffpref.h"
}

static bool read_file(const std::string &path, std::string &text)
{
    FILE *f = std::fopen(path.c_str(), "rb");
    char buf[65536];
    size_t n;

    if (!f)
        return false;
    text.clear();
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
        text.append(buf, n);
    bool ok = !std::ferror(f);
    std::fclose(f);
    return ok;
}

static int convert(const std::string &me, const std::string &in, const std::string &out)
{
    std::string text;
    struct ffpref r;
    char err[300];
    unsigned char *bin;
    size_t len;

    if (!read_file(in, text)) {
        std::fprintf(stderr, "%s: %s: %s\n", me.c_str(), in.c_str(), std::strerror(errno));
        return 1;
    }
    if (ffpref_parse(text.data(), text.size(), &r, err, sizeof err)) {
        std::fprintf(stderr, "%s: %s: %s\n", me.c_str(), in.c_str(), err);
        return 1;
    }
    bin = ffpref_write(&r, &len);
    if (!bin) {
        std::fprintf(stderr, "%s: out of memory\n", me.c_str());
        ffpref_free(&r);
        return 1;
    }
    FILE *f = std::fopen(out.c_str(), "wb");
    bool ok = f && std::fwrite(bin, 1, len, f) == len;
    if (f && std::fclose(f))
        ok = false;
    if (!ok) {
        std::fprintf(stderr, "%s: %s: %s\n", me.c_str(), out.c_str(), std::strerror(errno));
        std::remove(out.c_str());
    } else
        std::printf("%s: mathffp %u.%u, %zu operands, %zu pairs, %zu SPFlt values, %zu bytes\n", out.c_str(),
                    r.version, r.revision, r.nun, r.nbin, r.nflt, len);
    std::free(bin);
    ffpref_free(&r);
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    CLI::App app{"The mathffp reference data: the text of the generator ffpgen (the results of the "
                 "mathffp.library it ran with) as the binary file of the tests.",
                 "ffpref"};
    std::string in, out;
    int status = 0;
    CLI::App *conv = app.add_subcommand("convert", "the generator's text as the binary file");

    CLI::App *chk = app.add_subcommand("check-library", "the port's mathffp.library against the reference data");
    std::string gen, lib, ref, arun, work;

    app.require_subcommand(1);
    conv->add_option("TEXT", in, "the generator's output (ffpgen)")->required();
    conv->add_option("OUT", out, "the binary file (tests/data/ffp-rom-reference.bin)")->required();
    conv->footer("Each operand, pair and SPFlt value is kept once; a repetition with other results, a "
                 "malformed line or a record out of order fails (TEXT: line N: ...) and writes nothing. "
                 "Exit status 0, 1 a malformed text or a file that cannot be read or written, 2 usage "
                 "error.");
    conv->callback([&] { status = convert(cli::name(*conv), in, out); });
    chk->add_option("--ffpgen", gen, "the generator (the m68k program ffpgen)")->required();
    chk->add_option("--library", lib, "the library file (build/PRESET/tools/mathffplib/libs/mathffp.library)")->required();
    chk->add_option("--reference", ref, "the binary file (tests/data/ffp-rom-reference.bin)")->required();
    chk->add_option("--amiga-run", arun, "amiga_run, for the emulator when volamos is not usable");
    chk->add_option("--work", work, "the work directory (made anew)")->required();
    chk->footer("Runs ffpgen -l LIBRARY under volamos (tools/lib/volamos) when it is usable, else in the emulator "
                "with --amiga-run, and compares its text with the reference: every result and condition code "
                "of every record. A line says the runtime (ffplib: CONFIG: volamos (host) or emulator "
                "(the reason)). Exit status 0 equal, 1 differ or the run failed, 2 usage error, 77 neither "
                "volamos nor an emulator.");
    chk->callback([&] { status = check_library(cli::name(*chk), gen, lib, ref, arun, work); });
    return cli::run(app, argc, argv, status);
}
